#pragma once

using ComponentType = unsigned int;

#ifdef GAMELL_ENABLE_3D
#define N_COMPONENT_TYPES 18
#else
#define N_COMPONENT_TYPES 17
#endif

enum class Component {
    Position = 0,
    SpriteSheet,
    State,
    Movable,
    Controller,
    Collidable,
    SoundEmitter,
    SoundListener,
    LightSource,
    Particles,
    Interactable,
    Inventory,
    Type,
    HP,
    Weapon,
    NPC,
    Skeleton = 16,

#ifdef GAMELL_ENABLE_3D
    Model3D = 17,
#endif
};

enum class System {
    Renderer = 0,
    Movement,
    Collision,
    Control,
    State,
    SheetAnimation,
    Sound,
    Lighting,
    Particles,
    Interaction,
    Health,
    Weapon,
    NPC,
    SkeletonAnimation,

#ifdef GAMELL_ENABLE_3D
    Model3DAnimation,
#endif
};