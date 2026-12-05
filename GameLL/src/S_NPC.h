//
// Created by mariakutran on 01.12.2026.
//

#ifndef GAMELL_S_NPC_H
#define GAMELL_S_NPC_H
#include "S_Base.h"

class S_NPC : public S_Base {
public:
    S_NPC(SystemManager *i_systemMgr);

    void Update(float i_dT) override;

    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event);

    void Notify(const Message &i_message) override;

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

    EntityId FindTheClosestNpc(const sf::Vector2f &i_pos, const int &maxDist = 0);

    const EntityList &GetNpcs() const {
        return m_entities;
    }

private:
};


#endif //GAMELL_S_NPC_H
