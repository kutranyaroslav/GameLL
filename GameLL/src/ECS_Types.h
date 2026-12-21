#pragma once
using ComponentType = unsigned int;
#ifdef GAMELL_ENABLE_3D
#define N_COMPONENT_TYPES 17
#else
#define N_COMPONENT_TYPES 16
#endif
#define N_COMPONENT_TYPES 17

enum class Component {
    Position = 0, SpriteSheet, State, Movable, Controller, Collidable, SoundEmitter, SoundListener,
    LightSource, Particles,/*made only for actors for now >*/ Interactable, Inventory, Type, HP, Weapon, NPC,Skeleton
    ,
#ifdef GAMELL_ENABLE_3D
    Model3D = 16
#endif
};

enum class System {
    Renderer = 0, Movement, Collision, Control, State, SheetAnimation, Sound, Lighting, Particles,
    Interaction, Health, Weapon, NPC,SkeletonAnimation
#ifdef GAMELL_ENABLE_3D
    Model3DAnimation
#endif
};
