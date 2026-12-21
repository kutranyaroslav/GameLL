#pragma once
#include "dev/Profiler.h"
#include "SFML/Graphics.hpp"
#include "ResourceManager.h"

#include <algorithm>
#include <filesystem>
#include "JobSystem.h"
#include <fstream>
#include <vector>
#include <memory>

class TextureManager : public ResourceManager<TextureManager, sf::Texture> {
public:
    TextureManager() : ResourceManager("textures.cfg") {
    }

    // Parallel CPU preparation. Loading and binding textures stays on the owning thread.
    void Prefetch(const std::vector<std::string> &i_ids, JobSystem *jobs = nullptr);

    // Frees decoded images that nothing asked for after a Prefetch.
    void DropPrefetched() {
        GAMELL_PROFILE_SCOPE_VALUE("Textures / release prefetched images", m_decoded.size());
        m_decoded.clear();
    }

    // Optional atlas for small immutable sprite sheets. Its address and slots
    // are stable for the lifetime of the manager. Normal resources stay intact.
    const sf::Texture *AtlasFor(const std::string &id, sf::Vector2f &offset);

    sf::Texture *Load(const std::string &i_path) {
        GAMELL_PROFILE_SCOPE_TEXT("TextureManager::Load", i_path);
        sf::Texture *texture = new sf::Texture();
        std::string path = Utils::GetWorkingDirectory() + i_path;
        const auto decoded = m_decoded.find(i_path);
        if (decoded != m_decoded.end()) {
            GAMELL_PROFILE_SCOPE("Textures / upload decoded image");
            const bool uploaded = texture->loadFromImage(decoded->second);
            if (uploaded) { Pack(i_path, decoded->second); }
            m_decoded.erase(decoded);
            if (uploaded) { return texture; }
        }
        GAMELL_PROFILE_SCOPE("Textures / synchronous read and upload");
        sf::Image image;
        if (image.loadFromFile(path) && texture->loadFromImage(image)) {
            Pack(i_path, image);
        } else {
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
    void Pack(const std::string &path, const sf::Image &image);
    std::unique_ptr<sf::Texture> m_atlas;
    std::unordered_map<std::string, sf::Vector2u> m_slots;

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
