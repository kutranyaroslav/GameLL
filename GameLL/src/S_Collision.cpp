#include "dev/Profiler.h"
#include "S_Collision.h"
#include "C_Interactable.h"
#include "C_Type.h"
#include "C_SpriteSheet.h"

S_Collision::S_Collision(SystemManager *i_systemMgr) : S_Base(System::Collision, i_systemMgr), m_world(nullptr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Collidable);
    req.turnOnBit((unsigned int) Component::Position);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_gameMap = nullptr;
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Interaction_Completed, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Dead, this);
}

void S_Collision::SetWorld(World *i_world) {
    m_world = i_world;
}

Map *S_Collision::GetMap() { return m_gameMap; }
void S_Collision::SetMap(Map *i_map) { m_gameMap = i_map; }

void S_Collision::Update(float i_dT) {
    if (!m_gameMap) { return; }
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    for (auto &entity: m_entities) {
        C_Position *pos = entities->GetComponent<C_Position>(entity, Component::Position);
        C_Collidable *collidable = entities->GetComponent<C_Collidable>(entity, Component::Collidable);
        auto *state = entities->GetComponent<C_State>(entity, Component::State);
        SpriteSheet *crouchSheet = nullptr;

        if (state && state->GetState() == EntityState::Idle_Crouch) {
            auto *component = entities->GetComponent<C_SpriteSheet>(
                entity, Component::SpriteSheet);
            if (component) {
                crouchSheet = component->GetSpriteSheet();
            }
        }

        if (crouchSheet) {
            const auto dir = crouchSheet->GetSpriteDir();
            collidable->SetCrouchPose(crouchSheet->GetSprite(), dir,
                                      &crouchSheet->CrouchBounds().at(static_cast<size_t>(dir)));
        } else {
            collidable->SetCrouchPose(nullptr, Direction::Right);
        }
        collidable->SetPosition(pos->GetPosition());
        collidable->ResetCollisionFlags();
        CheckOutOfBounds(pos, collidable);
        MapCollisions(entity, pos, collidable);
    }
    EntityCollisions();
}

void S_Collision::CheckOutOfBounds(C_Position *i_pos, C_Collidable *i_collidable) {
    const auto box = i_collidable->GetCollidable();
    if (box.width <= 0.f || box.height <= 0.f) { return; }
    const auto size = m_gameMap->GetMapSize();
    const auto tile = m_gameMap->GetTileSize();
    const float x = std::clamp(box.left, 0.f, std::max(0.f, size.x * tile - box.width));
    const float y = std::clamp(box.top, 0.f, std::max(0.f, size.y * tile - box.height));
    if (x != box.left || y != box.top) {
        i_pos->MoveBy(x - box.left, y - box.top);
        i_collidable->SetPosition(i_pos->GetPosition());
    }
}

void S_Collision::MapCollisions(const EntityId &i_entity, C_Position *i_pos, C_Collidable *i_col) {
    unsigned int TileSize = m_gameMap->GetTileSize();
    auto &c = m_candidates;
    c.clear();
    sf::FloatRect EntityAABB = i_col->GetCollidable();
    int fromX = floor(EntityAABB.left / TileSize);
    int fromY = floor(EntityAABB.top / TileSize);
    int toX = ceil((EntityAABB.left + EntityAABB.width) / TileSize);
    int toY = ceil((EntityAABB.top + EntityAABB.height) / TileSize);

    {
        GAMELL_PROFILE_SCOPE("Collision / collect tile candidates");
        for (int x = fromX; x <= toX; x++) {
            for (int y = fromY; y <= toY; y++) {
                const unsigned occupied = m_gameMap->OccupiedLayers(x,y);
                for (unsigned l=0; (occupied >> l) != 0; ++l) {
                    if (!(occupied & (1u << l))) { continue; }
                    Tile *t = m_gameMap->GetTile(x, y, l);
                    if (!t) { continue; }
                    //checks for collision with check out points
                    if (t->m_checkout) {
                        if (!m_world) { continue; }
                        m_world->SwitchTo(t->m_checkoutMap);
                    }
                    if (t->m_linkedEntity != -1) {
                        EntityManagerNew *entities = m_systemMgr->GetEntityManager();

                        if (entities->HasComponent(
                                t->m_linkedEntity, Component::Collidable) &&
                            entities->HasComponent(t->m_linkedEntity, Component::SpriteSheet)) {
                            // The linked entity owns collision for this placement.
                            continue;
                        }
                    }

                    if (!t->m_properties->m_solid) { continue; }
                    const sf::FloatRect localBounds = t->m_properties->GetCollisionBounds();

                    sf::FloatRect TileAABB(
                        x * TileSize + localBounds.left,
                        y * TileSize + localBounds.top,
                        localBounds.width,
                        localBounds.height
                    );
                    sf::FloatRect intersection;
                    EntityAABB.intersects(TileAABB, intersection);
                    float S = intersection.width * intersection.height;
                    c.emplace_back(S, TileAABB, t->m_properties);
                    break;
                }
            }
        }
    }
    if (c.empty()) { return; }
    GAMELL_PROFILE_COUNT(candidates, c.size());
    GAMELL_PROFILE_SCOPE("Collision / sort and resolve tiles");
    std::sort(c.begin(), c.end(), [](CollisionElement &i_1, CollisionElement &i_2) {
        return i_1.m_area > i_2.m_area;
    });

    for (auto &col: c) {
        EntityAABB = i_col->GetCollidable();
        if (!EntityAABB.intersects(col.m_tileBounds)) { continue; }
        GAMELL_PROFILE_COUNT(contacts, 1);
        float xDiff = ((EntityAABB.left + (EntityAABB.width / 2)) - (
                           col.m_tileBounds.left + (col.m_tileBounds.width / 2)));
        float yDiff = ((EntityAABB.top + (EntityAABB.height / 2)) - (
                           col.m_tileBounds.top + (col.m_tileBounds.height / 2)));
        float resolve = 0;
        if (std::abs(xDiff) > std::abs(yDiff)) {
            if (xDiff > 0) {
                resolve = (col.m_tileBounds.left + col.m_tileBounds.width) - EntityAABB.left;
            } else {
                resolve = -((EntityAABB.left + EntityAABB.width) - col.m_tileBounds.left);
            }
            i_pos->MoveBy(resolve, 0);
            i_col->SetPosition(i_pos->GetPosition());
            m_systemMgr->AddEvent(i_entity, (EventId) EntityEvent::Colliding_X);
            i_col->CollideOnX();
        } else {
            if (yDiff > 0) {
                resolve = (col.m_tileBounds.top + col.m_tileBounds.height) - EntityAABB.top;
            } else {
                resolve = -((EntityAABB.top + EntityAABB.height) - col.m_tileBounds.top);
            }
            i_pos->MoveBy(0, resolve);
            i_col->SetPosition(i_pos->GetPosition());
            m_systemMgr->AddEvent(i_entity, (EventId) EntityEvent::Colliding_Y);
            i_col->CollideOnY();
        }
    }
}

void S_Collision::EntityCollisions() {
    GAMELL_PROFILE_SCOPE("S_Collision::EntityCollisions");
    auto *entities = m_systemMgr->GetEntityManager();
    for (auto player: m_entities) {
        auto *playerType = entities->GetComponent<C_Type>(player, Component::Type);
        if (!playerType || playerType->GetType() != EntityType::Player) { continue; }
        auto *position = entities->GetComponent<C_Position>(player, Component::Position);
        auto *collider = entities->GetComponent<C_Collidable>(player, Component::Collidable);
        auto resolve = [&](const sf::FloatRect &obstacle, bool post) {
            const auto box = collider->GetCollidable();
            if (!box.intersects(obstacle)) { return; }
            GAMELL_PROFILE_COUNT(contacts, 1);
            const float dx = box.left + box.width * .5f - (obstacle.left + obstacle.width * .5f);
            const float dy = box.top + box.height * .5f - (obstacle.top + obstacle.height * .5f);
            const float pushX = dx > 0
                                    ? obstacle.left + obstacle.width - box.left
                                    : obstacle.left - box.left - box.width;
            const float pushY = dy > 0 ? obstacle.top + obstacle.height - box.top : obstacle.top - box.top - box.height;
            // On a narrow post, resolve the smallest penetration so a glancing
            // contact at its inside edge lets the player slide into the opening.
            if (post ? std::abs(pushX) < std::abs(pushY) : std::abs(dx) > std::abs(dy)) {
                position->MoveBy(pushX, 0);
                collider->CollideOnX();
                m_systemMgr->AddEvent(player, (EventId) EntityEvent::Colliding_X);
            } else {
                position->MoveBy(0, pushY);
                collider->CollideOnY();
                m_systemMgr->AddEvent(player, (EventId) EntityEvent::Colliding_Y);
            }
            collider->SetPosition(position->GetPosition());
        };
        for (auto other: m_entities) {
            if (other == player) { continue; }
            auto *type = entities->GetComponent<C_Type>(other, Component::Type);
            if (!type) { continue; }
            if (type->GetType() == EntityType::Door) {
                auto *door = entities->GetComponent<C_Interactable>(other, Component::Interactable);
                if (door && door->GetDoorOpened()) {
                    auto *visual = entities->GetComponent<C_SpriteSheet>(other, Component::SpriteSheet);
                    auto *anchor = entities->GetComponent<C_Position>(other, Component::Position);
                    if (visual && visual->GetSpriteSheet()) {
                        for (const auto &post: visual->GetSpriteSheet()->OpenDoorPosts(anchor->GetPosition())) {
                            resolve(post, true);
                        }
                    }
                    continue;
                }
            }
            resolve(entities->GetComponent<C_Collidable>(other, Component::Collidable)->GetCollidable(), false);
        }
    }
}

void S_Collision::Notify(const Message &i_message) {
    GAMELL_PROFILE_SCOPE("S_Collision::Notify");
    EntityMessage m = (EntityMessage) i_message.m_type;
    switch (m) {
        case EntityMessage::Interaction_Completed: {
            auto *entities = m_systemMgr->GetEntityManager();
            const auto id = i_message.m_receiver;
            auto *type = entities->GetComponent<C_Type>(id, Component::Type);
            if (!type || type->GetType() != EntityType::Door) { return; }
            auto *collider = entities->GetComponent<C_Collidable>(id, Component::Collidable);
            auto *position = entities->GetComponent<C_Position>(id, Component::Position);
            if (!collider || !position) { return; }
            collider->SetCollidable(i_message.m_int ? sf::FloatRect{} : collider->GetInitialCollidable());
            collider->SetPosition(position->GetPosition());
            break;
        }
        case EntityMessage::Dead: {
            C_Collidable *collidable = m_systemMgr->GetEntityManager()->GetComponent<C_Collidable>(
                i_message.m_receiver, Component::Collidable);
            C_Position *position = m_systemMgr->GetEntityManager()->GetComponent<C_Position>(
                i_message.m_receiver, Component::Position);
            if (!collidable) { break; }
            if (!position) { break; }
            collidable->SetCollidable(sf::FloatRect(0, 0, 0, 0));
            position->SetElevation(position->getElevation() - 1);
            break;
        }
        default:
            break;
    }
}

void S_Collision::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
    return;
}

void S_Collision::LoadMaterial(const std::string &i_materialName) {
}

void S_Collision::LoadMaterials() {
}
