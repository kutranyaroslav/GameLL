//
// Created by mariakutran on 29.11.2026.
//

#include "S_Weapon.h"

#include "C_Collidable.h"
#include "C_SpriteSheet.h"
#include "C_Weapon.h"
#include "C_Movable.h"
#include "S_NPC.h"
#include "S_Collision.h"
#include "Ballistics.h"
#include "C_HP.h"
#include "C_Type.h"
#include "C_Interactable.h"
#include "InventoryManager.h"
#include "ItemManager.h"
#include "World.h"
#include "Map.h"
#include "Window.h"
#include "SoundManager.h"
#include <cmath>

S_Weapon::S_Weapon(SystemManager *i_systemManager) : S_Base(System::Weapon, i_systemManager),
                                                     m_rng(std::random_device{}()) {
    m_catalog.Load();
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Weapon);
    req.turnOnBit((unsigned int) Component::Movable);
    req.turnOnBit((unsigned int) Component::Position);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Gun, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Crouch, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Melee, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Weapon_Equiped, this);
}

void S_Weapon::Update(float i_dT) {
    m_effects.Update(i_dT);
    auto *entities = m_systemMgr->GetEntityManager();
    for (EntityId entity: m_entities) {
        C_Weapon *weapon = entities->GetComponent<C_Weapon>(entity, Component::Weapon);
        if (!weapon) { continue; }
        weapon->m_cooldown = std::max(0.f, weapon->m_cooldown - i_dT);
        if (weapon->m_reloadLeft > 0.f) {
            weapon->m_reloadLeft -= i_dT;
            if (weapon->m_reloadLeft <= 0.f) {
                weapon->m_reloadLeft = 0.f;
                FinishReload(entity, weapon);
            }
        }
        if (!weapon->m_triggerHeld) { continue; }
        const WeaponDef *def = SelectedWeapon(entity, weapon);
        auto *state = entities->GetComponent<C_State>(entity, Component::State);
        const bool aiming = state && (state->GetState() == EntityState::Targeting ||
                                      state->GetState() == EntityState::Targeting_Run ||
                                      state->GetState() == EntityState::Attack_Gun);
        if (def && def->m_automatic && aiming) { TryFire(entity); }
    }
}

void S_Weapon::Notify(const Message &i_message) {
    EntityMessage m = (EntityMessage) i_message.m_type;
    // Equipping is not an attack: handle it before the attack-in-progress check below.
    // The item id travels in m_int; m_receiver is the entity that equips it.
    if (m == EntityMessage::Weapon_Equiped) {
        C_Weapon *weapon = m_systemMgr->GetEntityManager()->
                GetComponent<C_Weapon>(i_message.m_receiver, Component::Weapon);
        if (!weapon) { return; }
        weapon->SetWeaponEquiped(true);
        weapon->SetWeaponSelected(static_cast<Items::ItemId>(i_message.m_int));
        return;
    }
    C_State *state = m_systemMgr->GetEntityManager()->GetComponent<C_State>(i_message.m_sender, Component::State);
    if (!state) { return; }
    const EntityState current = state->GetState();
    // Gunfire is paced by the weapon's cooldown, so it may continue during the
    // firing animation; melee waits for its animation to end.
    const bool gunDuringGunAnimation = m == EntityMessage::Attack_Gun && current == EntityState::Attack_Gun;
    if (!gunDuringGunAnimation && (current == EntityState::Attack_Crouch || current == EntityState::Attack_Gun ||
                                   current == EntityState::Attack_Melee)) { return; }
    switch (m) {
        case EntityMessage::Attack_Gun: {
            HandleGunAttack(i_message.m_sender);
            break;
        }
        case EntityMessage::Attack_Crouch: {
            HandleCrouchAttack(i_message.m_sender);
            break;
        }
        case EntityMessage::Attack_Melee: {
            HandleMeleeAttack(i_message.m_sender);
            break;
        }
        default:
            break;
    }
}

void S_Weapon::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
}

void S_Weapon::LoadMaterial(const std::string &i_materialName) {
}

void S_Weapon::LoadMaterials() {
}

sf::Vector2f S_Weapon::GetAimDirection(const sf::Vector2f &i_entityPos, const sf::Vector2f &i_aimPos) {
    sf::Vector2f origin = i_entityPos;
    sf::Vector2f difference = i_aimPos - origin;
    float length = std::sqrt((difference.x * difference.x)
                             + (difference.y * difference.y));
    // Aiming at the entity's own position has no direction; callers check for a zero vector.
    if (length < 0.001f) { return sf::Vector2f(0.f, 0.f); }
    sf::Vector2f direction = difference / length;
    return direction;
}

// sender-> Animation Attack->  receiver-> Animation Hurt receiver-> handle damage
//i_sender the one who attacked and i_receiver the one who gets hurted
void S_Weapon::HandleCrouchAttack(const EntityId &i_sender) {
    auto entityMgr = m_systemMgr->GetEntityManager();
    C_Position *senderPos = entityMgr->GetComponent<C_Position>(i_sender, Component::Position);
    if (!senderPos) { return; }
    C_Weapon *weapon = entityMgr->GetComponent<C_Weapon>(i_sender, Component::Weapon);
    if (!weapon) { return; }
    auto *npcSystem = m_systemMgr->GetSystem<S_NPC>(System::NPC);
    if (!npcSystem) { return; }
    const auto receiver = npcSystem->FindTheClosestNpc(
        senderPos->GetPosition(), weapon->GetAttackCrouchRange());
    Items::ItemId weaponSelected = weapon->GetSelectedItem();
    const auto *item = m_systemMgr->GetSharedContext()
            ->m_itemManager->GetItemDef(weaponSelected);

    if (!item) {
        std::cerr << "Crouch: invalid weapon ID "
                << weaponSelected << '\n';
        return;
    }

    C_State *senderState = entityMgr->GetComponent<C_State>(i_sender, Component::State);
    if (!senderState) { return; }
    C_Movable *senderDir = entityMgr->GetComponent<C_Movable>(i_sender, Component::Movable);
    if (!senderDir) { return; }
    C_Position *receiverPos = entityMgr->GetComponent<C_Position>(receiver, Component::Position);
    C_Movable *receiverDir = entityMgr->GetComponent<C_Movable>(receiver, Component::Movable);
    // Only process hit registration and auto-facing if a valid receiver exists and is in range
    if (receiverDir && receiverPos && weapon->TargetReachable(EntityState::Attack_Crouch, senderPos->GetPosition(),
                                                              receiverPos->GetPosition(), senderDir->GetDirection())) {
        Direction attackDir = weapon->GetAttackDir(receiverPos->GetPosition(),
                                                   senderPos->GetPosition(), receiverDir->GetDirection());
        PendingAttack attack;
        attack.target = receiver;
        attack.damage = item->m_damage;
        attack.AttackDirection = attackDir;
        weapon->AddPendingAttack(attack);
        int direction = (int) weapon->GetAttackDir(senderPos->GetPosition(),
                                                   receiverPos->GetPosition(), senderDir->GetDirection());

        Message m2((MessageType) EntityMessage::Direction_Changed);
        m2.m_receiver = i_sender;
        m2.m_int = direction;
        m_systemMgr->GetMessageHandler()->Dispatch(m2);
    }
    //always plays the animation
    Message m1((MessageType) EntityMessage::Switch_State);
    m1.m_receiver = i_sender;
    m1.m_int = 4;
    m_systemMgr->GetMessageHandler()->Dispatch(m1);
}


void S_Weapon::HandleGunAttack(const EntityId &i_sender) {
    TryFire(i_sender);
}

const WeaponDef *S_Weapon::SelectedWeapon(const EntityId &i_entity, C_Weapon *i_weapon, Items::ItemId *o_item) {
    if (!i_weapon || !i_weapon->GetWeaponEquiped()) { return nullptr; }
    SharedContext *context = m_systemMgr->GetSharedContext();
    if (!context || !context->m_itemManager) { return nullptr; }
    const Items::ItemId id = i_weapon->GetSelectedItem();
    const Items::ItemDef *item = context->m_itemManager->GetItemDef(id);
    if (!item || item->m_category != Items::ItemCategory::Weapon) { return nullptr; }
    if (o_item) { *o_item = id; }
    if (const WeaponDef *def = m_catalog.Find(item->m_stringID)) { return def; }
    // A weapon item without a Weapons.cfg line: a pistol with the item's damage.
    m_fallback = WeaponDef();
    m_fallback.m_item = item->m_stringID;
    m_fallback.m_name = item->m_name;
    m_fallback.m_damage = static_cast<int>(item->m_damage);
    if (item->m_maxAmo > 0) { m_fallback.m_magazine = static_cast<int>(item->m_maxAmo); }
    return &m_fallback;
}

int S_Weapon::Reserve(const WeaponDef &i_def) {
    if (i_def.m_ammo.empty()) { return -1; }
    SharedContext *context = m_systemMgr->GetSharedContext();
    if (!context || !context->m_inventoryManager || !context->m_itemManager) { return 0; }
    const Items::ItemId ammo = context->m_itemManager->GetIdByStringId(i_def.m_ammo);
    return ammo == Items::INVALID_ITEM_ID ? 0 : context->m_inventoryManager->CountItem(ammo);
}

float S_Weapon::CurrentSpread(const EntityId &i_entity, const WeaponDef &i_def) {
    auto *entities = m_systemMgr->GetEntityManager();
    auto *movable = entities->GetComponent<C_Movable>(i_entity, Component::Movable);
    auto *state = entities->GetComponent<C_State>(i_entity, Component::State);
    const bool moving = (movable && (movable->GetVelocity().x != 0.f || movable->GetVelocity().y != 0.f)) ||
                        (state && state->GetState() == EntityState::Targeting_Run);
    return i_def.m_spread * (moving ? i_def.m_moveSpreadMultiplier : 1.f);
}

void S_Weapon::PlaySound(const std::string &i_sound, const sf::Vector2f &i_position, unsigned int i_elevation) {
    if (i_sound.empty()) { return; }
    SharedContext *context = m_systemMgr->GetSharedContext();
    if (!context || !context->m_soundManager) { return; }
    context->m_soundManager->Play(i_sound, sf::Vector3f(i_position.x, i_elevation * Sheet::Tile_Size, i_position.y));
}

void S_Weapon::ApplyHit(const EntityId &i_target, int i_damage, const sf::Vector2f &i_from) {
    auto *entities = m_systemMgr->GetEntityManager();
    Message damage((MessageType) EntityMessage::Attack_Finished);
    damage.m_receiver = i_target;
    damage.m_int = i_damage;
    m_systemMgr->GetMessageHandler()->Dispatch(damage);
    // Turn toward the shooter, and flinch unless that hit was fatal.
    auto *position = entities->GetComponent<C_Position>(i_target, Component::Position);
    auto *weapon = entities->GetComponent<C_Weapon>(i_target, Component::Weapon);
    if (position) {
        const sf::Vector2f away = i_from - position->GetPosition();
        Message facing((MessageType) EntityMessage::Direction_Changed);
        facing.m_receiver = i_target;
        const float angle = std::atan2(away.y, away.x);
        facing.m_int = (static_cast<int>(std::lround(angle / (3.14159265f / 4.f))) + 8) % 8;
        m_systemMgr->GetMessageHandler()->Dispatch(facing);
    }
    (void) weapon;
    auto *hp = entities->GetComponent<C_HP>(i_target, Component::HP);
    if (!hp || hp->GetHealth() > 0) {
        Message hurt((MessageType) EntityMessage::Switch_State);
        hurt.m_receiver = i_target;
        hurt.m_int = (int) EntityState::Hurt;
        m_systemMgr->GetMessageHandler()->Dispatch(hurt);
    }
}

bool S_Weapon::TryFire(const EntityId &i_entity) {
    auto *entities = m_systemMgr->GetEntityManager();
    C_Weapon *weapon = entities->GetComponent<C_Weapon>(i_entity, Component::Weapon);
    Items::ItemId itemId = Items::INVALID_ITEM_ID;
    const WeaponDef *def = SelectedWeapon(i_entity, weapon, &itemId);
    if (!def) { return false; }
    if (weapon->m_reloadLeft > 0.f || weapon->m_cooldown > 0.f) { return false; }
    C_Position *position = entities->GetComponent<C_Position>(i_entity, Component::Position);
    C_Movable *movable = entities->GetComponent<C_Movable>(i_entity, Component::Movable);
    if (!position || !movable) { return false; }

    const int rounds = weapon->GetRounds(itemId, def->m_magazine);
    if (rounds <= 0) {
        if (!StartReload(i_entity)) {
            PlaySound(def->m_dryFireSound, position->GetPosition(), position->getElevation());
            weapon->m_cooldown = 0.25f;
        }
        return true;
    }

    // Aim at the centre of the reticle (S_Renderer keeps it on the mouse).
    const sf::RectangleShape *aim = weapon->GetAim();
    const sf::Vector2f aimPoint = aim->getTransform().transformPoint(aim->getSize() * 0.5f);
    const sf::Vector2f body = position->GetPosition();
    const sf::Vector2f toAim = aimPoint - body;
    if (toAim.x == 0.f && toAim.y == 0.f) { return false; }
    const float aimAngle = std::atan2(toAim.y, toAim.x);
    const sf::Vector2f muzzle = body + weapon->MuzzleOffset(aimAngle);

    // Everything that can stop a shot: solid tiles on any layer, like movement,
    // and closed doors.
    SharedContext *context = m_systemMgr->GetSharedContext();
    Map *map = context && context->m_world ? context->m_world->GetCurrentMap() : nullptr;
    const auto solidTile = [map](int x, int y, sf::FloatRect &o_bounds) {
        if (!map || x < 0 || y < 0) { return false; }
        for (unsigned int layer = 0; layer < Sheet::Num_Layers; ++layer) {
            Tile *tile = map->GetTile(static_cast<unsigned int>(x), static_cast<unsigned int>(y), layer);
            if (!tile || !tile->m_properties || !tile->m_properties->m_solid) { continue; }
            o_bounds = tile->m_properties->GetCollisionBounds();
            return true;
        }
        return false;
    };
    std::vector<sf::FloatRect> doors;
    if (auto *collision = m_systemMgr->GetSystem<S_Collision>(System::Collision)) {
        for (EntityId other: collision->GetEntities()) {
            auto *type = entities->GetComponent<C_Type>(other, Component::Type);
            if (!type || type->GetType() != EntityType::Door) { continue; }
            auto *door = entities->GetComponent<C_Interactable>(other, Component::Interactable);
            if (door && door->GetDoorOpened()) { continue; }
            if (auto *collider = entities->GetComponent<C_Collidable>(other, Component::Collidable)) {
                doors.push_back(collider->GetCollidable());
            }
        }
    }
    auto *npcs = m_systemMgr->GetSystem<S_NPC>(System::NPC);

    const float spread = CurrentSpread(i_entity, *def) * 3.14159265f / 180.f;
    int impactSounds = 0; // a shotgun's pellets share a few impact sounds, not seven
    std::uniform_real_distribution<float> cone(-spread * 0.5f, spread * 0.5f);
    for (int pellet = 0; pellet < def->m_pellets; ++pellet) {
        const float angle = aimAngle + (spread > 0.f ? cone(m_rng) : 0.f);
        const sf::Vector2f direction(std::cos(angle), std::sin(angle));
        // Traced from the body, not the muzzle, so a gun poking through a wall
        // the shooter is pressed against cannot shoot through it.
        const sf::Vector2f end = body + direction * def->m_range;
        Ballistics::Hit stop = Ballistics::TraceTiles(body, end, static_cast<float>(Sheet::Tile_Size), solidTile);
        bool stoppedByDoor = false;
        for (const sf::FloatRect &door: doors) {
            const Ballistics::Hit hit = Ballistics::SegmentVersusRect(body, end, door);
            if (hit.m_hit && (!stop.m_hit || hit.m_fraction < stop.m_fraction)) {
                stop = hit;
                stoppedByDoor = true;
            }
        }
        EntityId victim = InvalidEntityId;
        Ballistics::Hit victimHit;
        if (npcs) {
            for (EntityId candidate: npcs->GetNpcs()) {
                if (candidate == i_entity) { continue; }
                auto *where = entities->GetComponent<C_Position>(candidate, Component::Position);
                auto *state = entities->GetComponent<C_State>(candidate, Component::State);
                auto *collider = entities->GetComponent<C_Collidable>(candidate, Component::Collidable);
                if (!where || !collider) { continue; }
                if (state && state->GetState() == EntityState::Dying) { continue; }
                if (where->getElevation() != position->getElevation()) { continue; }
                const Ballistics::Hit hit = Ballistics::SegmentVersusRect(body, end, collider->GetCollidable());
                if (!hit.m_hit || (stop.m_hit && hit.m_fraction >= stop.m_fraction)) { continue; }
                if (victim == InvalidEntityId || hit.m_fraction < victimHit.m_fraction) {
                    victim = candidate;
                    victimHit = hit;
                }
            }
        }
        sf::Vector2f impact = end;
        if (victim != InvalidEntityId) {
            impact = victimHit.m_point;
            const float distance = def->m_range * victimHit.m_fraction;
            ApplyHit(victim, def->DamageAt(distance), body);
            m_effects.AddImpact(impact, -direction, CombatEffects::Impact::Flesh);
            if (impactSounds++ < 3) { PlaySound("ImpactFlesh", impact, position->getElevation()); }
        } else if (stop.m_hit) {
            impact = stop.m_point;
            m_effects.AddImpact(impact, stop.m_normal, CombatEffects::Impact::Wall);
            if (impactSounds++ < 3) {
                // The surface decides the sound: the tile just behind the hit point.
                std::string sound = stoppedByDoor ? "ImpactMetal" : "ImpactStone";
                if (!stoppedByDoor && map) {
                    const sf::Vector2f inside = impact - stop.m_normal * 0.5f;
                    const int tx = static_cast<int>(std::floor(inside.x / Sheet::Tile_Size));
                    const int ty = static_cast<int>(std::floor(inside.y / Sheet::Tile_Size));
                    for (unsigned int layer = 0; tx >= 0 && ty >= 0 && layer < Sheet::Num_Layers; ++layer) {
                        Tile *tile = map->GetTile(tx, ty, layer);
                        if (!tile || !tile->m_properties || !tile->m_properties->m_solid) { continue; }
                        for (const auto material: tile->m_properties->m_materialTags) {
                            if (material == Materials::MaterialType::Wood) { sound = "ImpactWood"; }
                            else if (material == Materials::MaterialType::Metall) { sound = "ImpactMetal"; }
                        }
                        break;
                    }
                }
                PlaySound(sound, impact, position->getElevation());
            }
        }
        m_effects.AddShot(muzzle, impact, def->m_tracer, pellet == 0 ? def->m_flash : 0.f);
    }

    weapon->SetRounds(itemId, rounds - 1);
    weapon->m_cooldown = def->m_interval;
    PlaySound(def->m_fireSound, muzzle, position->getElevation());
    auto *type = entities->GetComponent<C_Type>(i_entity, Component::Type);
    if (type && type->GetType() == EntityType::Player && context && context->m_wind) {
        context->m_wind->GetFeedback().AddTrauma(def->m_recoil);
    }

    // Face the aim and play the firing animation, hit or miss.
    Message facing((MessageType) EntityMessage::Direction_Changed);
    facing.m_receiver = i_entity;
    facing.m_int = static_cast<int>(weapon->GetAttackDir(body, aimPoint, movable->GetDirection()));
    m_systemMgr->GetMessageHandler()->Dispatch(facing);
    Message fire((MessageType) EntityMessage::Switch_State);
    fire.m_receiver = i_entity;
    fire.m_int = static_cast<int>(EntityState::Attack_Gun);
    fire.m_oldState = -1;
    m_systemMgr->GetMessageHandler()->Dispatch(fire);

    // Modern convenience: an empty magazine reloads on its own when there is ammunition.
    if (rounds - 1 <= 0) { StartReload(i_entity); }
    return true;
}

void S_Weapon::SetTriggerHeld(const EntityId &i_entity, bool i_held) {
    if (auto *weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(i_entity, Component::Weapon)) {
        weapon->m_triggerHeld = i_held;
    }
}

bool S_Weapon::StartReload(const EntityId &i_entity) {
    auto *entities = m_systemMgr->GetEntityManager();
    C_Weapon *weapon = entities->GetComponent<C_Weapon>(i_entity, Component::Weapon);
    Items::ItemId itemId = Items::INVALID_ITEM_ID;
    const WeaponDef *def = SelectedWeapon(i_entity, weapon, &itemId);
    if (!def || weapon->m_reloadLeft > 0.f) { return false; }
    if (weapon->GetRounds(itemId, def->m_magazine) >= def->m_magazine) { return false; }
    if (Reserve(*def) == 0) { return false; }
    weapon->m_reloadLeft = weapon->m_reloadTotal = std::max(0.05f, def->m_reloadTime);
    if (auto *position = entities->GetComponent<C_Position>(i_entity, Component::Position)) {
        PlaySound(def->m_reloadSound, position->GetPosition(), position->getElevation());
    }
    return true;
}

void S_Weapon::FinishReload(const EntityId &i_entity, C_Weapon *i_weapon) {
    Items::ItemId itemId = Items::INVALID_ITEM_ID;
    const WeaponDef *def = SelectedWeapon(i_entity, i_weapon, &itemId);
    if (!def) { return; }
    const int rounds = i_weapon->GetRounds(itemId, def->m_magazine);
    const int needed = def->m_magazine - rounds;
    if (needed <= 0) { return; }
    const int reserve = Reserve(*def);
    const int taken = reserve < 0 ? needed : std::min(needed, reserve);
    if (taken <= 0) { return; }
    if (reserve >= 0) {
        SharedContext *context = m_systemMgr->GetSharedContext();
        const Items::ItemId ammo = context->m_itemManager->GetIdByStringId(def->m_ammo);
        context->m_inventoryManager->RemoveItem(ammo, taken);
    }
    i_weapon->SetRounds(itemId, rounds + taken);
}

std::vector<Items::ItemId> S_Weapon::OwnedWeapons() {
    std::vector<Items::ItemId> owned;
    SharedContext *context = m_systemMgr->GetSharedContext();
    if (!context || !context->m_inventoryManager || !context->m_itemManager) { return owned; }
    InventoryManager *inventory = context->m_inventoryManager;
    for (std::size_t i = 0; i < inventory->GetSlotCount(); ++i) {
        const InventorySlot *slot = inventory->GetSlot(i);
        if (!slot || slot->m_isContinuation || slot->m_itemId == Items::INVALID_ITEM_ID) { continue; }
        const Items::ItemDef *item = context->m_itemManager->GetItemDef(slot->m_itemId);
        if (item && item->m_category == Items::ItemCategory::Weapon &&
            std::find(owned.begin(), owned.end(), slot->m_itemId) == owned.end()) {
            owned.push_back(slot->m_itemId);
        }
    }
    std::sort(owned.begin(), owned.end());
    return owned;
}

bool S_Weapon::CycleWeapon(const EntityId &i_entity, int i_step) {
    auto *weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(i_entity, Component::Weapon);
    if (!weapon) { return false; }
    const std::vector<Items::ItemId> owned = OwnedWeapons();
    if (owned.empty()) { return false; }
    auto current = std::find(owned.begin(), owned.end(), weapon->GetSelectedItem());
    std::size_t index = 0;
    if (current != owned.end()) {
        const std::size_t at = static_cast<std::size_t>(current - owned.begin());
        index = (at + owned.size() + (i_step >= 0 ? 1 : owned.size() - 1)) % owned.size();
    }
    return SelectWeapon(i_entity, owned[index]);
}

bool S_Weapon::SelectWeaponSlot(const EntityId &i_entity, std::size_t i_slot) {
    const std::vector<Items::ItemId> owned = OwnedWeapons();
    return i_slot < owned.size() && SelectWeapon(i_entity, owned[i_slot]);
}

bool S_Weapon::SelectWeapon(const EntityId &i_entity, Items::ItemId i_item) {
    SharedContext *context = m_systemMgr->GetSharedContext();
    auto *weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(i_entity, Component::Weapon);
    if (!weapon || !context || !context->m_itemManager || !context->m_inventoryManager) { return false; }
    const Items::ItemDef *item = context->m_itemManager->GetItemDef(i_item);
    if (!item || item->m_category != Items::ItemCategory::Weapon) { return false; }
    if (!context->m_inventoryManager->HasItem(i_item)) { return false; }
    if (weapon->GetWeaponEquiped() && weapon->GetSelectedItem() == i_item) { return true; }
    weapon->SetWeaponEquiped(true);
    weapon->SetWeaponSelected(i_item);
    weapon->m_reloadLeft = 0.f; // switching cancels a reload
    weapon->m_cooldown = std::max(weapon->m_cooldown, 0.35f); // time to bring it up
    return true;
}

S_Weapon::HudInfo S_Weapon::GetHudInfo(const EntityId &i_entity) {
    HudInfo info;
    auto *weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(i_entity, Component::Weapon);
    Items::ItemId itemId = Items::INVALID_ITEM_ID;
    const WeaponDef *def = SelectedWeapon(i_entity, weapon, &itemId);
    if (!def) { return info; }
    info.m_valid = true;
    info.m_name = def->m_name;
    info.m_magazine = def->m_magazine;
    info.m_rounds = weapon->GetRounds(itemId, def->m_magazine);
    info.m_reserve = Reserve(*def);
    if (weapon->m_reloadLeft > 0.f && weapon->m_reloadTotal > 0.f) {
        info.m_reloadProgress = 1.f - weapon->m_reloadLeft / weapon->m_reloadTotal;
    }
    info.m_spread = CurrentSpread(i_entity, *def);
    return info;
}

void S_Weapon::RenderEffects(Window *i_wind) {
    if (!i_wind) { return; }
    m_effects.Render(*i_wind->GetSceneTexture());
}

void S_Weapon::HandleMeleeAttack(const EntityId &i_sender) {
    auto entityMgr = m_systemMgr->GetEntityManager();
    C_Position *senderPos = entityMgr->GetComponent<C_Position>(i_sender, Component::Position);
    if (!senderPos) { return; }
    C_State *senderState = entityMgr->GetComponent<C_State>(i_sender, Component::State);
    if (!senderState) { return; }
    C_Movable *senderDir = entityMgr->GetComponent<C_Movable>(i_sender, Component::Movable);
    if (!senderDir) { return; }
    C_Weapon *weapon = entityMgr->GetComponent<C_Weapon>(i_sender, Component::Weapon);
    if (!weapon) { return; }
    Items::ItemId weaponSelected = weapon->GetSelectedItem();
    const auto *item = m_systemMgr->GetSharedContext()
            ->m_itemManager->GetItemDef(weaponSelected);

    if (!item) {
        std::cerr << "Melee: invalid weapon ID "
                << weaponSelected << '\n';
        return;
    }

    const int damage = item->m_damage;
    const auto receiver = m_systemMgr->GetSystem<S_NPC>(System::NPC)->
            FindTheClosestNpc(senderPos->GetPosition(), weapon->GetAttackMeleeRange());

    C_Position *receiverPos = entityMgr->GetComponent<C_Position>(receiver, Component::Position);
    C_Movable *receiverDir = entityMgr->GetComponent<C_Movable>(receiver, Component::Movable);
    // Only process hit registration and auto-facing if a valid receiver exists and is in range
    if (receiverDir && receiverPos && weapon->TargetReachable(EntityState::Attack_Melee, senderPos->GetPosition(),
                                                              receiverPos->GetPosition(), senderDir->GetDirection())) {
        Direction attackDir = weapon->GetAttackDir(receiverPos->GetPosition(),
                                                   senderPos->GetPosition(), receiverDir->GetDirection());
        PendingAttack attack;
        attack.target = receiver;
        attack.damage = damage;
        attack.AttackDirection = attackDir;
        weapon->AddPendingAttack(attack);
        int direction = (int) weapon->GetAttackDir(senderPos->GetPosition(),
                                                   receiverPos->GetPosition(), senderDir->GetDirection());

        Message m2((MessageType) EntityMessage::Direction_Changed);
        m2.m_receiver = i_sender;
        m2.m_int = direction;
        m_systemMgr->GetMessageHandler()->Dispatch(m2);
    }
    //always plays the animation
    Message m1((MessageType) EntityMessage::Switch_State);
    m1.m_receiver = i_sender;
    m1.m_int = 3;
    m_systemMgr->GetMessageHandler()->Dispatch(m1);
}

//TO DO WE HAVE TO CHECK FOR THE FUTURE IF SOME TILE ON THE SAME LEVEL ON ELEVATION
//OTHERWISE WE ARE GONNA SHOOT THROUGH WALLS
bool S_Weapon::SegmentIntersectsRect(
    const sf::Vector2f &start,
    const sf::Vector2f &end,
    const sf::FloatRect &rect,
    sf::Vector2f &hitPoint) {
    if (rect.width <= 0.f || rect.height <= 0.f) {
        return false;
    }

    const sf::Vector2f delta = end - start;
    float enter = 0.f;
    float exit = 1.f;

    auto checkAxis = [&](float origin, float movement,
                         float minimum, float maximum) {
        if (movement == 0.f) {
            return origin >= minimum && origin <= maximum;
        }

        float nearT = (minimum - origin) / movement;
        float farT = (maximum - origin) / movement;

        if (nearT > farT) {
            std::swap(nearT, farT);
        }

        enter = std::max(enter, nearT);
        exit = std::min(exit, farT);

        return enter <= exit;
    };

    if (!checkAxis(start.x, delta.x,
                   rect.left, rect.left + rect.width)) {
        return false;
    }

    if (!checkAxis(start.y, delta.y,
                   rect.top, rect.top + rect.height)) {
        return false;
    }

    hitPoint = start + delta * enter;
    return true;
}
