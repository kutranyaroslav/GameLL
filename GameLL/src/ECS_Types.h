#pragma once
using ComponentType = unsigned int;
#define N_COMPONENT_TYPES 17

enum class Component {
    Position = 0, SpriteSheet, State, Movable, Controller, Collidable, SoundEmitter, SoundListener,
    LightSource, Particles,/*made only for actors for now >*/ Interactable, Inventory, Type, HP, Weapon, NPC,Skeleton
};

enum class System {
    Renderer = 0, Movement, Collision, Control, State, SheetAnimation, Sound, Lighting, Particles,
    Interaction, Health, Weapon, NPC,SkeletonAnimation
};
