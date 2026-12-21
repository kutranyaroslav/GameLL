#include "dev/Profiler.h"
#include "GUI_CameraFeed.h"
#include "Utilitites.h"
#include <cmath>

GUI_CameraFeed::GUI_CameraFeed(const std::string &name, GUI_Interface *owner)
    : GUI_Element(name, GUI_ElementType::CameraFeed, owner) {
}

void GUI_CameraFeed::ReadIn(std::stringstream &input) {
    std::string asset;
    input >> asset;
    const std::string path = Utils::GetWorkingDirectory() + asset;
    std::ifstream index(path + ".idx");
    m_clip.open(path + ".mjpg", std::ios::binary | std::ios::ate);
    unsigned int fps = 0;
    if (!(index >> fps) || !m_clip || !fps || fps > 120) {
        std::cerr << "Cannot open camera feed: " << asset << '\n';
        return;
    }
    const std::streamoff end = m_clip.tellg();
    std::streamoff offset;
    while (index >> offset) {
        if (offset < 0 || offset > end ||
            (!m_offsets.empty() && offset <= m_offsets.back())) { return; }
        m_offsets.push_back(offset);
    }
    if (!index.eof() || m_offsets.size() < 2 ||
        m_offsets.front() != 0 || m_offsets.back() != end) { return; }
    m_fps = fps;
    Restart();
}

bool GUI_CameraFeed::ShowFrame(std::size_t frame) {
    const auto bytes = m_offsets[frame + 1] - m_offsets[frame];
    if (bytes > 8 * 1024 * 1024) { return false; }
    m_bytes.resize(static_cast<std::size_t>(bytes));
    m_clip.clear();
    m_clip.seekg(m_offsets[frame]);
    if (!m_clip.read(reinterpret_cast<char *>(m_bytes.data()), bytes)) { return false; }
    sf::Image image;
    if (!image.loadFromMemory(m_bytes.data(), m_bytes.size())) { return false; }
    if (m_texture.getSize() != image.getSize()) {
        if (!m_texture.loadFromImage(image)) { return false; }
        m_texture.setSmooth(true);
        m_sprite.setTexture(m_texture, true);
    } else {
        m_texture.update(image);
    }
    m_frame = frame;
    return true;
}

void GUI_CameraFeed::Restart() {
    m_time = 0.0;
    if (m_fps && (!m_sprite.getTexture() || m_frame != 0) && !ShowFrame(0)) {
        m_fps = 0;
    }
}

void GUI_CameraFeed::Update(float seconds) {
    if (!m_fps || seconds <= 0.f) { return; }
    const std::size_t count = m_offsets.size() - 1;
    m_time = std::fmod(m_time + seconds, static_cast<double>(count) / m_fps);
    const auto frame = static_cast<std::size_t>(m_time * m_fps) % count;
    if (frame != m_frame && !ShowFrame(frame)) { m_fps = 0; }
}

void GUI_CameraFeed::DrawOverlay(sf::RenderTarget *target) {
    GAMELL_PROFILE_SCOPE("GUI_CameraFeed::DrawOverlay");
    if (!GetActive() || !m_sprite.getTexture()) { return; }
    const auto pixels = m_texture.getSize();
    m_sprite.setPosition(GetGlobalPosition());
    m_sprite.setScale(GetSize().x / pixels.x, GetSize().y / pixels.y);
    target->draw(m_sprite);
}
