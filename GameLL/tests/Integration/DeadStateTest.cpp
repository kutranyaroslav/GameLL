#include "EntityManagerNew.h"
#include "SystemManager.h"
#include "C_HP.h"
#include "C_State.h"
#include "C_Type.h"
#include "Observer.h"
#include "EntityMessages.h"
#include <gtest/gtest.h>

TEST(DeathIntegration, CharacterDiesFromLethalDamage) {
    SystemManager system;
    EntityManagerNew entities(&system);
    system.SetEntityManager(&entities);
    Bitmask req;
    req.turnOnBit((unsigned int)Component::HP);
    req.turnOnBit((unsigned int)Component::State);
    req.turnOnBit((unsigned int)Component::Type);
    const int id  = entities.AddEntity(req);
    ASSERT_GE(id , 0);
    auto* hp = entities.GetComponent<C_HP>(
        id, Component::HP
    );
    auto* state = entities.GetComponent<C_State>(
        id, Component::State
    );
    auto* type = entities.GetComponent<C_Type>(
        id, Component::Type
    );
    ASSERT_NE(hp, nullptr);
    ASSERT_NE(state, nullptr);
    ASSERT_NE(type, nullptr);
    hp->SetHealth(100);
    state->SetState(EntityState::Idle);
    state->SetOldState(EntityState::Idle);
    type->SetType(EntityType::NPC);
    Message m((MessageType)EntityMessage::Attack_Finished);
    m.m_receiver = id;
    m.m_int = 100;
    system.GetMessageHandler()->Dispatch(m);
    EXPECT_EQ(state->GetState(), EntityState::Dying);
    system.GetMessageHandler()->ProcessQueuedMessages();

    // Проверяем результат.
    EXPECT_FLOAT_EQ(hp->GetHealth(), 0.f);
    EXPECT_EQ(state->GetState(), EntityState::Dying);
}