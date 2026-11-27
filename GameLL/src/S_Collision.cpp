#include "S_Collision.h"
#include "C_Type.h "
S_Collision::S_Collision(SystemManager* i_systemMgr) :S_Base(System::Collision, i_systemMgr), m_world(nullptr) {
	Bitmask req; 
	req.turnOnBit((unsigned int)Component::Collidable);
	req.turnOnBit((unsigned int)Component::Position);
	m_requiredComponents.push_back(req);
	req.Clear();
	m_gameMap = nullptr;
	m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Interaction_Completed,this);
}

void S_Collision::SetWorld(World* i_world)
{
	m_world = i_world; 
}

Map* S_Collision::GetMap() { return m_gameMap; }
void S_Collision::SetMap(Map* i_map) { m_gameMap = i_map; }

void S_Collision::Update(float i_dT){
	if (!m_gameMap) { return; }
	EntityManagerNew* entities = m_systemMgr->GetEntityManager();
	for (auto& entity : m_entities) {
		C_Position* pos = entities->GetComponent<C_Position>(entity, Component::Position);
		C_Collidable* collidable = entities->GetComponent<C_Collidable>(entity, Component::Collidable);
		collidable->SetPosition(pos->GetPosition());
		collidable->ResetCollisionFlags();
		CheckOutOfBounds(pos, collidable);
		MapCollisions(entity, pos, collidable);
	}
	EntityCollisions();
}

void S_Collision::CheckOutOfBounds(C_Position* i_pos, C_Collidable* i_collidable) {
	unsigned int TileSize = m_gameMap->GetTileSize();
	if (i_pos->GetPosition().x < (i_collidable->GetCollidable().width)/2) {
		i_pos->SetPosition(sf::Vector2f(i_collidable->GetCollidable().width/2, i_pos->GetPosition().y));
		i_collidable->SetPosition(i_pos->GetPosition());
	}
	else if (i_pos->GetPosition().x > ((m_gameMap->GetMapSize().x * TileSize)-i_collidable->GetCollidable().width/2)) {
		i_pos->SetPosition(sf::Vector2f(((m_gameMap->GetMapSize().x * TileSize)-i_collidable->GetCollidable().width/2), 
			i_pos->GetPosition().y));
		i_collidable->SetPosition(i_pos->GetPosition());
	}

	if (i_pos->GetPosition().y < (i_collidable->GetCollidable().height)/2) {
		i_pos->SetPosition(sf::Vector2f(i_pos->GetPosition().x, i_collidable->GetCollidable().height/2));
		i_collidable->SetPosition(i_pos->GetPosition());
	}
	else if (i_pos->GetPosition().y > ((m_gameMap->GetMapSize().y * TileSize)- i_collidable->GetCollidable().height /2 )) {
		i_pos->SetPosition(sf::Vector2f(i_pos->GetPosition().x, ((m_gameMap->GetMapSize().y * TileSize)- 
			i_collidable->GetCollidable().height/2)));
		i_collidable->SetPosition(i_pos->GetPosition());
	}
}

void S_Collision::MapCollisions(const EntityId& i_entity, C_Position* i_pos, C_Collidable* i_col) {
	unsigned int TileSize = m_gameMap->GetTileSize();
	Collisions c; 
	sf::FloatRect EntityAABB = i_col->GetCollidable();
	int fromX = floor(EntityAABB.left / TileSize);
	int fromY = floor(EntityAABB.top / TileSize);
	int toX = ceil((EntityAABB.left + EntityAABB.width) / TileSize);
	int toY = ceil((EntityAABB.top + EntityAABB.height) / TileSize);

	for (int x = fromX; x <= toX; x++) {
		for (int y = fromY; y <= toY; y++) {
			for (int l = 0; l < Sheet::Num_Layers; l++) {
				Tile* t = m_gameMap->GetTile(x, y, l);
				if (!t) { continue; }
				//checks for collision with check out points 
				if (t->m_checkout) {
					if (!m_world) { continue; }
					m_world->SwitchTo(t->m_checkoutMap);
				}
				if (t->m_linkedEntity != -1) {
				EntityManagerNew* entities = m_systemMgr->GetEntityManager();

    				if (entities->HasComponent(
						t->m_linkedEntity, Component::Collidable) &&
						entities->HasComponent(t->m_linkedEntity,Component::SpriteSheet)) {
        			// The linked entity owns collision for this placement.
        			continue;
					}
				}

 				if (!t->m_properties->m_solid) { continue; }
				const sf::FloatRect localBounds = t->m_properties->GetCollisionBounds();
				if (localBounds.left > 0 ) {
					printf("Hello World");
				}

				sf::FloatRect TileAABB(
					x * TileSize + localBounds.left,
					y * TileSize + localBounds.top,
					localBounds.width,
					localBounds.height
				);
				sf::FloatRect intersection;
				EntityAABB.intersects(TileAABB,intersection);
				float S = intersection.width * intersection.height;
				c.emplace_back(S, TileAABB,  t->m_properties);
				break;
			}
		}

	}

	
	if (c.empty()) { return; }
	std::sort(c.begin(), c.end(), [](CollisionElement& i_1, CollisionElement& i_2) {
		return i_1.m_area > i_2.m_area;
		});

	for (auto& col : c) {
		EntityAABB = i_col->GetCollidable();
		if (!EntityAABB.intersects(col.m_tileBounds)) { continue; }
		float xDiff = ((EntityAABB.left + (EntityAABB.width / 2)) - (col.m_tileBounds.left + (col.m_tileBounds.width / 2)));
		float yDiff = ((EntityAABB.top + (EntityAABB.height / 2)) - (col.m_tileBounds.top + (col.m_tileBounds.height / 2)));
		float resolve = 0;
		if (std::abs(xDiff) > std::abs(yDiff)) {
			if (xDiff > 0) {
				resolve = (col.m_tileBounds.left + col.m_tileBounds.width) - EntityAABB.left;
			}
			else {
				resolve = -((EntityAABB.left + EntityAABB.width) - col.m_tileBounds.left);
			}
			i_pos->MoveBy(resolve, 0);
			i_col->SetPosition(i_pos->GetPosition());
			m_systemMgr->AddEvent(i_entity, (EventId)EntityEvent::Colliding_X);
			i_col->CollideOnX();
		}
		else {
			if (yDiff > 0) {
				resolve = (col.m_tileBounds.top + col.m_tileBounds.height) - EntityAABB.top;
			}
			else {
				resolve = -((EntityAABB.top + EntityAABB.height) - col.m_tileBounds.top);
				
			}
			i_pos->MoveBy(0, resolve);
			i_col->SetPosition(i_pos->GetPosition());
			m_systemMgr->AddEvent(i_entity, (EventId)EntityEvent::Colliding_Y);
			i_col->CollideOnY();
		}
	}
}

void S_Collision::EntityCollisions() {
	EntityManagerNew* entities = m_systemMgr->GetEntityManager();
	for (auto itr = m_entities.begin(); itr != m_entities.end(); ++itr) {
		for (auto itr2 = std::next(itr); itr2 != m_entities.end(); ++itr2) {
			C_Collidable* collidable1 = entities->GetComponent<C_Collidable>(*itr, Component::Collidable);
			C_Collidable* collidable2 = entities->GetComponent<C_Collidable>(*itr2, Component::Collidable);
			C_Type* type1 = entities->GetComponent<C_Type>(*itr, Component::Type);
			C_Type* type2 = entities->GetComponent<C_Type>(*itr2, Component::Type);
			if (!type1 || !type2 ){continue; }
			if (collidable1->GetCollidable().intersects(collidable2->GetCollidable())) {
				if (type1->GetType()==EntityType::Player) {
					C_Position* i_pos = entities->GetComponent<C_Position>(*itr, Component::Position);
					sf::FloatRect PlayerAABB =  collidable1->GetCollidable();
					sf::FloatRect EntityAABB = collidable2->GetCollidable();
					sf::FloatRect intersection;
					PlayerAABB.intersects(EntityAABB, intersection);
					float xDiff = ((PlayerAABB.left + (PlayerAABB.width / 2)) - (EntityAABB.left + (EntityAABB.width / 2)));
					float yDiff = ((PlayerAABB.top + (PlayerAABB.height / 2)) - (EntityAABB.top + (EntityAABB.height / 2)));
					float resolve = 0;
					if (std::abs(xDiff) > std::abs(yDiff)) {
							if (xDiff > 0) {
								resolve = (EntityAABB.left + EntityAABB.width) - PlayerAABB.left;
							}
							else {
								resolve = -((PlayerAABB.left + PlayerAABB.width) - EntityAABB.left);
							}
							i_pos->MoveBy(resolve, 0);
							collidable1->SetPosition(i_pos->GetPosition());
							m_systemMgr->AddEvent(*itr, (EventId)EntityEvent::Colliding_X);
							collidable1->CollideOnX();
						}
						else {
							if (yDiff > 0) {
								resolve = (EntityAABB.top + EntityAABB.height) - PlayerAABB.top;
							}
							else {
								resolve = -((PlayerAABB.top + PlayerAABB.height) - EntityAABB.top);

							}
							i_pos->MoveBy(0, resolve);
							collidable1->SetPosition(i_pos->GetPosition());
							m_systemMgr->AddEvent(*itr, (EventId)EntityEvent::Colliding_Y);
							collidable1->CollideOnY();
						}
					}
				else if (type2->GetType()==EntityType::Player) {
					C_Position* i_pos = entities->GetComponent<C_Position>(*itr2, Component::Position);
					sf::FloatRect PlayerAABB =  collidable2->GetCollidable();
					sf::FloatRect EntityAABB = collidable1->GetCollidable();
					sf::FloatRect intersection;
					PlayerAABB.intersects(EntityAABB, intersection);
					float xDiff = ((PlayerAABB.left + (PlayerAABB.width / 2)) - (EntityAABB.left + (EntityAABB.width / 2)));
					float yDiff = ((PlayerAABB.top + (PlayerAABB.height / 2)) - (EntityAABB.top + (EntityAABB.height / 2)));
					float resolve = 0;
					if (std::abs(xDiff) > std::abs(yDiff)) {
						if (xDiff > 0) {
							resolve = (EntityAABB.left + EntityAABB.width) - PlayerAABB.left;
						}
						else {
							resolve = -((PlayerAABB.left + PlayerAABB.width) - EntityAABB.left);
						}
						i_pos->MoveBy(resolve, 0);
						collidable2->SetPosition(i_pos->GetPosition());
						m_systemMgr->AddEvent(*itr2, (EventId)EntityEvent::Colliding_X);
						collidable2->CollideOnX();
					}
					else {
						if (yDiff > 0) {
							resolve = (EntityAABB.top + EntityAABB.height) - PlayerAABB.top;
						}
						else {
							resolve = -((PlayerAABB.top + PlayerAABB.height) - EntityAABB.top);

						}
						i_pos->MoveBy(0, resolve);
						collidable2->SetPosition(i_pos->GetPosition());
						m_systemMgr->AddEvent(*itr2, (EventId)EntityEvent::Colliding_Y);
						collidable2->CollideOnY();
					}
				}


			}
		}
	}

}
void S_Collision::Notify(const Message& i_message) {
	if (static_cast<EntityMessage>(i_message.m_type) != EntityMessage::Interaction_Completed ||
		!HasEntity(i_message.m_receiver)) { return; }
	auto* entities = m_systemMgr->GetEntityManager();
	const auto id = i_message.m_receiver;
	auto* type = entities->GetComponent<C_Type>(id, Component::Type);
	if (!type || type->GetType() != EntityType::Door) { return; }
	auto* collider = entities->GetComponent<C_Collidable>(id, Component::Collidable);
	auto* position = entities->GetComponent<C_Position>(id, Component::Position);
	if (!collider || !position) { return; }
	collider->SetCollidable(i_message.m_int ? sf::FloatRect{} : collider->GetInitialCollidable());
	collider->SetPosition(position->GetPosition());
}
void S_Collision::HandleEvent(const EntityId& i_entity, const EntityEvent& i_event) {
	return;
}

void S_Collision::LoadMaterial(const std::string& i_materialName)
{
}

void S_Collision::LoadMaterials()
{
}
