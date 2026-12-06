//
// Created by mariakutran on 28.11.2026.
//

#include "C_Weapon.h"
#include <algorithm>
#include <cmath>

void C_Weapon::ReadIn(std::stringstream &i_stream) {
    float forward, side, height;
    if (i_stream >> forward >> side >> height) {
        m_muzzleForward = forward;
        m_muzzleSide = side;
        m_muzzleHeight = height;
    }
    /* std::string s;
     int weapon;
     i_stream >> weapon;
     m_weaponSelected = (Items::ItemId)weapon;
     m_weaponEquiped = true;
     i_stream >> s;

     const size_t equals = s.find('=');
     if (equals != std::string::npos) {
         const std::string attackType = s.substr(0, equals);
         std::string fileName = s.substr(equals + 1);
         if (attackType == "Attack_Gun") {
             m_attacks[EntityState::Attack_Gun].push_back(fileName);
         }else if (attackType == "Attack_Melee") {
             m_attacks[EntityState::Attack_Melee].push_back(fileName);
         }else if (attackType == "Attack_Crouch") {
             m_attacks[EntityState::Attack_Crouch].push_back(fileName);
         }else {
             return ;
         }
     }
     */
}


int C_Weapon::GetRounds(Items::ItemId i_item, int i_full) const {
    const auto found = m_rounds.find(i_item);
    return found == m_rounds.end() ? i_full : found->second;
}

void C_Weapon::SetRounds(Items::ItemId i_item, int i_rounds) {
    m_rounds[i_item] = std::max(0, i_rounds);
}

sf::Vector2f C_Weapon::MuzzleOffset(float i_aimAngle) const {
    const sf::Vector2f forward(std::cos(i_aimAngle), std::sin(i_aimAngle));
    const sf::Vector2f side(-forward.y, forward.x);
    return forward * m_muzzleForward + side * m_muzzleSide + sf::Vector2f(0.f, -m_muzzleHeight);
}

void C_Weapon::SetWeaponEquiped(const bool &i_equiped) {
    m_weaponEquiped = i_equiped;
}

bool C_Weapon::GetWeaponEquiped() {
    return m_weaponEquiped;
}

bool C_Weapon::SetWeaponSelected(const Items::ItemId &i_item) {
    if (i_item == Items::INVALID_ITEM_ID) { return false; }
    m_weaponSelected = i_item;
    return true;
}

std::vector<std::string> *C_Weapon::GetStateAnimations(const EntityState &i_entityState) {
    auto itr = m_attacks.find(i_entityState);
    if (itr != m_attacks.end()) { return &itr->second; }
    return nullptr;
}

Items::ItemId &C_Weapon::GetSelectedItem() {
    return m_weaponSelected;
}

Direction C_Weapon::GetAttackDir(const sf::Vector2f &i_attackerPos, const sf::Vector2f &i_receiverPos,
                                 const Direction &i_playerDir) {
    const float dx = i_receiverPos.x - i_attackerPos.x;
    const float dy = i_receiverPos.y - i_attackerPos.y;
    int temp = 0;
    Direction attackRow = i_playerDir; // Current facing, using the same row order.
    if (dx != 0.f || dy != 0.f) {
        constexpr float pi = 3.14159265f;
        const float angle = std::atan2(dy, dx);
        const int sector = static_cast<int>(std::round(angle / (pi / 4.f)));
        temp = (sector + 8) % 8;
    }
    attackRow = (Direction) temp;
    return attackRow;
}

bool C_Weapon::TargetReachable(const EntityState &i_state, const sf::Vector2f &i_senderPos,
                               const sf::Vector2f &i_targetPos, const Direction &i_playerDir) {
    int attackRange = 0;
    switch (i_state) {
        case EntityState::Attack_Crouch: {
            attackRange = ATTACK_CROUCH_RANGE;
            break;
        }
        case EntityState::Attack_Gun: {
            attackRange = ATTACK_GUN_RANGE;
            break;
        }
        case EntityState::Attack_Melee: {
            attackRange = ATTACK_MELEE_RANGE;
        }
        default:
            break;
    }
    float dx = i_targetPos.x - i_senderPos.x;
    float dy = i_targetPos.y - i_senderPos.y;
    float distancSqr = (dx * dx) + (dy * dy);
    if (distancSqr < (attackRange * attackRange)) { return true; }
    return false;
}


void C_Weapon::AddPendingAttack(const PendingAttack &i_pendingAttack) {
    m_pendingAttack.emplace(i_pendingAttack);
}


std::optional<PendingAttack> C_Weapon::TakePendingAttack() {
    auto hit = m_pendingAttack;
    m_pendingAttack.reset();
    return hit;
}

sf::RectangleShape *C_Weapon::GetAim() {
    return &m_Aim;
}

void C_Weapon::SetAim(const int &i_size) {
    AIM = i_size;
}

void C_Weapon::SetAttackMeleeRange(const int &i_range) {
    ATTACK_MELEE_RANGE = i_range;
}

void C_Weapon::SetAttackGunRange(const int &i_range) {
    ATTACK_GUN_RANGE = i_range;
}

void C_Weapon::SetAttackCrouchRange(const int &i_range) {
    ATTACK_CROUCH_RANGE = i_range;
}

int &C_Weapon::GetAimSize() {
    return AIM;
}

int &C_Weapon::GetAttackMeleeRange() {
    return ATTACK_MELEE_RANGE;
}

int &C_Weapon::GetAttackGunRange() {
    return ATTACK_GUN_RANGE;
}

int &C_Weapon::GetAttackCrouchRange() {
    return ATTACK_CROUCH_RANGE;
}

const int &C_Weapon::GetInitialAttackMeleeRange() const {
    return initial_ATTACK_MELEE_RANGE;
}

const int &C_Weapon::GetInitialAttackGunRange() const {
    return initial_ATTACK_GUN_RANGE;
}

const int &C_Weapon::GetInitialAimSize() const {
    return initial_AIM;
}

const int &C_Weapon::GetInitialAttackCrouchRange() const {
    return initial_ATTACK_CROUCH_RANGE;
}
