#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
#endif
#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include "World.h"
#include "S_Renderer.h"
#include <cmath>
#include <cstdlib>
#include <chrono>
#include <array>
#include "C_Interactable.h"
#include "C_Collidable.h"
#include "C_HP.h"
#include "C_State.h"
#include "C_Weapon.h"
#include "C_Skeleton.h"
#include <openbone/document.hpp>

namespace {
    sf::Color RigColor(const openbone::RGBA &i_rgba) {
        const auto channel = [](double value) {
            return static_cast<sf::Uint8>(
                std::lround(std::clamp(value, 0.0, 1.0) * 255.0)
            );
        };

        return {
            channel(i_rgba[0]),
            channel(i_rgba[1]),
            channel(i_rgba[2]),
            channel(i_rgba[3])
        };
    }

    bool DrawSkeleton(sf::RenderTarget &i_target, C_Skeleton &i_rig,
                      sf::Vector2f i_origin
    ) {
        auto *instance = i_rig.GetInstance();
        auto *resource = i_rig.GetActiveResource();
        if (!instance || !resource) {
            return false;
        }
        const auto list = instance->drawList();
        if (list.items.empty() || !list.clips.empty()) {
            return false;
        }
        std::vector<const sf::Texture *> textures;
        textures.reserve(list.items.size());
        for (const auto &item: list.items) {
            const auto count = item.vertices.size() / 2;
            if (!item.texture || item.indices.empty() ||
                item.vertices.size() % 2 != 0 ||
                item.uvs.size() != item.vertices.size() ||
                item.dark || item.isParticles || item.text ||
                (item.blend != openbone::BlendMode::Normal &&
                 item.blend != openbone::BlendMode::Additive) ||
                std::any_of(item.indices.begin(), item.indices.end(),
                            [count](auto index) { return index >= count; })) {
                return false;
            }
            const auto *texture = resource->GetTexture(item.texture->id,
                                                       item.texture->src);
            if (!texture) {
                return false;

            }
             textures.push_back(texture);
        }
        std::vector<sf::Vertex> triangles;
        for (std::size_t i = 0; i < list.items.size(); ++i) {
            const auto &item = list.items[i];
            const auto *texture = textures[i];
            const auto size = texture->getSize();
            const auto color = RigColor(item.color);
            triangles.clear();
            triangles.reserve(item.indices.size());
            for (const auto index: item.indices) {
                const std::size_t v = 2 *
                                      static_cast<std::size_t>(index);
                triangles.emplace_back(
                    i_rig.RigToWorld(
                               i_origin, {item.vertices[v], item.vertices[v + 1]}),
                    color, sf::Vector2f(item.uvs[v] * size.x,
                                        item.uvs[v + 1] * size.y

                    )
                );
            }
            sf::RenderStates states(texture);
            states.blendMode = item.blend == openbone::BlendMode::Additive ? sf::BlendAdd : sf::BlendAlpha;
            i_target.draw(triangles.data(), triangles.size(),
                          sf::Triangles, states);
        }
        return true;
    }
}


S_Renderer::S_Renderer(SystemManager *i_systemMgr) : S_Base(System::Renderer, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Position);
    req.turnOnBit((unsigned int) Component::SpriteSheet);
    m_requiredComponents.push_back(req);
    req.Clear();
    req.turnOnBit(unsigned(Component::Position));
    req.turnOnBit(unsigned(Component::Skeleton));
    m_requiredComponents.push_back(req);
    req.Clear();
#ifdef GAMELL_ENABLE_3D
    req.turnOnBit(unsigned(Component::Position));
    req.turnOnBit(unsigned(Component::Model3D));
    m_requiredComponents.push_back(req);
#endif

    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Direction_Changed, this);
}

S_Renderer::~S_Renderer() {
}

void S_Renderer::Update(float i_dT) {
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    for (auto &entity: m_entities) {
        C_Position *position = entities->GetComponent<C_Position>(entity, Component::Position);

        C_Drawable *drawable = nullptr;
        if (entities->HasComponent(entity, Component::SpriteSheet)) {
            drawable = entities->GetComponent<C_Drawable>(entity, Component::SpriteSheet);
        } else { continue; }
        drawable->UpdatePosition(position->GetPosition());
    }
}

void S_Renderer::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
    if (i_event == EntityEvent::Moving_Left || i_event == EntityEvent::Moving_Right
        || i_event == EntityEvent::Moving_Up || i_event == EntityEvent::Moving_Down ||
        i_event == EntityEvent::Elevation_Change || i_event == EntityEvent::Spawned
    ) {
        SortDrawables();
    }
}

void S_Renderer::Notify(const Message &i_message) {
    GAMELL_PROFILE_SCOPE("S_Renderer::Notify");
    if (HasEntity(i_message.m_receiver)) {
        EntityMessage m = (EntityMessage) i_message.m_type;
        switch (m) {
            case EntityMessage::Direction_Changed:
                SetSheetDirection(i_message.m_receiver, (Direction) i_message.m_int);
                break;
        }
    }
}

// Existing gameplay calls continue working.
void S_Renderer::Render(Window *window, unsigned int layer) {
    if (!window) {
        return;
    }

    sf::RenderTexture *scene = window->GetSceneTexture();
    Render(*scene, scene->getView(), layer);
}

void S_Renderer::Prepare(const sf::View &view) {
    GAMELL_PROFILE_SCOPE("Rendering / prepare sprite commands");

#ifdef GAMELL_ENABLE_3D
    m_models.calls = 0;
    visibleModels = 0;
    modelRenderMs = 0.f;
#endif
    m_layers.resize(Sheet::Num_Layers);

    for (auto &layer : m_layers) {
        layer.clear();
    }

    auto *entities = m_systemMgr->GetEntityManager();

    if (!entities) {
        return;
    }

    const auto half = view.getSize() * 0.5f;
    const auto radians = view.getRotation() * 0.01745329252f;
    const auto cosine = std::abs(std::cos(radians));
    const auto sine = std::abs(std::sin(radians));

    const sf::Vector2f extent(
        cosine * half.x + sine * half.y,
        sine * half.x + cosine * half.y
    );

    const sf::FloatRect visible(
        view.getCenter() - extent,
        extent * 2.f
    );

    for (auto id : m_entities) {

        auto *position = entities->GetComponent<C_Position>(
            id, Component::Position
        );

        if (!position) {
            continue;
        }

        auto *component = entities->GetComponent<C_SpriteSheet>(
            id, Component::SpriteSheet
        );

        auto *sheet = component
            ? component->GetSpriteSheet()
            : nullptr;

        auto *actor = entities->GetComponent<C_Interactable>(
            id, Component::Interactable
        );

        const bool door =
            actor && actor->GetType() == InteractionType::Door;

        auto *skeleton = entities->GetComponent<C_Skeleton>(
            id, Component::Skeleton
        );

        const bool useSkeleton =
            skeleton && skeleton->IsActive() && !door;

        bool useModel = false;

#ifdef GAMELL_ENABLE_3D
        auto *model = entities->GetComponent<C_Model3D>(
            id, Component::Model3D
        );

        useModel = model && model->enabled && model->pose &&
                   visible.intersects(model->style.bounds(position->GetPosition()));
#endif

        if (!sheet && !useModel && !useSkeleton) {
            continue;
        }

        if (!useModel && !useSkeleton &&
            !visible.intersects(
                sheet->GetSprite()->getGlobalBounds()
            )) {
            GAMELL_PROFILE_COUNT(culled, 1);
            continue;
        }

        GAMELL_PROFILE_COUNT(visible, 1);

        const Command cmd{
            id,
            position,
            sheet,
            !door || !actor->GetDoorOpened(),
            door, useModel
        };

        const long long base = position->getElevation();

        auto queue = [&](long long layer) {
            if (layer < 0 || layer >= Sheet::Num_Layers) {
                return;
            }

            auto &list =
                m_layers[static_cast<std::size_t>(layer)];

            if (list.empty() || list.back().id != id) {
                GAMELL_PROFILE_COUNT(
                    spriteGrowth,
                    list.size() == list.capacity()
                );

                list.push_back(cmd);
            }
        };

        queue(base);

        if (sheet && cmd.parts && !useModel && !useSkeleton) {
            for (const auto &part : sheet->Parts()) {
                queue(base + part.layerOffset);
            }
        }
    }
}
void S_Renderer::RenderWorld(sf::RenderTarget &target, const sf::View &view, World *world) {
    const auto previous = target.getView();
    target.setView(view);
    Prepare(view);
    for (unsigned layer = 0; layer < Sheet::Num_Layers; ++layer) {
        if (world) { world->Draw(target, view, layer); }
        DrawPrepared(target, layer);
    }
    target.setView(previous);
}

void S_Renderer::Render(sf::RenderTarget &target, const sf::View &view, unsigned layer) {
    if (layer >= Sheet::Num_Layers) { return; }
    const auto previous = target.getView();
    target.setView(view);
    Prepare(view);
    DrawPrepared(target, layer);
    target.setView(previous);
}


void S_Renderer::DrawPrepared(sf::RenderTarget &target, unsigned layer) {
    GAMELL_PROFILE_SCOPE_VALUE("Rendering / entity layer", layer);

    if (layer >= m_layers.size() || m_layers[layer].empty()) {
        return;
    }

    GAMELL_PROFILE_SCOPE("Rendering / cull and draw sprites");
    GAMELL_PROFILE_GPU("GPU / Sprite layer");

    auto *entities = m_systemMgr->GetEntityManager();

    const sf::Texture *texture = nullptr;

    m_vertices.clear();

    auto flush = [&] {
        if (m_vertices.empty()) {
            return;
        }

        GAMELL_PROFILE_SCOPE("Rendering / sprite batch");

#ifdef TRACY_ENABLE
        const auto start = std::chrono::steady_clock::now();
#endif

        if (m_vertices.size() == 6) {
            m_vertices[3] = m_vertices[5];

            target.draw(
                m_vertices.data(),
                4,
                sf::TriangleStrip,
                sf::RenderStates(texture)
            );

            GAMELL_PROFILE_COUNT(spriteVertices, 4);

        } else {

            target.draw(
                m_vertices.data(),
                m_vertices.size(),
                sf::Triangles,
                sf::RenderStates(texture)
            );

            GAMELL_PROFILE_COUNT(
                spriteVertices,
                m_vertices.size()
            );
        }

        GAMELL_PROFILE_COUNT(
            spriteSubmitMs,
            (std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - start
            ).count())
        );

        GAMELL_PROFILE_COUNT(spriteBatches, 1);
        GAMELL_PROFILE_COUNT(spriteTextures, texture != nullptr);
        GAMELL_PROFILE_COUNT(spriteDraws, 1);

        GAMELL_PROFILE_COUNT(
            vertices,
            m_vertices.size() == 6 ? 4 : m_vertices.size()
        );

        GAMELL_PROFILE_COUNT(bindings, texture != nullptr);

        m_vertices.clear();
    };

    for (const auto &cmd : m_layers[layer]) {

        auto *position = cmd.position;
        auto *sheet = cmd.sheet;

        if (!position) {
            continue;
        }

        const bool useParts = cmd.parts;
        const auto entity = cmd.id;
        const auto base = position->getElevation();

        auto *collidable = layer == base
            ? entities->GetComponent<C_Collidable>(
                entity, Component::Collidable
            )
            : nullptr;

        // =========================================
        // Blockbench 3D rendering
        // =========================================

        bool drewModel = false;

#ifdef GAMELL_ENABLE_3D

        auto *model = entities->GetComponent<C_Model3D>(
            entity, Component::Model3D
        );

        if (model && layer == base) {
            model->fallbackReason = !model->enabled ? "3D disabled" : model->loadError;
            if (cmd.modelCandidate) {

                flush();

                if (m_contactShadows && model->shadow > 0.f) {

                    DrawContactShadow(
                        target,
                        position->GetPosition() + model->style.offset,
                        model->style.scale * model->shadow,
                        false
                    );
                }

                drewModel = DrawModel(
                    target,
                    position->GetPosition(),
                    model->style,
                    model->draws()
                );

                if (drewModel) ++visibleModels;
                if (!drewModel || m_models.usedSoftware()) model->fallbackReason = m_models.lastError();

                if (drewModel && model->debug) {

                    model->debugDraw(
                        target,
                        position->GetPosition()
                    );
                }

            }
        }

#endif

        // =========================================
        // OpenBone skeletal rendering
        // =========================================

        bool drewSkeleton = false;

        auto *skeleton = entities->GetComponent<C_Skeleton>(
            entity, Component::Skeleton
        );

        if (!drewModel &&
            skeleton &&
            skeleton->IsActive() &&
            layer == base &&
            !cmd.door) {

            flush();

            drewSkeleton = DrawSkeleton(
                target,
                *skeleton,
                position->GetPosition()
            );
        }

        // =========================================
        // Standard SpriteSheet rendering
        // =========================================

#ifdef GAMELL_ENABLE_3D
        if (model && layer == base) {
            model->appearance = drewModel ? (m_models.usedSoftware() ? "Model3D CPU" : "Model3D OpenGL") : drewSkeleton ? "OpenBone" :
                                sheet ? "SpriteSheet" : "none";
        }
#endif
        static const bool trace = std::getenv("GAMELL_3D_OVERLAY") != nullptr;
        if (trace && layer == base) {
            std::string active = drewSkeleton ? "OpenBone " + skeleton->GetCurrentClip() :
                                 sheet ? "SpriteSheet" : "none";
#ifdef GAMELL_ENABLE_3D
            if (model) active = model->appearance + " " + model->file + " " + model->fallbackReason;
#endif
            if (m_lastAppearance[entity] != active) {
                m_lastAppearance[entity] = active;
                std::cout << "[visual] id=" << entity << " " << active << std::endl;
            }
        }
        if (!drewModel && !drewSkeleton && sheet) {

            sf::Vector2f offset;

            const auto *atlas = sheet->PackedTexture(offset);

            const auto *next = atlas
                ? atlas
                : sheet->GetSprite()->getTexture();

            if (texture != next) {
                flush();
                texture = next;
            }

#ifdef TRACY_ENABLE
            const auto capacity = m_vertices.capacity();
#endif

            // Contact shadows

            if (m_contactShadows && collidable && !cmd.door) {

                const auto &box = collidable->GetCollidable();

                const sf::Vector2f feet(
                    box.left + box.width * 0.5f,
                    box.top + box.height - 1.f
                );

                if (!atlas) {
                    flush();
                }

                DrawContactShadow(
                    target,
                    feet,
                    box.width * 0.62f,
                    atlas != nullptr
                );
            }

            const auto start = m_vertices.size();

            sheet->AppendLayer(
                m_vertices,
                base,
                layer,
                useParts && !cmd.modelCandidate && !(skeleton && skeleton->IsActive() && !cmd.door),
                offset
            );

            GAMELL_PROFILE_COUNT(
                spriteGrowth,
                m_vertices.capacity() != capacity
            );

            GAMELL_PROFILE_COUNT(
                packedSprites,
                atlas && m_vertices.size() != start
            );

            GAMELL_PROFILE_COUNT(
                sprites,
                (m_vertices.size() - start) / 6
            );
        }

        // =========================================
        // Debug hitboxes
        // =========================================

        if (layer != base) {
            continue;
        }

        if (m_showHitBox || m_showHealthBar) {
            flush();
        }

        if (m_showHitBox && collidable) {

            auto outline = [&](const sf::FloatRect &bounds) {

                if (bounds.width <= 0 ||
                    bounds.height <= 0) {
                    return;
                }

                m_AABB.setSize(bounds.getSize());
                m_AABB.setPosition(bounds.getPosition());
                m_AABB.setFillColor(sf::Color::Transparent);
                m_AABB.setOutlineColor(sf::Color::Red);
                m_AABB.setOutlineThickness(2.f);

                target.draw(m_AABB);
            };

            if (!useParts && sheet && !drewModel) {

                for (const auto &post :
                    sheet->OpenDoorPosts(position->GetPosition())) {

                    outline(post);
                }

            } else {

                outline(collidable->GetCollidable());
            }
        }

        // =========================================
        // Debug health bar
        // =========================================

        auto *health = entities->GetComponent<C_HP>(
            entity, Component::HP
        );

        if (health && m_showHealthBar) {

            sf::RectangleShape *hp = health->GetHealthBar();

            hp->setPosition(
                position->GetPosition().x - 30.f,
                position->GetPosition().y - 40.f
            );

            target.draw(*hp);
        }

        // =========================================
        // Weapon aiming
        // =========================================

        auto *weapon = entities->GetComponent<C_Weapon>(
            entity, Component::Weapon
        );

        if (!weapon) {
            continue;
        }

        auto *state = entities->GetComponent<C_State>(
            entity, Component::State
        );

        if (!state) {
            continue;
        }

        if ((state->GetState() == EntityState::Targeting ||
             state->GetState() == EntityState::Targeting_Run) &&
             weapon->GetWeaponEquiped()) {

            SharedContext *ctx = m_systemMgr->GetSharedContext();

            if (!ctx || !ctx->m_eventManager || !ctx->m_wind) {
                continue;
            }

            sf::Vector2i mousePxPos =
                ctx->m_eventManager->GetMousePos(
                    ctx->m_wind->GetRenderWindow()
                );

            sf::Vector2f mousePos =
                ctx->m_wind->GetRenderWindow()->mapPixelToCoords(
                    mousePxPos,
                    *ctx->m_wind->GetGameView()
                );

            mousePos.x -= weapon->GetAimSize() / 2;
            mousePos.y -= weapon->GetAimSize() / 2;

            weapon->GetAim()->setPosition(mousePos);

            // Reticle rendering remains in State_Game::DrawOverlay.
        }
    }

    flush();

    m_layers[layer].clear();
}


void S_Renderer::LoadMaterial(const std::string &i_materialName) {
}

void S_Renderer::LoadMaterials() {
}

void S_Renderer::DebugMode() {
    ToggleHitBox();
    ToggleHealthBar();
}

void S_Renderer::ToggleHitBox() {
    m_showHitBox = !m_showHitBox;
}

void S_Renderer::ToggleHealthBar() {
    m_showHealthBar = !m_showHealthBar;
}


bool &S_Renderer::GetShowHitBox() {
    return m_showHitBox;
}

bool &S_Renderer::GetShowHealthBar() {
    return m_showHealthBar;
}

void S_Renderer::SetSheetDirection(const EntityId &i_entity, const Direction &i_dir) {
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    if (!entities->HasComponent(i_entity, Component::SpriteSheet)) {
        return;
    }
    C_SpriteSheet *sheet = entities->GetComponent<C_SpriteSheet>(i_entity, Component::SpriteSheet);
    sheet->GetSpriteSheet()->SetSpriteDir(i_dir);
}

void S_Renderer::SortDrawables() {
    GAMELL_PROFILE_SCOPE("S_Renderer::SortDrawables");
    EntityManagerNew *entityMgr = m_systemMgr->GetEntityManager();
    std::sort(m_entities.begin(), m_entities.end(), [entityMgr](unsigned int i_1, unsigned int i_2) {
        auto pos1 = entityMgr->GetComponent<C_Position>(i_1, Component::Position);
        auto pos2 = entityMgr->GetComponent<C_Position>(i_2, Component::Position);
        if (pos1->getElevation() == pos2->getElevation()) {
            return pos1->GetPosition().y < pos2->GetPosition().y;
        }
        return pos1->getElevation() < pos2->getElevation();
    });
}

void S_Renderer::DrawContactShadow(
    sf::RenderTarget &target,
    sf::Vector2f feet,
    float radius,
    bool packed
) {
    if (radius <= 0.f) {
        return;
    }

    static constexpr int segments = 20;

    static const std::array<sf::Vector2f, segments + 1> ring = [] {
        std::array<sf::Vector2f, segments + 1> points{};

        for (int i = 0; i <= segments; ++i) {
            const float a = 6.2831853f * i / segments;

            points[i] = sf::Vector2f(
                std::cos(a),
                std::sin(a) * .32f
            );
        }

        return points;
    }();

    // Reserved opaque white texel in the texture atlas.
    const sf::Vector2f white(.5f, .5f);

    m_shadow.setPrimitiveType(sf::TriangleFan);
    m_shadow.resize(segments + 2);

    m_shadow[0] = sf::Vertex(
        feet,
        sf::Color(0, 0, 0, 120),
        white
    );

    for (int i = 0; i <= segments; ++i) {
        const sf::Vector2f position = feet + ring[i] * radius;

        m_shadow[i + 1] = sf::Vertex(
            position,
            sf::Color::Transparent,
            white
        );
    }
    target.draw(m_shadow, sf::BlendAlpha);
}

#ifdef GAMELL_ENABLE_3D
bool S_Renderer::DrawModel(sf::RenderTarget &target, sf::Vector2f anchor, const model3d::Style &style,
                           const std::vector<model3d::Draw> &parts) {
    sf::Clock clock;
    const bool drawn = m_models.draw(target, anchor, style, parts);
    modelRenderMs += clock.getElapsedTime().asMicroseconds() / 1000.f;
    return drawn;
}
#endif
