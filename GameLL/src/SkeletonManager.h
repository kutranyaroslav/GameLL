//
// Created by mariakutran on 13.12.2026.
//

#ifndef GAMELL_SKELETONMANAGER_H
#define GAMELL_SKELETONMANAGER_H

#pragma once
#include "SFML/Graphics.hpp"
#include "ResourceManager.h"
#include <openbone/document.hpp>
#include <memory>
#include <iostream>


struct SkeletonResource {
    std::shared_ptr<const openbone::Document> document;
    std::unordered_map<std::string, std::unique_ptr<sf::Texture>> textures;

    const sf::Texture* GetTexture(const std::string& id,
                                  const std::string* source);
};

class SkeletonManager :
    public ResourceManager<SkeletonManager, SkeletonResource> {

public:
    SkeletonManager()
        : ResourceManager("skeletons.cfg") {}

    SkeletonResource* Load(const std::string& i_path) {
        try {
            auto document = openbone::loadFile(
                Utils::GetWorkingDirectory() + i_path
            );

            if (!document) {
                return nullptr;
            }

            auto result = std::make_unique<SkeletonResource>();
            result->document = std::move(document);
            return result.release();
        }
        catch (const std::exception& error) {
            std::cerr << "Skeleton loading failed: "
                      << i_path << '\n'
                      << error.what() << '\n';

            return nullptr;
        }
    }
};

#endif //GAMELL_SKELETONMANAGER_H
