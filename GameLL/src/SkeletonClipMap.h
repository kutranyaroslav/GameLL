//
// Created by mariakutran on 13.12.2026.
//

#ifndef GAMELL_SKELETONCLIPMAP_H
#define GAMELL_SKELETONCLIPMAP_H
#pragma once

#include <optional>
#include <string>
#include <unordered_map>

#include "SkeletonTypes.h"

struct ClipKey {
    SkeletonAction action;
    Facing8 direction;
    bool operator==(const ClipKey& other) const {
        return action == other.action && direction == other.direction;
    }
};
struct ClipKeyHash {
    std::size_t operator()(const ClipKey& k) const {
        const auto action = static_cast<std::size_t>(k.action);
        const auto direction = static_cast<std::size_t>(k.direction);
        return (action << 8) | direction;
    }
};

struct ClipDefinition {
    std::string clipName;
    bool mirrorX = false;
    bool loop = false;
};

enum class AnimationSource {
    Skeleton,
    SpriteSheet
};
struct ResolvedAnimation {
    ResolvedAnimation(const AnimationSource& i_source,const std::string&i_clipName,
        const bool& i_mirrorX, const bool& i_loop ) {
        source = i_source;
        clipName = i_clipName;
        mirrorX = i_mirrorX;
        loop = i_loop;
    }
    AnimationSource source = AnimationSource::SpriteSheet;
    std::string clipName;
    bool mirrorX  = false;
    bool loop    = false;
};

class SkeletonClipMap {
public:
    void Add(SkeletonAction i_action, Facing8 i_direction,ClipDefinition i_clipDefinition) {
        m_clips[{i_action, i_direction}] = std::move(i_clipDefinition);
    }
    const ClipDefinition* Find(SkeletonAction i_action, Facing8 i_direction)const{
        const auto itr = m_clips.find({i_action, i_direction});
        if (itr == m_clips.end()) { return nullptr; }
        return &itr->second;

    }

private:
    std::unordered_map <ClipKey, ClipDefinition, ClipKeyHash> m_clips;
};

 inline SkeletonClipMap BuildOperativeClipMap() {
    SkeletonClipMap map;
    for (std::size_t i = 0; i < SkeletonDirectionNames.size(); i++ ) {
        const auto direction = (Facing8) i;
        const std::string suffix = SkeletonDirectionNames[i];
        auto add = [&](SkeletonAction action,
                       const std::string& animation, bool loop) {
            map.Add(action, direction, {animation + suffix, false, loop});
        };

        add(SkeletonAction::Idle, "Idle", true);
        add(SkeletonAction::Walk, "Walk", true);
        add(SkeletonAction::Run, "Run", true);

        add(SkeletonAction::AimIdle, "AimingIdle", true);
        add(SkeletonAction::AimRun, "AimingRun", true);

        add(SkeletonAction::Shoot, "Shoot", false);
        add(SkeletonAction::Reload, "Reload", false);
        add(SkeletonAction::WeaponSwitch, "WeaponSwitch", false);

        add(SkeletonAction::Hurt, "Hurt", false);
        add(SkeletonAction::Death, "Death", false);

    }
    return map;
}


#endif //GAMELL_SKELETONCLIPMAP_H
