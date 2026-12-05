#pragma once
enum class EntityMessage {
    Move, IsMoving, Frame_Change, State_Changed, Direction_Changed, Switch_State, Attack_Gun, Attack_Melee,
    Attack_Crouch, Dead,
    Interaction_Action, Interaction_Completed, Interaction_Started, Map_Changed, Healed, Attack_Finished,
    Save_PreviousState, Weapon_Equiped
};
