#pragma once
#include "C_Base.h"

enum class EntityState {
    Idle, Walking, Attack_Gun, Attack_Melee, Attack_Crouch, Hurt, Dying, Changing_Axis,
    Run, Run_Crouch, Idle_Crouch, Interacted, Uniteracted, Closed,
    Opened, Strafe_Left, Strafe_Right, Taunt, Reload,
    WakeUp,
    Targeting, Targeting_Run
};

class C_State : public C_Base {
public:
    C_State() : C_Base(Component::State), m_delay(0.0f) {
    }

    void ReadIn(std::stringstream &i_stream) {
        unsigned int state = 0;
        i_stream >> state;
        m_state = (EntityState) state;
    }

    EntityState GetState() { return m_state; }
    EntityState GetOldState() { return m_oldState; }

    void SetState(EntityState i_state) {
        m_state = i_state;
    }

    void SetOldState(const EntityState &i_state) {
        m_oldState = i_state;
    }

    float &GetDelay() { return m_delay; }

    void SetDelay(const float &i_delay) {
        m_delay = i_delay;
    }

private:
    EntityState m_state = EntityState::Idle;
    EntityState m_oldState = EntityState::Idle;
    float m_delay;
};
