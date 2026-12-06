#pragma once
#include "SFML/Graphics.hpp"
#include "ResourceManager.h"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <thread>
#include <vector>

class TextureManager : public ResourceManager<TextureManager, sf::Texture> {
public:
    TextureManager() : ResourceManager("textures.cfg") {
    }

    // Decodes the image files of these textures on all cores ahead of time, so the
    // RequireResource calls that follow only have to upload them. Decoding PNGs is
    // most of the loading time, and in a Debug build (debug SFML) it is very slow.
    void Prefetch(const std::vector<std::string> &i_ids) {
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
        std::vector<sf::Image> images(paths.size());
        std::vector<char> loaded(paths.size(), 0);
        std::atomic<std::size_t> next{0};
        const auto work = [&]() {
            for (std::size_t i = next++; i < paths.size(); i = next++) {
                loaded[i] = images[i].loadFromFile(Utils::GetWorkingDirectory() + paths[i]) ? 1 : 0;
            }
        };
        // SFML reports decoding errors on one shared stream, which is not safe to write
        // from several threads: mute it while decoding. A file that fails here is
        // loaded again (and reported) by the normal load.
        std::streambuf *errors = sf::err().rdbuf(nullptr);
        const unsigned cores = std::max(1u, std::thread::hardware_concurrency());
        const std::size_t count = std::min<std::size_t>(cores, paths.size());
        std::vector<std::thread> threads;
        for (std::size_t t = 1; t < count; ++t) { threads.emplace_back(work); }
        work();
        for (std::thread &thread: threads) { thread.join(); }
        sf::err().rdbuf(errors);
        sf::err().clear();
        for (std::size_t i = 0; i < paths.size(); ++i) {
            if (loaded[i]) { m_decoded[paths[i]] = std::move(images[i]); }
        }
    }

    // Frees decoded images that nothing asked for after a Prefetch.
    void DropPrefetched() { m_decoded.clear(); }

    sf::Texture *Load(const std::string &i_path) {
        sf::Texture *texture = new sf::Texture();
        std::string path = Utils::GetWorkingDirectory() + i_path;
        const auto decoded = m_decoded.find(i_path);
        if (decoded != m_decoded.end()) {
            const bool uploaded = texture->loadFromImage(decoded->second);
            m_decoded.erase(decoded);
            if (uploaded) { return texture; }
        }
        if (!texture->loadFromFile(path)) {
            // A missing file must not stop the game: sprites, tiles and their
            // animations keep working on a visible placeholder, and the file is
            // reported once (the placeholder is cached like any other texture).
            std::cerr << "! Missing texture, using a placeholder: " << i_path << "\n";
            if (!MakePlaceholder(*texture)) {
                delete texture;
                texture = nullptr;
            }
        }
        return texture;
    }

private:
    std::unordered_map<std::string, sf::Image> m_decoded;

    // A dim checkerboard that repeats, so any texture rect a sprite sheet or a
    // tileset asks for is covered.
    static bool MakePlaceholder(sf::Texture &o_texture) {
        constexpr unsigned int size = 32;
        sf::Image image;
        image.create(size, size);
        for (unsigned int y = 0; y < size; ++y) {
            for (unsigned int x = 0; x < size; ++x) {
                const bool dark = ((x / 8) + (y / 8)) % 2 == 0;
                image.setPixel(x, y, dark ? sf::Color(40, 18, 40) : sf::Color(110, 40, 110));
            }
        }
        if (!o_texture.loadFromImage(image)) { return false; }
        o_texture.setRepeated(true);
        return true;
    }
};
