#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
#endif
#include "dev/Profiler.h"
#include "EntityManagerNew.h"
#include "SystemManager.h"
#include "C_SpriteSheet.h"
#include "C_Position.h"
#include "C_State.h"
#include "C_Controller.h"
#include "C_Movable.h"
#include "C_Collidable.h"
#include "C_SoundEmitter.h"
#include "C_SoundListener.h"
#include "C_LightSource.h"
#include "C_Particles.h"
#include  "C_Interactable.h"
#include "C_Inventory.h"
#include "C_Type.h"
#include "C_HP.h"
#include "C_Weapon.h"
#include "C_Skeleton.h"
#include "C_NPC.h"

EntityManagerNew::EntityManagerNew(SystemManager *i_systemMgr, TextureManager *i_textureMgr
                                   , InventoryManager *i_inventoryMgr) : m_systems(i_systemMgr),
                                                                         m_textureManager(i_textureMgr),
                                                                         m_inventoryManager(i_inventoryMgr),
                                                                         m_idCounter(0) {
#ifdef GAMELL_ENABLE_3D
    AddComponentType<C_Model3D>(Component::Model3D);
#endif
    AddComponentType<C_Position>(Component::Position);
    AddComponentType<C_SpriteSheet>(Component::SpriteSheet);
    AddComponentType<C_State>(Component::State);
    AddComponentType<C_Movable>(Component::Movable);
    AddComponentType<C_Controller>(Component::Controller);
    AddComponentType<C_Collidable>(Component::Collidable);
    AddComponentType<C_SoundEmitter>(Component::SoundEmitter);
    AddComponentType<C_SoundListener>(Component::SoundListener);
    AddComponentType<C_LightSource>(Component::LightSource);
    AddComponentType<C_Particles>(Component::Particles);
    AddComponentType<C_Interactable>(Component::Interactable);
    AddComponentType<C_Inventory>(Component::Inventory);
    AddComponentType<C_Type>(Component::Type);
    AddComponentType<C_HP>(Component::HP);
    AddComponentType<C_Weapon>(Component::Weapon);
    AddComponentType<C_NPC>(Component::NPC);
    AddComponentType<C_Skeleton>(Component::Skeleton);
}

EntityManagerNew::~EntityManagerNew() {
    Purge();
}

//this functions adds components to the entity based on the bitmask provided in .entity file
int EntityManagerNew::AddEntity(const Bitmask &i_mask) {
    GAMELL_PROFILE_SCOPE("ECS / create entity");
    unsigned int entity = m_idCounter;
    if (!m_entities.emplace(entity, EntityData(0, ComponentContainer())).second) { return -1; }
    ++m_idCounter;
    GAMELL_PROFILE_PLOT("ECS / live entities", m_entities.size());
    for (unsigned int i = 0; i < N_COMPONENT_TYPES; ++i) {
        if (i_mask.getBit(i)) { AddComponent(entity, (Component) i); }
    }
    m_systems->EntityModified(entity, m_entities.at(entity).first);
    m_systems->AddEvent(entity, (EventId) EntityEvent::Spawned);
    return entity;
}

int EntityManagerNew::AddEntity(const std::string &i_file) {
    GAMELL_PROFILE_SCOPE_TEXT("ECS / load entity file", i_file);
    int entityId = -1;
    std::ifstream file;
    file.open(Utils::GetWorkingDirectory() + "Assets/Entities/" + i_file + ".entity");
    if (!file.is_open()) {
        return -1;
    }
    std::string line;
    std::string name;
    while (std::getline(file, line)) {
        if (line.empty()) { continue; }
        std::stringstream keystream(line);
        std::string type;
        keystream >> type;
        if (type == "Name") {
            keystream >> name;
        } else if (type == "Attributes") {
            if (entityId != -1) { continue; }
            Bitset set = 0;
            Bitmask mask;
            keystream >> set;
            mask.setMask(set);
            entityId = AddEntity(mask);
            if (entityId == -1) { return -1; }
            m_entitiesIdsNames.emplace((EntityId) entityId, name);
        } else if (type == "Component") {
            if (entityId == -1) { continue; }
            unsigned int c_id = 0;
            if (!(keystream >> c_id) || c_id >= N_COMPONENT_TYPES) continue;
            C_Base *component = GetComponent<C_Base>(entityId, (Component) c_id);
            if (!component) { continue; }
            keystream >> *component;
#ifdef GAMELL_ENABLE_3D
            if (auto *model = dynamic_cast<C_Model3D *>(component)) {
                auto *system = m_systems->GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
                model->open(system->models, model->file);
            }
#endif

            if (component->getComponentType() == Component::SpriteSheet) {
                C_SpriteSheet *sheet = (C_SpriteSheet *) component;
                sheet->Create(m_textureManager);
            } else if (component->getComponentType() == Component::Inventory) {
                C_Inventory *inventory = (C_Inventory *) component;
                if (m_inventoryManager) {
                    inventory->SetInventoryManager(m_inventoryManager);
                }

            }else if (component->getComponentType() == Component::Skeleton) {
                auto* skeleton = (C_Skeleton*) component;
                auto* context  = m_systems->GetSharedContext();
                if (context && context->m_skeletonManager) {
                    GAMELL_PROFILE_SCOPE("OpenBone / Create skeleton");
                    skeleton->Create(context->m_skeletonManager);
                }

            }
        }
    }
    file.close();
    return entityId;
}

bool EntityManagerNew::RemoveEntity(const EntityId &i_id) {
    GAMELL_PROFILE_FUNCTION();
    auto itr = m_entities.find(i_id);
    if (itr == m_entities.end()) { return false; }
    while (itr->second.second.begin() != itr->second.second.end()) {
        GAMELL_PROFILE_FREE(itr->second.second.back());
        delete itr->second.second.back();
        itr->second.second.pop_back();
    }
    m_entitiesIdsNames.erase(itr->first);
    m_entities.erase(itr);
    GAMELL_PROFILE_PLOT("ECS / live entities", m_entities.size());
    m_systems->RemoveEntity(i_id);
    return true;
}

bool EntityManagerNew::AddComponent(const EntityId &i_id, const Component &i_component) {
    GAMELL_PROFILE_FUNCTION();
    auto itr = m_entities.find(i_id);
    if (itr == m_entities.end()) { return false; }
    if (itr->second.first.getBit((unsigned int) i_component)) {
        return false;
    }
    auto itr2 = m_cFactory.find(i_component);
    if (itr2 == m_cFactory.end()) { return false; }
    C_Base *component = itr2->second();
    itr->second.second.emplace_back(component);
    itr->second.first.turnOnBit((unsigned int) i_component);
    m_systems->EntityModified(i_id, itr->second.first);
    return true;
}

bool EntityManagerNew::RemoveComponent(const EntityId &i_id, const Component &i_component) {
    GAMELL_PROFILE_FUNCTION();
    auto itr = m_entities.find(i_id);
    if (itr == m_entities.end()) { return false; }
    if (!itr->second.first.getBit((unsigned int) i_component)) {
        return false;
    }
    auto &container = itr->second.second;
    auto component = std::find_if(container.begin(), container.end(), [&i_component](C_Base *c) {
        return c->getComponentType() == i_component;
    });
    if (component == container.end()) { return false; }
    GAMELL_PROFILE_FREE(*component);
    delete (*component);
    container.erase(component);
    itr->second.first.clearBit((unsigned int) i_component);
    m_systems->EntityModified(i_id, itr->second.first);
    return true;
}

bool EntityManagerNew::HasComponent(const EntityId &i_id, const Component &i_component) {
    auto itr = m_entities.find(i_id);
    if (itr == m_entities.end()) { return false; }
    return itr->second.first.getBit((unsigned int) i_component);
}

std::string &EntityManagerNew::GetEntityName(const EntityId &i_id) {
    auto itr = m_entitiesIdsNames.find(i_id);
    if (itr == m_entitiesIdsNames.end()) {
        throw std::out_of_range("Unknown entity ID");
    }
    return itr->second;
}

void EntityManagerNew::Purge() {
    GAMELL_PROFILE_FUNCTION();
    m_systems->PurgeEntities();
    for (auto &entity: m_entities) {
        for (auto &component: entity.second.second) {
            GAMELL_PROFILE_FREE(component);
            delete component;
        }
        entity.second.second.clear();
        entity.second.first.Clear();
    }
    m_entities.clear();
    GAMELL_PROFILE_PLOT("ECS / live entities", 0);
    m_entitiesIdsNames.clear();
    m_idCounter = 0;
}
