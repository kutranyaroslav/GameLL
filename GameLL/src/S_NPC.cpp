//
// Created by mariakutran on 01.12.2026.
//

#include "S_NPC.h"
#include "StateManager.h"
#include "World.h"
#include "EntityManagerNew.h"
S_NPC::S_NPC(SystemManager* i_systemMgr):S_Base(System::NPC, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int)Component::NPC);
    req.turnOnBit((unsigned int)Component::HP);
    m_requiredComponents.push_back(req);
    req.Clear();
}

void S_NPC::Update(float i_dT) {}
void S_NPC::HandleEvent(const EntityId& i_entity, const EntityEvent& i_event){}
void S_NPC::Notify(const Message& i_message) {}
void S_NPC::LoadMaterial(const std::string& i_materialName) {}
void S_NPC:: LoadMaterials() {}

EntityId S_NPC::FindTheClosestNpc(const int& maxDist) {
    auto* context = m_systemMgr ? m_systemMgr->GetSharedContext() : nullptr;
    if (!context || !context->m_entityManager || !context->m_world || !context->m_world->GetCurrentMap()) {
        return InvalidEntityId;
    }
    auto* entities = context->m_entityManager;
    const EntityId player = context->m_world->GetCurrentMap()->GetPlayerId();
    auto* playerPos = entities->GetComponent<C_Position>(player, Component::Position);
    if (!playerPos) { return InvalidEntityId; }
    EntityId closest = InvalidEntityId;
    float distance = 0.f;
    if (maxDist > 0) { distance = maxDist*maxDist;}else{distance = 0.f;}
    for (EntityId entity : m_entities) {
        C_State* state = m_systemMgr->GetEntityManager()->GetComponent<C_State>(entity, Component::State);
        if (!state){continue;}
        if (state->GetState() == EntityState::Dying){continue;}
        if (entity == player) { continue; }
        auto* pos = entities->GetComponent<C_Position>(entity, Component::Position);
        if (!pos) { continue; }
        const auto difference = pos->GetPosition() - playerPos->GetPosition();
        const float squared = difference.x * difference.x + difference.y * difference.y;
        if (squared <= distance) { distance = squared; closest = entity; }
    }
    return closest;
}