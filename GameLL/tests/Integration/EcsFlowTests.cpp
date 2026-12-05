// Game-logic flows through the real SystemManager, EntityManagerNew and message
// bus, without a window: entities are built in code and driven with messages.

#include <gtest/gtest.h>

#include "C_HP.h"
#include "C_State.h"
#include "C_Type.h"
#include "C_Weapon.h"
#include "EntityManagerNew.h"
#include "EventManager.h"
#include "StateManager.h"
#include "SystemManager.h"

namespace {
    struct MessageCounter : Observer {
        int count = 0;
        int lastReceiver = -1;

        void Notify(const Message &i_message) override {
            ++count;
            lastReceiver = i_message.m_receiver;
        }
    };
}

class EcsFlowTest : public ::testing::Test {
protected:
    EcsFlowTest() : m_entities(&m_systems, nullptr, nullptr) {
        m_context.m_eventManager = &m_events;
        m_context.m_systemManager = &m_systems;
        m_context.m_entityManager = &m_entities;
        m_systems.SetSharedContext(&m_context);
        m_systems.SetEntityManager(&m_entities);
    }

    EntityId Spawn(std::initializer_list<Component> i_components) {
        Bitmask mask;
        for (Component component: i_components) { mask.turnOnBit((unsigned int) component); }
        return static_cast<EntityId>(m_entities.AddEntity(mask));
    }

    template<class T>
    T *Get(EntityId i_entity, Component i_component) {
        return m_entities.GetComponent<T>(i_entity, i_component);
    }

    void Send(EntityMessage i_type, int i_receiver, int i_value = 0, int i_sender = -1) {
        Message message((MessageType) i_type);
        message.m_receiver = i_receiver;
        message.m_sender = i_sender;
        message.m_int = i_value;
        m_systems.GetMessageHandler()->Dispatch(message);
    }

    // Order matters: the context and event manager must outlive the systems.
    SharedContext m_context;
    EventManager m_events;
    SystemManager m_systems;
    EntityManagerNew m_entities;
};

TEST_F(EcsFlowTest, MessageFieldsStartZeroed) {
    const Message message((MessageType) EntityMessage::Move);
    EXPECT_EQ(message.m_sender, -1);
    EXPECT_EQ(message.m_receiver, -1);
    EXPECT_EQ(message.m_oldState, 0);
    EXPECT_EQ(message.m_int, 0);
}

TEST_F(EcsFlowTest, SwitchStateChangesTheEntityState) {
    const EntityId player = Spawn({Component::State});
    ASSERT_EQ(Get<C_State>(player, Component::State)->GetState(), EntityState::Idle);
    Send(EntityMessage::Switch_State, player, (int) EntityState::Idle_Crouch);
    EXPECT_EQ(Get<C_State>(player, Component::State)->GetState(), EntityState::Idle_Crouch);
}

TEST_F(EcsFlowTest, HealingRaisesHealthUpTo100) {
    const EntityId player = Spawn({Component::HP, Component::Type});
    Get<C_Type>(player, Component::Type)->SetType(EntityType::Player);
    auto *hp = Get<C_HP>(player, Component::HP);
    hp->SetHealth(40);
    Send(EntityMessage::Healed, player, 50);
    EXPECT_EQ(hp->GetHealth(), 90);
    Send(EntityMessage::Healed, player, 50);
    EXPECT_EQ(hp->GetHealth(), 100);
}

TEST_F(EcsFlowTest, LethalDamageKillsOnce) {
    MessageCounter dead;
    m_systems.GetMessageHandler()->Subscribe(EntityMessage::Dead, &dead);
    const EntityId zombie = Spawn({Component::HP, Component::Type, Component::State});
    Get<C_Type>(zombie, Component::Type)->SetType(EntityType::NPC);
    Get<C_HP>(zombie, Component::HP)->SetHealth(30);

    Send(EntityMessage::Attack_Finished, zombie, 20);
    EXPECT_EQ(Get<C_HP>(zombie, Component::HP)->GetHealth(), 10);
    EXPECT_EQ(dead.count, 0);

    Send(EntityMessage::Attack_Finished, zombie, 20);
    EXPECT_EQ(Get<C_HP>(zombie, Component::HP)->GetHealth(), 0);
    EXPECT_EQ(dead.count, 1);
    EXPECT_EQ(dead.lastReceiver, (int) zombie);
    EXPECT_EQ(Get<C_State>(zombie, Component::State)->GetState(), EntityState::Dying);

    // Regression: hitting the corpse again sent Dead (and restarted dying) every time.
    Send(EntityMessage::Attack_Finished, zombie, 20);
    EXPECT_EQ(dead.count, 1);
    m_systems.GetMessageHandler()->Unsubscribe(EntityMessage::Dead, &dead);
}

// Regression: S_HP dereferenced the HP component of whatever was hit.
TEST_F(EcsFlowTest, DamageToAnEntityWithoutHealthIsIgnored) {
    const EntityId crate = Spawn({Component::State});
    Send(EntityMessage::Attack_Finished, crate, 20);
    SUCCEED();
}

TEST_F(EcsFlowTest, WeaponEquippedMessageEquipsTheItem) {
    const EntityId player = Spawn({Component::Weapon, Component::Movable, Component::Position, Component::State});
    Send(EntityMessage::Weapon_Equiped, player, 6, player);
    auto *weapon = Get<C_Weapon>(player, Component::Weapon);
    ASSERT_NE(weapon, nullptr);
    EXPECT_TRUE(weapon->GetWeaponEquiped());
    EXPECT_EQ(weapon->GetSelectedItem(), 6u);
}

// Regression: equipping read the attack state of m_sender, which held an item id.
TEST_F(EcsFlowTest, EquippingDoesNotNeedASenderEntity) {
    const EntityId player = Spawn({Component::Weapon, Component::Movable, Component::Position});
    Send(EntityMessage::Weapon_Equiped, player, 6, /*sender*/ 12345);
    EXPECT_TRUE(Get<C_Weapon>(player, Component::Weapon)->GetWeaponEquiped());
}

TEST_F(EcsFlowTest, AttacksFromEntitiesWithoutStateAreIgnored) {
    const EntityId turret = Spawn({Component::Weapon, Component::Movable, Component::Position});
    Send(EntityMessage::Attack_Melee, -1, 0, (int) turret);
    SUCCEED();
}
