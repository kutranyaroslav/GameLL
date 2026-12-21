//
// Created by mariakutran on 17.12.2026.
//
#include "SkeletonManager.h"



namespace {
    std::vector<std::uint8_t> DecodeEmbeddedPng(std::string_view source) {
        constexpr std::string_view  prefix = "data:image/png;base64,";
        constexpr std::string_view  alphabet =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        if (source.substr(0, prefix.size()) != prefix) {
            return {};
        }
        source.remove_prefix(prefix.size());
        std::vector<std::uint8_t> bytes;
        bytes.reserve(source.size()/4*3);
        std::uint32_t buffer = 0;
        int bits = 0;
        for (const char ch: source) {
            if (ch == '=') {
                break;
            }
            const auto digit = alphabet.find(ch);
            if (digit == std::string_view::npos) {
                return{};
            }
            buffer = (buffer << 6) | static_cast<std::uint32_t>(digit);
            bits += 6 ;
            if ( bits >= 8 ) {
                bits -= 8;
                bytes.push_back(static_cast<std::uint8_t> (buffer >> bits) );
            }
        }
        return bytes;

    }


}

const sf::Texture *SkeletonResource::GetTexture(const std::string &id, const std::string *source) {
    auto [entry, added] = textures.try_emplace(id);
    if (!added) {
        return entry->second.get();
    }
    if (!source) {
        return nullptr;
    }
    const auto bytes = DecodeEmbeddedPng(*source);
    auto texture = std::make_unique<sf::Texture>();
    if (bytes.empty()
        || !texture->loadFromMemory(bytes.data(), bytes.size())) {
        return nullptr;
    }
    texture->setSmooth(!document->textureSampling(id).nearest());
    entry->second = std::move(texture);
    return entry->second.get();

}
