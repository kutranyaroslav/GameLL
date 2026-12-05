#pragma once
#include "SFML/Graphics.hpp"
#include "ResourceManager.h"

class TextureManager : public ResourceManager<TextureManager, sf::Texture> {
public:
    TextureManager() : ResourceManager("textures.cfg") {
    }

    sf::Texture *Load(const std::string &i_path) {
        sf::Texture *texture = new sf::Texture();
        std::string path = Utils::GetWorkingDirectory() + i_path;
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
