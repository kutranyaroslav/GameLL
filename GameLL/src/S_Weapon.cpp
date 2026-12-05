//
// Created by mariakutran on 29.11.2026.
//

#include "S_Weapon.h"

#include "C_Collidable.h"
#include "C_SpriteSheet.h"
#include "C_Weapon.h"
#include "C_Movable.h"
#include "S_NPC.h"

S_Weapon::S_Weapon(SystemManager *i_systemManager) : S_Base(System::Weapon, i_systemManager) {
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
    if (state->GetState() == EntityState::Attack_Crouch || state->GetState() == EntityState::Attack_Gun
        || state->GetState() == EntityState::Attack_Melee) { return; }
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
    auto entityMgr = m_systemMgr->GetEntityManager();
    C_Weapon *senderWeapon = entityMgr->GetComponent<C_Weapon>(i_sender, Component::Weapon);
    if (!senderWeapon) { return; }
    if (!senderWeapon->GetWeaponEquiped()) { return; }
    Items::ItemId weaponSelected = senderWeapon->GetSelectedItem();
    const auto *item = m_systemMgr->GetSharedContext()
            ->m_itemManager->GetItemDef(weaponSelected);

    if (!item) {
        std::cerr << "Gun: invalid weapon ID "
                << weaponSelected << '\n';
        return;
    }
    C_Position *senderPos = entityMgr->GetComponent<C_Position>(
        i_sender, Component::Position);
    C_Movable *senderDir = entityMgr->GetComponent<C_Movable>(
        i_sender, Component::Movable);

    if (!senderPos || !senderDir) { return; }

    auto *npcSystem = m_systemMgr->GetSystem<S_NPC>(System::NPC);
    if (!npcSystem) { return; }

    // Build the shot from the player toward the center of the aim square.
    const auto *aim = senderWeapon->GetAim();
    const sf::Vector2f aimCenter =
            aim->getTransform().transformPoint(aim->getSize() * 0.5f);

    const sf::Vector2f start = senderPos->GetPosition();
    const sf::Vector2f aimDir = GetAimDirection(start, aimCenter);

    if (aimDir.x == 0.f && aimDir.y == 0.f) { return; }

    const float range =
            static_cast<float>(senderWeapon->GetAttackGunRange());
    if (range <= 0.f) { return; }

    const sf::Vector2f end = start + aimDir * range;

    // Find the nearest NPC hit by this segment.
    EntityId receiver = InvalidEntityId;
    sf::Vector2f nearestHit;
    float nearestDistanceSquared = range * range;

    for (EntityId candidate: npcSystem->GetNpcs()) {
        if (candidate == i_sender) { continue; }

        auto *position = entityMgr->GetComponent<C_Position>(
            candidate, Component::Position);
        auto *state = entityMgr->GetComponent<C_State>(
            candidate, Component::State);
        auto *collider = entityMgr->GetComponent<C_Collidable>(
            candidate, Component::Collidable);

        if (!position || !state || !collider) { continue; }
        if (state->GetState() == EntityState::Dying) { continue; }
        if (position->getElevation() != senderPos->getElevation()) {
            continue;
        }

        sf::Vector2f hitPoint;
        if (!SegmentIntersectsRect(
            start, end, collider->GetCollidable(), hitPoint)) {
            continue;
        }

        const sf::Vector2f offset = hitPoint - start;
        const float distanceSquared =
                offset.x * offset.x + offset.y * offset.y;

        if (distanceSquared <= nearestDistanceSquared) {
            nearestDistanceSquared = distanceSquared;
            nearestHit = hitPoint;
            receiver = candidate;
        }
    }

    // Store one hit for your existing damage-handling code.
    if (receiver != InvalidEntityId) {
        auto *receiverPos = entityMgr->GetComponent<C_Position>(
            receiver, Component::Position);

        PendingAttack attack;
        attack.target = receiver;
        attack.damage = item->m_damage;
        attack.hitPoint = nearestHit;
        attack.AttackDirection = senderWeapon->GetAttackDir(
            receiverPos->GetPosition(), start, senderDir->GetDirection());

        senderWeapon->AddPendingAttack(attack);
    }

    // Face toward the aim point, including when the shot misses.
    Message facing((MessageType) EntityMessage::Direction_Changed);
    facing.m_receiver = i_sender;
    facing.m_int = static_cast<int>(senderWeapon->GetAttackDir(
        start, aimCenter, senderDir->GetDirection()));
    m_systemMgr->GetMessageHandler()->Dispatch(facing);
    Message fire((MessageType) EntityMessage::Switch_State);
    fire.m_receiver = i_sender;
    fire.m_int = static_cast<int>(EntityState::Attack_Gun);
    fire.m_oldState = -1;
    m_systemMgr->GetMessageHandler()->Dispatch(fire);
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
    if (receiverDir && receiverPos && weapon->TargetReachable(EntityState::Attack_Crouch, senderPos->GetPosition(),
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
