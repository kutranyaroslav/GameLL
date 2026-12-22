// Firearm rules through the real weapon system, inventory and message bus,
// without a window: rounds, fire rate, reloading from inventory ammunition,
// dry fire, automatic fire, switching and hits.

#include <gtest/gtest.h>

#include <sstream>

#include "C_Collidable.h"
#include "C_HP.h"
#include "C_Position.h"
#include "C_State.h"
#include "C_Type.h"
#include "C_Weapon.h"
#include "CraftManager.h"
#include "EntityManagerNew.h"
#include "EventManager.h"
#include "InventoryManager.h"
#include "ItemManager.h"
#include "S_Weapon.h"
#include "StateManager.h"
#include "SystemManager.h"

class WeaponFlowTest : public ::testing::Test {
protected:
    WeaponFlowTest() : m_crafts(&m_items), m_inventory(&m_items, &m_crafts), m_entities(&m_systems, nullptr, nullptr) {
        m_items.LoadItems();
        m_context.m_eventManager = &m_events;
        m_context.m_systemManager = &m_systems;
        m_context.m_entityManager = &m_entities;
        m_context.m_itemManager = &m_items;
        m_context.m_craftManager = &m_crafts;
        m_context.m_inventoryManager = &m_inventory;
        m_inventory.SetContext(&m_context);
        m_systems.SetSharedContext(&m_context);
        m_systems.SetEntityManager(&m_entities);
        m_weapons = m_systems.GetSystem<S_Weapon>(System::Weapon);

        Bitmask mask;
        for (Component c: {Component::Weapon, Component::Movable, Component::Position, Component::State, Component::Type}) {
            mask.turnOnBit((unsigned int) c);
        }
        m_player = static_cast<EntityId>(m_entities.AddEntity(mask));
        m_entities.GetComponent<C_Type>(m_player, Component::Type)->SetType(EntityType::Player);
        Aim({200.f, 0.f});
    }

    Items::ItemId Id(const std::string &i_name) { return m_items.GetIdByStringId(i_name); }

    void Give(const std::string &i_item, int i_amount) { ASSERT_TRUE(m_inventory.AddItem(Id(i_item), i_amount)); }

    void Equip(const std::string &i_item) {
        Give(i_item, 1);
        ASSERT_TRUE(m_weapons->SelectWeapon(m_player, Id(i_item)));
        Weapon()->m_cooldown = 0.f; // skip the raise time
    }

    // Aims (the reticle centre) at a world position; the player stands at 0, 0.
    void Aim(sf::Vector2f i_at) {
        auto *aim = Weapon()->GetAim();
        aim->setPosition(i_at - aim->getSize() * 0.5f);
        m_entities.GetComponent<C_State>(m_player, Component::State);
    }

    C_Weapon *Weapon() { return m_entities.GetComponent<C_Weapon>(m_player, Component::Weapon); }

    int Rounds() { return m_weapons->GetHudInfo(m_player).m_rounds; }

    void Run(float i_seconds, float i_step = 0.02f) {
        for (float t = 0.f; t < i_seconds; t += i_step) { m_weapons->Update(i_step); }
    }

    SharedContext m_context;
    EventManager m_events;
    ItemManager m_items;
    CraftManager m_crafts;
    InventoryManager m_inventory;
    SystemManager m_systems;
    EntityManagerNew m_entities;
    S_Weapon *m_weapons = nullptr;
    EntityId m_player = InvalidEntityId;
};

TEST_F(WeaponFlowTest, PistolShotsUseRoundsAtTheWeaponsRate) {
    Equip("WeaponDefault");
    EXPECT_EQ(Rounds(), 12);
    EXPECT_TRUE(m_weapons->TryFire(m_player));
    EXPECT_EQ(Rounds(), 11);
    EXPECT_FALSE(m_weapons->TryFire(m_player)); // still inside the fire interval
    EXPECT_EQ(Rounds(), 11);
    Run(0.3f);
    EXPECT_TRUE(m_weapons->TryFire(m_player));
    EXPECT_EQ(Rounds(), 10);
}

TEST_F(WeaponFlowTest, EachShotLeavesATracer) {
    Equip("Shotgun");
    Give("Shells", 6);
    m_weapons->TryFire(m_player);
    EXPECT_GE(m_weapons->GetEffects().TracerCount(), 7u); // one per pellet
}

TEST_F(WeaponFlowTest, PistolReloadNeedsNoAmmunition) {
    Equip("WeaponDefault");
    for (int i = 0; i < 12; ++i) {
        ASSERT_TRUE(m_weapons->TryFire(m_player));
        Run(0.3f);
    }
    // The last shot emptied the magazine and started a reload on its own.
    EXPECT_GE(m_weapons->GetHudInfo(m_player).m_reloadProgress, 0.f);
    Run(1.5f);
    EXPECT_EQ(Rounds(), 12);
    EXPECT_EQ(m_weapons->GetHudInfo(m_player).m_reserve, -1);
}

TEST_F(WeaponFlowTest, ShotgunReloadTakesShellsFromTheInventory) {
    Equip("Shotgun");
    Give("Shells", 8);
    for (int i = 0; i < 6; ++i) {
        ASSERT_TRUE(m_weapons->TryFire(m_player));
        Run(1.f);
    }
    Run(3.f);
    EXPECT_EQ(Rounds(), 6);
    EXPECT_EQ(m_inventory.CountItem(Id("Shells")), 2);
    EXPECT_EQ(m_weapons->GetHudInfo(m_player).m_reserve, 2);
}

TEST_F(WeaponFlowTest, ManualReloadTopsUpAPartialMagazine) {
    Equip("Shotgun");
    Give("Shells", 10);
    m_weapons->TryFire(m_player);
    Run(1.f);
    m_weapons->TryFire(m_player);
    EXPECT_EQ(Rounds(), 4);
    ASSERT_TRUE(m_weapons->StartReload(m_player));
    EXPECT_FALSE(m_weapons->TryFire(m_player)); // no shooting while reloading
    Run(3.f);
    EXPECT_EQ(Rounds(), 6);
    EXPECT_EQ(m_inventory.CountItem(Id("Shells")), 8);
    EXPECT_FALSE(m_weapons->StartReload(m_player)); // already full
}

TEST_F(WeaponFlowTest, WithoutAmmunitionTheGunClicksDry) {
    Equip("Shotgun");
    for (int i = 0; i < 6; ++i) {
        m_weapons->TryFire(m_player);
        Run(1.f);
    }
    EXPECT_EQ(Rounds(), 0);
    EXPECT_LT(m_weapons->GetHudInfo(m_player).m_reloadProgress, 0.f); // nothing to reload with
    const std::size_t tracers = m_weapons->GetEffects().TracerCount();
    EXPECT_TRUE(m_weapons->TryFire(m_player)); // a click, not a shot
    EXPECT_EQ(m_weapons->GetEffects().TracerCount(), tracers);
    EXPECT_EQ(Rounds(), 0);
}

TEST_F(WeaponFlowTest, AutomaticWeaponsFireWhileTheTriggerIsHeld) {
    Equip("SMG");
    Give("Ammo9mm", 60);
    m_entities.GetComponent<C_State>(m_player, Component::State);
    // Automatic fire only happens while aiming.
    Message aim((MessageType) EntityMessage::Switch_State);
    aim.m_receiver = static_cast<int>(m_player);
    aim.m_int = static_cast<int>(EntityState::Targeting);
    m_systems.GetMessageHandler()->Dispatch(aim);
    m_weapons->SetTriggerHeld(m_player, true);
    Run(1.f, 0.01f);
    m_weapons->SetTriggerHeld(m_player, false);
    const int fired = 30 - Rounds();
    EXPECT_GE(fired, 10); // 0.085 s between shots
    EXPECT_LE(fired, 13);
    const int after = Rounds();
    Run(1.f);
    EXPECT_EQ(Rounds(), after); // released: no more shots
}

TEST_F(WeaponFlowTest, SwitchingCyclesCarriedWeaponsAndCancelsAReload) {
    Equip("WeaponDefault");
    Give("Shotgun", 1);
    Give("SMG", 1);
    ASSERT_TRUE(m_weapons->SelectWeapon(m_player, Id("WeaponDefault")));
    m_weapons->TryFire(m_player);
    ASSERT_TRUE(m_weapons->StartReload(m_player));
    ASSERT_TRUE(m_weapons->CycleWeapon(m_player, 1));
    EXPECT_EQ(Weapon()->GetSelectedItem(), Id("Shotgun"));
    EXPECT_LT(m_weapons->GetHudInfo(m_player).m_reloadProgress, 0.f);
    ASSERT_TRUE(m_weapons->CycleWeapon(m_player, 1));
    EXPECT_EQ(Weapon()->GetSelectedItem(), Id("SMG"));
    ASSERT_TRUE(m_weapons->CycleWeapon(m_player, 1));
    EXPECT_EQ(Weapon()->GetSelectedItem(), Id("WeaponDefault"));
    ASSERT_TRUE(m_weapons->CycleWeapon(m_player, -1));
    EXPECT_EQ(Weapon()->GetSelectedItem(), Id("SMG"));
    ASSERT_TRUE(m_weapons->SelectWeaponSlot(m_player, 1));
    EXPECT_EQ(Weapon()->GetSelectedItem(), Id("Shotgun"));
    // Each weapon keeps its own magazine.
    EXPECT_EQ(Weapon()->GetRounds(Id("WeaponDefault"), 12), 11);
}

TEST_F(WeaponFlowTest, CannotSelectAWeaponThatIsNotCarried) {
    Equip("WeaponDefault");
    EXPECT_FALSE(m_weapons->SelectWeapon(m_player, Id("Shotgun")));
    EXPECT_FALSE(m_weapons->SelectWeapon(m_player, Id("AidKit")));
    EXPECT_FALSE(m_weapons->SelectWeaponSlot(m_player, 5));
}

TEST_F(WeaponFlowTest, NumberKeysSelectWeaponsInCatalogOrder) {
    Equip("WeaponDefault");
    std::string name;
    EXPECT_FALSE(m_weapons->SelectWeaponSlot(m_player, 1, &name));   // key 2: shotgun, not carried
    EXPECT_FALSE(name.empty());
    Give("SMG", 1);
    ASSERT_TRUE(m_weapons->SelectWeaponSlot(m_player, 2));            // key 3: SMG, even without the shotgun
    EXPECT_EQ(Weapon()->GetSelectedItem(), Id("SMG"));
    ASSERT_TRUE(m_weapons->SelectWeaponSlot(m_player, 0));            // key 1: pistol
    EXPECT_EQ(Weapon()->GetSelectedItem(), Id("WeaponDefault"));
}

TEST_F(WeaponFlowTest, ShotsHitTheNearestEnemyInLine) {
    Equip("WeaponDefault");
    Bitmask mask;
    for (Component c: {Component::Position, Component::State, Component::Collidable, Component::Type, Component::HP,
                       Component::NPC}) {
        mask.turnOnBit((unsigned int) c);
    }
    auto spawn = [&](sf::Vector2f i_at) {
        const auto zombie = static_cast<EntityId>(m_entities.AddEntity(mask));
        m_entities.GetComponent<C_Type>(zombie, Component::Type)->SetType(EntityType::NPC);
        auto *collider = m_entities.GetComponent<C_Collidable>(zombie, Component::Collidable);
        std::stringstream box("20 40 0 0 1");
        collider->ReadIn(box);
        m_entities.GetComponent<C_Position>(zombie, Component::Position)->SetPosition(i_at);
        collider->SetPosition(i_at);
        return zombie;
    };
    const EntityId near = spawn({120.f, 0.f}), far = spawn({180.f, 0.f}), aside = spawn({120.f, 150.f});
    Aim({300.f, 0.f});
    ASSERT_TRUE(m_weapons->TryFire(m_player));
    EXPECT_EQ(m_entities.GetComponent<C_HP>(near, Component::HP)->GetHealth(), 80);
    EXPECT_EQ(m_entities.GetComponent<C_HP>(far, Component::HP)->GetHealth(), 100);
    EXPECT_EQ(m_entities.GetComponent<C_HP>(aside, Component::HP)->GetHealth(), 100);
}

namespace {
    EntityId SpawnZombie(EntityManagerNew &i_entities, sf::Vector2f i_at) {
        Bitmask mask;
        for (Component c: {Component::Position, Component::State, Component::Collidable, Component::Type, Component::HP,
                           Component::NPC}) {
            mask.turnOnBit((unsigned int) c);
        }
        const auto zombie = static_cast<EntityId>(i_entities.AddEntity(mask));
        i_entities.GetComponent<C_Type>(zombie, Component::Type)->SetType(EntityType::NPC);
        auto *collider = i_entities.GetComponent<C_Collidable>(zombie, Component::Collidable);
        std::stringstream box("20 40 0 0 1");
        collider->ReadIn(box);
        i_entities.GetComponent<C_Position>(zombie, Component::Position)->SetPosition(i_at);
        collider->SetPosition(i_at);
        return zombie;
    }
}

TEST_F(WeaponFlowTest, NoGrenadeNoThrow) {
    Equip("WeaponDefault");
    EXPECT_EQ(m_weapons->GrenadeCount(), 0);
    EXPECT_FALSE(m_weapons->ThrowGrenade(m_player));
}

TEST_F(WeaponFlowTest, ThrowingUsesAGrenadeAndRespectsTheCooldown) {
    Equip("WeaponDefault");
    Give("Grenade", 3);
    std::string name;
    EXPECT_EQ(m_weapons->GrenadeCount(&name), 3);
    EXPECT_FALSE(name.empty());
    ASSERT_TRUE(m_weapons->ThrowGrenade(m_player));
    EXPECT_EQ(m_weapons->GrenadeCount(), 2);
    EXPECT_EQ(m_weapons->LiveGrenades(), 1u);
    EXPECT_FALSE(m_weapons->ThrowGrenade(m_player)); // cooldown
    Run(1.f);
    EXPECT_TRUE(m_weapons->ThrowGrenade(m_player));
    EXPECT_EQ(m_weapons->GrenadeCount(), 1);
}

// The player stands at 0, 0; aiming puts the grenade on the reticle (here 80 units to the right).
TEST_F(WeaponFlowTest, TheBlastHurtsWhatIsInsideItsRadiusAfterTheFuse) {
    Equip("WeaponDefault");
    Give("Grenade", 1);
    Bitmask hp;
    hp.turnOnBit((unsigned int) Component::HP);
    m_entities.AddComponent(m_player, Component::HP);
    m_systems.EntityModified(m_player, Bitmask(0xFFFF));
    Message aim((MessageType) EntityMessage::Switch_State);
    aim.m_receiver = static_cast<int>(m_player);
    aim.m_int = static_cast<int>(EntityState::Targeting);
    m_systems.GetMessageHandler()->Dispatch(aim);
    Aim({80.f, 0.f});
    const EntityId close = SpawnZombie(m_entities, {130.f, 0.f});
    const EntityId far = SpawnZombie(m_entities, {500.f, 0.f});
    ASSERT_TRUE(m_weapons->ThrowGrenade(m_player));
    Run(1.f);
    EXPECT_EQ(m_entities.GetComponent<C_HP>(close, Component::HP)->GetHealth(), 100); // still ticking
    Run(2.f);
    EXPECT_EQ(m_weapons->LiveGrenades(), 0u);
    EXPECT_LT(m_entities.GetComponent<C_HP>(close, Component::HP)->GetHealth(), 100);
    EXPECT_EQ(m_entities.GetComponent<C_HP>(far, Component::HP)->GetHealth(), 100);
    // Thrown short, so the thrower is inside the blast as well.
    EXPECT_LT(m_entities.GetComponent<C_HP>(m_player, Component::HP)->GetHealth(), 100);
    EXPECT_GT(m_weapons->GetEffects().SmokeCount(), 0u); // the flash is over, the smoke lingers
}

#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"

TEST_F(WeaponFlowTest, ModelSocketsFollowAimAndInventory) {
    ASSERT_TRUE(m_entities.AddComponent(m_player, Component::Model3D));
    auto *c = m_entities.GetComponent<C_Model3D>(m_player, Component::Model3D);
    auto *system = m_systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
    std::stringstream config("agent.glb 32 0 32 0 weapon.WeaponDefault=pistol.glb weapon.Shotgun=rifle.glb");
    c->ReadIn(config);
    ASSERT_TRUE(c->open(system->models, c->file));
    auto *state = m_entities.GetComponent<C_State>(m_player, Component::State);
    state->SetState(EntityState::Targeting);
    Equip("WeaponDefault");
    system->Update(.15f);
    sf::Vector2f gun, hand;
    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", gun));
    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "weapon_socket", hand));
    EXPECT_NEAR(gun.x - hand.x, .54f * 32, .1f);
    EXPECT_TRUE(m_weapons->TryFire(m_player));
    EXPECT_GT(c->pose->recoil, 0);
    EXPECT_EQ(Rounds(), 11);
    Equip("Shotgun");
    system->Update(.1f);
    sf::Vector2f other;
    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", other));
    EXPECT_EQ(c->equipped, "Shotgun");
    EXPECT_NE(gun, other);
    c->enabled = false;
    EXPECT_FALSE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", other));
    system->legacyAttachment = [](EntityId, const std::string &, sf::Vector2f &out) {
        out = {9, 8};
        return true;
    };
    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", other));
    EXPECT_EQ(other, sf::Vector2f(9, 8));
}
#endif

#ifdef GAMELL_ENABLE_3D
#include "C_Interactable.h"
TEST_F(WeaponFlowTest, ModelMuzzleBeyondClosedDoorDoesNotBypassCover) {
    Equip("WeaponDefault");
    auto *system = m_systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
    ASSERT_TRUE(m_entities.AddComponent(m_player, Component::Model3D));
    auto *model = m_entities.GetComponent<C_Model3D>(m_player, Component::Model3D);
    std::stringstream config("agent.glb 32 0 32 0 weapon.WeaponDefault=pistol.glb");
    model->ReadIn(config);
    ASSERT_TRUE(model->open(system->models, model->file));
    auto victim = SpawnZombie(m_entities, {100, 0});
    Bitmask mask;
    for (auto component : {Component::Type, Component::Position, Component::Collidable, Component::Interactable}) {
        mask.turnOnBit(unsigned(component));
    }
    auto door = m_entities.AddEntity(mask);
    m_entities.GetComponent<C_Type>(door, Component::Type)->SetType(EntityType::Door);
    m_entities.GetComponent<C_Collidable>(door, Component::Collidable)->SetCollidable({10, -70, 5, 140});
    ASSERT_TRUE(m_weapons->TryFire(m_player));
    sf::Vector2f muzzle;
    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", muzzle));
    EXPECT_GT(muzzle.x, 15);
    std::vector<CombatEffects::Light> lights;
    m_weapons->GetEffects().CollectLights(lights);
    ASSERT_FALSE(lights.empty());
    EXPECT_NEAR(lights.front().m_position.x, 10.f, .001f);
    EXPECT_EQ(m_weapons->GetEffects().TracerCount(), 0u);
    EXPECT_EQ(m_weapons->GetEffects().FlashCount(), 1u);
    EXPECT_EQ(m_entities.GetComponent<C_HP>(victim, Component::HP)->GetHealth(), 100);
    Run(.4f);
    m_entities.GetComponent<C_Interactable>(door, Component::Interactable)->SetDoorOpened(true);
    ASSERT_TRUE(m_weapons->TryFire(m_player));
    EXPECT_EQ(m_entities.GetComponent<C_HP>(victim, Component::HP)->GetHealth(), 80);
}
#endif
