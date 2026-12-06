//
// Created by mariakutran on 29.11.2026.
//

#ifndef GAMELL_S_WEAPON_H
#define GAMELL_S_WEAPON_H
#include "S_Base.h"
#include <algorithm>

class S_Weapon : public S_Base {
public:
    S_Weapon(SystemManager *i_systemManager);

    void Update(float i_dT) override;

    void Notify(const Message &i_message) override;

    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) override;

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

    //From here we get normalized vector of direction
    static sf::Vector2f GetAimDirection(const sf::Vector2f &i_entityPos,
                                        const sf::Vector2f &i_aimPos);

    static bool SegmentIntersectsRect(
        const sf::Vector2f &start,
        const sf::Vector2f &end,
        const sf::FloatRect &rect,
        sf::Vector2f &hitPoint);

private:
    void HandleMeleeAttack(const EntityId &i_sender);

    void HandleGunAttack(const EntityId &i_sender);

    void HandleCrouchAttack(const EntityId &i_sender);
};

#endif //GAMELL_S_WEAPON_H
