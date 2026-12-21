#if defined(_WIN32) && !defined(NOMINMAX)
#define NOMINMAX
#endif
#include "TextureManager.h"
#include <atomic>
#include <cstring>
#if defined(_WIN32) && defined(_MSC_VER)
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#elif defined(GAMELL_HAS_PNG)
#include <png.h>
#endif

namespace {
// Only straight RGBA8 with no colour metadata. Delegate every other format and
// every failure to the original SFML loader after the barrier.
bool DecodePlainPng(std::vector<unsigned char> &bytes, sf::Image &out) {
    if (bytes.size() < 41 || std::memcmp(bytes.data(), "\x89PNG\r\n\x1a\n", 8) ||
        bytes[24] != 8 || bytes[25] != 6 || std::memcmp(bytes.data()+37, "IDAT", 4)) { return false; }
    unsigned w = 0, h = 0;
    std::vector<unsigned char> pixels;
#if defined(_WIN32) && defined(_MSC_VER)
    using Microsoft::WRL::ComPtr;
    const auto hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) { return false; }
    struct Apartment { ~Apartment() { CoUninitialize(); } } guard;
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> rgba;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromMemory(bytes.data(),DWORD(bytes.size()))) ||
        FAILED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder)) ||
        FAILED(decoder->GetFrame(0,&frame)) || FAILED(frame->GetSize(&w,&h)) ||
        !w || !h || w > 16384 || h > 16384 || w*h > 16777216 ||
        FAILED(factory->CreateFormatConverter(&rgba)) ||
        FAILED(rgba->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,
                                nullptr,0,WICBitmapPaletteTypeCustom))) { return false; }
    pixels.resize(w*h*4);
    if (FAILED(rgba->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data()))) { return false; }
#elif defined(GAMELL_HAS_PNG) && defined(PNG_SIMPLIFIED_READ_SUPPORTED)
    png_image png{};
    png.version = PNG_IMAGE_VERSION;
    struct Cleanup { png_image *p; ~Cleanup() { png_image_free(p); } } guard{&png};
    if (!png_image_begin_read_from_memory(&png,bytes.data(),bytes.size())) { return false; }
    w = png.width;
    h = png.height;
    if (!w || !h || w > 16384 || h > 16384 || w*h > 16777216) { return false; }
    png.format = PNG_FORMAT_RGBA;
    pixels.resize(w*h*4);
    if (!png_image_finish_read(&png,nullptr,pixels.data(),0,nullptr)) { return false; }
#else
    return false;
#endif
    out.create(w,h,pixels.data());
    return true;
}
}

void TextureManager::Prefetch(const std::vector<std::string> &i_ids, JobSystem *jobs) {
    GAMELL_PROFILE_SCOPE_VALUE("Textures / prefetch", i_ids.size());
    std::vector<std::string> paths;
    for (const std::string &id: i_ids) {
        const std::string path = GetPath(id);
        if (path.empty() || GetResource(id) || m_decoded.count(path)) { continue; }
        // Missing files are left to the normal load, which reports them once and
        // uses a placeholder.
        std::error_code missing;
        if (!std::filesystem::exists(Utils::GetWorkingDirectory() + path, missing)) { continue; }
        if (std::find(paths.begin(), paths.end(), path) == paths.end()) { paths.push_back(path); }
    }
    if (paths.empty()) { return; }
    const auto root = Utils::GetWorkingDirectory();
    // Each index owns its file and decoded buffer. No worker accesses a manager,
    // a graphics context or the shared sf::err stream.
    constexpr std::size_t wave = 12;
    for (std::size_t offset=0; offset<paths.size(); offset+=wave) {
        const auto count = std::min(wave,paths.size()-offset);
        std::vector<std::vector<unsigned char>> bytes(count);
        std::vector<sf::Image> images(count);
        std::atomic<std::size_t> next{0};
        auto read = [&](std::size_t, std::size_t) {
            for (auto i=next++; i<count; i=next++) {
                {
                    GAMELL_PROFILE_SCOPE_TEXT("Textures / read file",paths[offset+i]);
                    std::ifstream file(root+paths[offset+i], std::ios::binary | std::ios::ate);
                    const std::streamoff n = file.tellg();
                    if (n <= 0 || n > 128*1024*1024) { continue; }
                    bytes[i].resize(std::size_t(n));
                    if (!file.seekg(0).read(reinterpret_cast<char *>(bytes[i].data()),n)) {
                        bytes[i].clear();
                        continue;
                    }
                }
                GAMELL_PROFILE_SCOPE_TEXT("Textures / decode image",paths[offset+i]);
                DecodePlainPng(bytes[i], images[i]);
            }
        };
        if (jobs && jobs->Workers() && count >= 2) {
            GAMELL_PROFILE_SCOPE_VALUE("Textures / wait for workers",jobs->Workers());
            jobs->ParallelFor(count,1,read);
        } else { read(0,count); }
        for (std::size_t i=0; i<count; ++i) {
            if (bytes[i].empty()) { continue; }
            if (!images[i].getSize().x) {
                GAMELL_PROFILE_SCOPE_TEXT("Textures / SFML fallback",paths[offset+i]);
                if (!images[i].loadFromMemory(bytes[i].data(),bytes[i].size())) { continue; }
            }
            m_decoded.try_emplace(paths[offset+i],std::move(images[i]));
        }
    }
}

void TextureManager::Pack(const std::string &path, const sf::Image &image) {
    constexpr unsigned size = 512, pitch = 66, columns = size/pitch;
    const auto dims = image.getSize();
    if (dims.x > 64 || dims.y > 64 || !dims.x || !dims.y) { return; }
    if (!m_atlas) {
        sf::Image white;
        white.create(size, size, sf::Color::White);
        auto atlas = std::make_unique<sf::Texture>();
        if (!atlas->loadFromImage(white)) { return; }
        m_atlas = std::move(atlas);
    }
    const auto index = unsigned(m_slots.size());
    if (index >= columns*columns && !m_slots.count(path)) { return; }
    const auto pos = m_slots.try_emplace(path,
        sf::Vector2u(1+index%columns*pitch,1+index/columns*pitch)).first->second;
    m_atlas->update(image,pos.x,pos.y);
}

const sf::Texture *TextureManager::AtlasFor(const std::string &id, sf::Vector2f &offset) {
    const auto it = m_slots.find(GetPath(id));
    const auto *tex = GetResource(id);
    if (!tex || it == m_slots.end() || tex->getSize().x > 64 || tex->getSize().y > 64 ||
        tex->isRepeated() || tex->isSmooth()) { return nullptr; }
    offset = sf::Vector2f(it->second);
    return m_atlas.get();
}
