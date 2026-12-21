#include "dev/Profiler.h"
#include "S_Interaction.h"
#include "EntityManagerNew.h"
#include "StateManager.h" // for SharedContext (m_world, m_textbox)
#include "World.h"
#include "Textbox.h"
#include <algorithm>
#include <filesystem>

#include "C_Inventory.h"

S_Interaction::S_Interaction(SystemManager *i_systemMgr) : S_Base(System::Interaction, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Position);
    req.turnOnBit((unsigned int) Component::State);
    req.turnOnBit((unsigned int) Component::Interactable);
    m_requiredComponents.push_back(req);
    req.Clear();

    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Interaction_Action, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Interaction_Completed, this);
    // here we to register handle for each type of interaction, so that Notify can call the right one
    m_handlers[InteractionType::Door] = [this](EntityId t, EntityId a, C_Interactable *d) { HandleOpenDoor(t, a, d); };
    m_handlers[InteractionType::AidKit] = [this](EntityId t, EntityId a, C_Interactable *d) { HandleHeal(t, a, d); };
    m_handlers[InteractionType::PickupItem] = [this](EntityId t, EntityId a, C_Interactable *d) {
        HandlePickupItem(t, a, d);
    };
    m_handlers[InteractionType::ReadNote] = [this](EntityId t, EntityId a, C_Interactable *d) {
        HandleReadNote(t, a, d);
    };
    m_handlers[InteractionType::ToggleLever] = [this](EntityId t, EntityId a, C_Interactable *d) {
        HandleToggleLever(t, a, d);
    };
    m_handlers[InteractionType::Examine] = [this](EntityId t, EntityId a, C_Interactable *d) {
        HandleExamine(t, a, d);
    };
    m_handlers[InteractionType::SavePoint] = [this](EntityId t, EntityId a, C_Interactable *d) {
        HandleSavePoint(t, a, d);
    };
    m_handlers[InteractionType::Terminal] = [this](EntityId t, EntityId a, C_Interactable *d) {
        HandleTerminal(t, a, d);
    };
    m_handlers[InteractionType::Elevator] = [this](EntityId t, EntityId a, C_Interactable *d) {
        HandleElevator(t, a, d);
    };
    // новый тип интеракции = новая строчка тут + один маленький Handle*, без нового класс
}

S_Interaction::~S_Interaction() {
    if (!m_systemMgr) { return; }
    SharedContext *context = m_systemMgr->GetSharedContext();
    if (context && context->m_eventManager) {
        context->m_eventManager->RemoveCallback(StateType(0), "Key_E");
        context->m_eventManager->RemoveCallback(StateType(0), "Pad_Interact");
    }
}

void S_Interaction::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
}

void S_Interaction::Notify(const Message &i_message) {
    GAMELL_PROFILE_SCOPE("S_Interaction::Notify");
    if ((EntityMessage) i_message.m_type != EntityMessage::Interaction_Completed) { return; }
    SharedContext *context = m_systemMgr->GetSharedContext();
    if (!context || !context->m_entityManager) { return; }

    C_Interactable *actor = context->m_entityManager->GetComponent<C_Interactable>(
        i_message.m_receiver, Component::Interactable);
    if (!actor) { return; }
    if (actor->GetType() == InteractionType::Door) {
        GAMELL_PROFILE_SCOPE("Interaction / Door state");
        const bool opened = (i_message.m_int != 0);
        actor->SetDoorOpened(opened);

        Map *map = context->m_world ? context->m_world->GetCurrentMap() : nullptr;
        TileMap *tiles = map ? map->GetTileMap() : nullptr;
        if (!map || !tiles) { return; }

        const sf::Vector2u mapSize = map->GetMapSize();
        if (mapSize.x == 0 || mapSize.y == 0) { return; }

        for (const auto &[key, tile]: *tiles) {
            if (!tile || tile->m_linkedEntity != i_message.m_receiver) { continue; }

            const unsigned int x = key % mapSize.x;
            const unsigned int temp = key / mapSize.x;
            const unsigned int y = temp % mapSize.y;
            const unsigned int layer = temp / mapSize.y;
            Tile *linkedTile = map->GetTile(x, y, layer);
            if (linkedTile && linkedTile->m_properties) {
                // Closed doors block movement; open doors do not.
                linkedTile->m_properties->m_solid = !opened;
                // Runtime door state comes from the entity. SaveTiles serializes
                // the entire map, but LoadMap does not restore this flag from TILE.
                // Keep disk writes on the existing editor/save paths.
            }
            break;
        }
    }
}

void S_Interaction::HandleOpenDoor(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    if (!i_data) { return; }
    const EntityEvent event = i_data->GetDoorOpened()
                                  ? EntityEvent::Door_Close
                                  : EntityEvent::Door_Open;
    if (event == EntityEvent::Door_Open) {
        i_data->SetDoorOpenedWithKey(true);
    }
    m_systemMgr->AddEvent(i_actor, static_cast<EventId>(event));
}

void S_Interaction::HandleHeal(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    // у тебя пока нет C_Health в ECS_Types — как появится, тут будет:
    // entities->GetComponent<C_Health>(i_actor, Component::Health)->Add(i_data->GetAmount());
    m_systemMgr->AddEvent(i_actor, (EventId) EntityEvent::Healed);
}

void S_Interaction::HandlePickupItem(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    m_systemMgr->AddEvent(i_actor, (EventId) EntityEvent::Item_Picked);
    EntityManagerNew *entities = m_systemMgr->GetSharedContext()->m_entityManager;
    C_Inventory *inventory = entities->GetComponent<C_Inventory>(i_target, Component::Inventory);
    C_Position *actorpos = entities->GetComponent<C_Position>(i_actor, Component::Position);
    C_Interactable *interactable = entities->GetComponent<C_Interactable>(i_actor, Component::Interactable);

    const sf::Vector2f actorPosition = actorpos->GetPosition();
    const unsigned int elevation = actorpos->getElevation();;
    const unsigned int tileX = static_cast<unsigned int>(actorPosition.x / Sheet::Tile_Size);
    const unsigned int tileY = static_cast<unsigned int>(actorPosition.y / Sheet::Tile_Size);
    Items::ItemId item = inventory->GetIdByStringId(entities->GetEntityName(i_actor));
    if (inventory->AddItem(item, interactable->GetQuantity())) {
        if (i_data->GetType() == InteractionType::PickupItem || i_data->GetType() ==
            InteractionType::AidKit) {
            RemoveTileAfterPickUp(i_actor);
        }
    }
}

void S_Interaction::HandleReadNote(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    if (!i_data) { return; }
    SharedContext *context = m_systemMgr->GetSharedContext();
    EntityManagerNew *entities = context->m_entityManager;
    const std::string &entityName = entities->GetEntityName(i_actor);
    const Items::ItemDef *item =
            context->m_itemManager->GetItemDef(entityName);

    if (!item || item->m_textId.empty()) {
        return;
    }

    context->m_stateManager->ReadNote(item->m_textId);
}

void S_Interaction::HandleToggleLever(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    // i_target - сам рычаг, GetTargetId() - id сущности которую он контролирует (дверь, ворота и т.п.)
    int controlled = i_data->GetTargetId();
    if (controlled >= 0) {
        m_systemMgr->AddEvent((EntityId) controlled, (EventId) EntityEvent::Lever_Toggled);
    }
    m_systemMgr->AddEvent(i_target, (EventId) EntityEvent::Lever_Toggled);
}

void S_Interaction::HandleExamine(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    if (!i_data) { return; }
    SharedContext *context = m_systemMgr->GetSharedContext();
    EntityManagerNew *entities = context->m_entityManager;
    const std::string &entityName = entities->GetEntityName(i_actor);

    // Examine can point at an item definition, or at a text document.
    const auto *item = context->m_itemManager
                           ? context->m_itemManager->GetItemDef(entityName)
                           : nullptr;
    if (item) { context->m_stateManager->ExamineItem(item->m_id); } else {
        context->m_stateManager->ReadNote(item->m_textId);
    }
    m_systemMgr->AddEvent(i_actor, (EventId) EntityEvent::Examined);
}

void S_Interaction::HandleSavePoint(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    m_systemMgr->AddEvent(i_target, (EventId) EntityEvent::Game_Saved);
}

void S_Interaction::HandleTerminal(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    m_systemMgr->AddEvent(i_target, (EventId) EntityEvent::Terminal_Used);
}

void S_Interaction::HandleElevator(EntityId i_target, EntityId i_actor, C_Interactable *i_data) {
    SharedContext *context = m_systemMgr->GetSharedContext();
    i_data->GetItemId();
    if (context && context->m_world && !i_data->GetTargetMap().empty()) {
        context->m_world->SwitchTo(i_data->GetTargetMap());
    }
    m_systemMgr->AddEvent(i_actor, (EventId) EntityEvent::Map_Changed);
}

void S_Interaction::RemoveTileAfterPickUp(const EntityId &i_actor) {
    EntityManagerNew *entities = m_systemMgr->GetSharedContext()->m_entityManager;;
    Map *map = m_systemMgr->GetSharedContext()->m_world->GetCurrentMap();
    TileMap *tiles = map ? map->GetTileMap() : nullptr;

    bool removedLinkedTile = false;

    if (tiles) {
        const sf::Vector2u mapSize = map->GetMapSize();

        if (mapSize.x > 0 && mapSize.y > 0) {
            for (const auto &[key, tile]: *tiles) {
                if (!tile || tile->m_linkedEntity != static_cast<int>(i_actor)) {
                    continue;
                }

                // Decode the tile-map key; this matches Map::SaveTiles().
                const unsigned int x = key % mapSize.x;
                const unsigned int temp = key / mapSize.x;
                const unsigned int y = temp % mapSize.y;
                const unsigned int layer = temp / mapSize.y;

                removedLinkedTile = map->RemoveTile(x, y, layer);
                if (!map->SaveTiles()) {
                    printf("tiles are not saved");
                }
                break; // RemoveTile erases this entry from the map.
            }
        }
    }

    // The actor may not be linked to a map tile.
    if (!removedLinkedTile) {
        entities->RemoveEntity(i_actor);
    }
}

void S_Interaction::Interact(EventDetails *i_details) {
    GAMELL_PROFILE_SCOPE("S_Interaction::Interact");
    if (!m_systemMgr) { return; }
    if (!m_systemMgr->GetSharedContext()->m_stateManager) { return; }
    EntityManagerNew *entities = m_systemMgr->GetSharedContext()->m_entityManager;
    StateType currentState = m_systemMgr->GetSharedContext()->m_stateManager->GetCurrentState()->GetState();
    if (currentState == StateType::Game) {
        EntityId actor = FindTheClosestActor();
        if (actor == InvalidEntityId) { return; }
        if (!entities) { return; }
        int player = m_systemMgr->GetSharedContext()->m_world->GetCurrentMap()->GetPlayerId();
        C_Inventory *inventory = entities->GetComponent<C_Inventory>(player, Component::Inventory);
        C_Position *actorpos = entities->GetComponent<C_Position>(actor, Component::Position);
        C_Interactable *interactable = entities->GetComponent<C_Interactable>(actor, Component::Interactable);
        if (!interactable) { return; }
        InteractionType interaction = interactable->GetType();
        if (interaction == InteractionType::None) { return; }
        if (!actorpos) { return; }
        if (interaction == InteractionType::AidKit || interaction == InteractionType::PickupItem) {
            if (!inventory) { return; }
            HandlePickupItem(player, actor, interactable);
        } else if (interaction == InteractionType::Door) {
            // Only check and consume the key before the first unlock.
            if (interactable->RequiresKey() &&
                !interactable->DoorOpenedWithKey()) {
                if (!inventory) {
                    return;
                }
                const int configuredKey = interactable->GetKeyId();
                if (!inventory->HasItem(configuredKey)) { return; }
                if (configuredKey <= 0) {
                    return;
                }

                const Items::ItemId key =
                        static_cast<Items::ItemId>(configuredKey);
                std::size_t slot = inventory->GetItemsSlot(key);
                inventory->setQuestItemWasUsed(slot, true);
                if (!inventory->Use(key)) {
                    return; // No key consumed: door stays locked.
                }

                interactable->SetDoorOpenedWithKey(true);
            }

            // Reached for a newly unlocked door, an already unlocked door,
            // or a door that never required a key.
            HandleOpenDoor(player, actor, interactable);
            return;
        } else if (interaction == InteractionType::ReadNote) {
            HandleReadNote(player, actor, interactable);
        } else if (interaction == InteractionType::Examine) {
            HandlePickupItem(player, actor, interactable);
            HandleExamine(player, actor, interactable);
            RemoveTileAfterPickUp(actor);
        }
    } else if (currentState == StateType::FieldTerminal) {
    }
}

EntityId S_Interaction::FindTheClosestActor() {
    GAMELL_PROFILE_SCOPE("S_Interaction::FindTheClosestActor");
    auto *context = m_systemMgr ? m_systemMgr->GetSharedContext() : nullptr;
    if (!context || !context->m_entityManager || !context->m_world || !context->m_world->GetCurrentMap()) {
        return InvalidEntityId;
    }
    auto *entities = context->m_entityManager;
    const EntityId player = context->m_world->GetCurrentMap()->GetPlayerId();
    auto *playerPos = entities->GetComponent<C_Position>(player, Component::Position);
    if (!playerPos) { return InvalidEntityId; }
    EntityId closest = InvalidEntityId;
    float distance = INTERACTION_RADIUS * INTERACTION_RADIUS;
    for (EntityId entity: m_entities) {
        if (entity == player) { continue; }
        auto *pos = entities->GetComponent<C_Position>(entity, Component::Position);
        auto *interactable = entities->GetComponent<C_Interactable>(entity, Component::Interactable);
        if (!pos || !interactable || interactable->GetType() == InteractionType::None) { continue; }
        const auto difference = pos->GetPosition() - playerPos->GetPosition();
        const float squared = difference.x * difference.x + difference.y * difference.y;
        if (squared <= distance) {
            distance = squared;
            closest = entity;
        }
    }
    return closest;
}

ItemManager *S_Interaction::GetItemManager() const {
    SharedContext *ctx = m_systemMgr->GetSharedContext();
    return ctx ? ctx->m_itemManager : nullptr;
}

void S_Interaction::LoadMaterials() {
    GAMELL_PROFILE_SCOPE("S_Interaction::LoadMaterials");
    std::string path = Utils::GetWorkingDirectory() + "src/Materials/";
    std::error_code listError;
    for (const auto &entry: std::filesystem::directory_iterator(path, listError)) {
        if (entry.path().extension() == ".material") {
            LoadMaterial(entry.path().stem().string());
        }
    }
}

int S_Interaction::SpawnForTile(Materials::MaterialType i_material, const sf::Vector2f &i_worldPos,
                                unsigned int i_elevation) {
    auto itr = m_materialToTemplate.find(Materials::MaterialToString(i_material));
    if (itr == m_materialToTemplate.end()) { return -1; }
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    int id = entities->AddEntity(itr->second); // спавнит по .entity шаблону (например "AidKit")
    if (id == -1) { return -1; }
    // позиция из самого .entity файла (его собственный Component 0 ...) тут неважна —
    // перезаписываем её реальными координатами конкретного тайла
    C_Position *pos = entities->GetComponent<C_Position>(id, Component::Position);
    if (pos) {
        pos->SetPosition(i_worldPos);
        pos->SetElevation(i_elevation);
    }
    return id;
}

void S_Interaction::InjectCallback() {
    m_systemMgr->GetSharedContext()->m_eventManager->AddCallback(StateType(0), "Key_E",
                                                                 &S_Interaction::Interact, this);
    m_systemMgr->GetSharedContext()->m_eventManager->AddCallback(StateType(0), "Pad_Interact",
                                                                 &S_Interaction::Interact, this);
}


void S_Interaction::LoadMaterial(const std::string &i_materialName) {
    std::string path = Utils::GetWorkingDirectory() + "src/Materials/" + i_materialName + ".material";
    std::ifstream file(path);
    if (!file.is_open()) { return; }
    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string key, entityTemplate;
        ss >> key;
        if (key == "Entity") {
            ss >> entityTemplate;
            m_materialToTemplate[i_materialName] = entityTemplate;
            // ничего не спауним здесь — просто запоминаем связку материал -> шаблон
        }
    }
}
