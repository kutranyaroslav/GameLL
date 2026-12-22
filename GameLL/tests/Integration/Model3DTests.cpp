#ifdef GAMELL_ENABLE_3D
#include <gtest/gtest.h>
#include "Model3D/Renderer.h"
#include <SFML/OpenGL.hpp>
TEST(Hybrid, StaticAndState) {
    sf::RenderTexture target;
    ASSERT_TRUE(target.create(160, 160));
    target.clear(sf::Color::Blue);
    model3d::Renderer renderer;
    model3d::Pose crate(model3d::load("Assets/Models/crate.glb"));
    std::cout << glGetString(GL_VERSION) << " " << glGetString(GL_RENDERER) << std::endl;
    ASSERT_TRUE(renderer.draw(target, {80, 90}, {}, {{crate}}));
    sf::RectangleShape square({8, 8});
    square.setFillColor(sf::Color::Green);
    target.draw(square);
    target.display();
    auto img = target.getTexture().copyToImage();
    EXPECT_GT(img.getPixel(80, 80).r, 70);
    EXPECT_EQ(img.getPixel(2, 2), sf::Color::Green);
    EXPECT_EQ(img.getPixel(45, 50), sf::Color::Blue);
    EXPECT_EQ(renderer.calls, 4u);
}
#endif
#ifdef GAMELL_ENABLE_3D
#include "S_Renderer.h"
TEST(Hybrid, CameraAndOcclusion) {
    SystemManager systems;
    auto renderer = systems.GetSystem<S_Renderer>(System::Renderer);
    sf::RenderTexture target;
    ASSERT_TRUE(target.create(160, 160));
    target.setView(sf::View({220.f, 130.f}, {80.f, 80.f}));
    model3d::Pose crate(model3d::load("Assets/Models/crate.glb"));
    target.clear(sf::Color::Blue);
    ASSERT_TRUE(renderer->DrawModel(target, {220, 140}, {}, {{crate}}));
    sf::RectangleShape wall({20, 20});
    wall.setPosition(220, 120);
    wall.setFillColor(sf::Color::Green);
    target.draw(wall);
    target.display();
    auto img = target.getTexture().copyToImage();
    EXPECT_GT(img.getPixel(70, 80).r, 70);
    EXPECT_EQ(img.getPixel(90, 80), sf::Color::Green);
    EXPECT_EQ(img.getPixel(35, 80), sf::Color::Blue);
}
#endif
#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
TEST(Hybrid, LifetimeCacheReload) {
    TextureManager textures;
    SystemManager systems;
    EntityManagerNew entities(&systems, &textures);
    systems.SetEntityManager(&entities);
    auto renderer = systems.GetSystem<S_Renderer>(System::Renderer);
    auto get = [&](int id) { return entities.GetComponent<C_Model3D>(id, Component::Model3D); };
    int a = entities.AddEntity("Guard3D"), b = entities.AddEntity("Guard3D");
    ASSERT_NE(get(a), nullptr);
    ASSERT_TRUE(get(a)->pose);
    ASSERT_TRUE(get(b)->pose);
    auto first = get(a)->pose->asset;
    EXPECT_EQ(first, get(b)->pose->asset);
    EXPECT_NE(get(a)->pose, get(b)->pose);
    EXPECT_TRUE(renderer->HasEntity(a));
    std::weak_ptr<const model3d::Resource> weak = first;
    first.reset();
    EXPECT_TRUE(entities.RemoveEntity(a));
    EXPECT_FALSE(renderer->HasEntity(a));
    EXPECT_FALSE(weak.expired());
    EXPECT_TRUE(entities.RemoveEntity(b));
    EXPECT_TRUE(weak.expired());
    EXPECT_TRUE(get(entities.AddEntity("Guard3D"))->pose);
}
#endif
#ifdef GAMELL_ENABLE_3D
TEST(Hybrid, AmbientAndProjection) {
    sf::RenderTexture target;
    ASSERT_TRUE(target.create(160, 160));
    model3d::Renderer renderer;
    model3d::Pose crate(model3d::load("Assets/Models/crate.glb"));
    C_Model3D c;
    std::stringstream params("crate.glb 32 0 0 0 pitch=30 resolution=64 shadow=0 ambient=0.25");
    c.ReadIn(params);
    EXPECT_NEAR(c.style.project({0, 0, 1}).y, 16, .001);
    EXPECT_EQ(c.shadow, 0);
    auto red = [&](float ambient) {
        c.style.ambient = ambient;
        target.clear(sf::Color::Blue);
        EXPECT_TRUE(renderer.draw(target, {80, 90}, c.style, {{crate}}));
        target.display();
        return target.getTexture().copyToImage().getPixel(80, 80).r;
    };
    EXPECT_LT(red(.25), red(1));
}
#endif
#ifdef GAMELL_ENABLE_3D
TEST(Hybrid, MovingAndChangingStateAlongsideSprites) {
    TextureManager textures;
    SystemManager systems;
    EntityManagerNew entities(&systems, &textures);
    systems.SetEntityManager(&entities);
    auto renderer = systems.GetSystem<S_Renderer>(System::Renderer);
    auto animation = systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
    int actor = entities.AddEntity("Guard3D"), sprite = entities.AddEntity("Observer2D");
    ASSERT_TRUE(renderer->HasEntity(sprite));
    ASSERT_TRUE(renderer->HasEntity(actor));
    ASSERT_TRUE(entities.HasComponent(actor, Component::State));
    ASSERT_TRUE(entities.HasComponent(actor, Component::NPC));
    auto *state = entities.GetComponent<C_State>(actor, Component::State);
    auto *pos = entities.GetComponent<C_Position>(actor, Component::Position);
    auto *model = entities.GetComponent<C_Model3D>(actor, Component::Model3D);
    auto *other = entities.GetComponent<C_Position>(sprite, Component::Position);
    other->SetPosition(120, 80);
    pos->SetPosition(100, 70);
    state->SetState(EntityState::Walking);
    animation->Update(.3);
    ASSERT_EQ(model->pose->base.clip, model->clip("walk"));
    sf::Vector2f before, after;
    ASSERT_TRUE(animation->TryGetAttachmentWorldPosition(actor, "weapon_socket", before));
    renderer->SortDrawables();
    EXPECT_EQ(renderer->GetEntities().front(), actor);
    pos->MoveBy(17, 21);
    renderer->SortDrawables();
    EXPECT_EQ(renderer->GetEntities().front(), sprite);
    EXPECT_TRUE(animation->TryGetAttachmentWorldPosition(actor, "weapon_socket", after));
    EXPECT_NEAR(after.x - before.x, 17, .0001);
    EXPECT_NEAR(after.y - before.y, 21, .0001);
    state->SetState(EntityState::Dying);
    animation->Update(.2);
    EXPECT_EQ(model->pose->base.clip, model->clip("death"));
    renderer->Update(0);
    sf::RenderTexture frame;
    ASSERT_TRUE(frame.create(220, 180));
    frame.clear();
    renderer->Render(frame, frame.getView(), 3);
    frame.display();
    EXPECT_TRUE(entities.RemoveComponent(actor, Component::Model3D));
    EXPECT_TRUE(renderer->HasEntity(actor)); // Guard still owns its fallback sheet.
    ASSERT_TRUE(entities.RemoveComponent(actor, Component::SpriteSheet));
    EXPECT_FALSE(renderer->HasEntity(actor));
    EXPECT_TRUE(renderer->HasEntity(sprite));
}
TEST(Hybrid, GpuSkinDeforms) {
    sf::RenderTexture target;
    ASSERT_TRUE(target.create(128, 128));
    model3d::Instance pose(model3d::load("Assets/Models/skin.glb"));
    model3d::Renderer renderer;
    pose.base.play(*pose.asset, 0, false, 0);
    auto capture = [&]() {
        target.clear(sf::Color::Transparent);
        EXPECT_TRUE(renderer.draw(target, {64, 80}, {}, {{pose}}));
        target.display();
        return target.getTexture().copyToImage();
    };
    auto first = capture();
    pose.update(.5);
    auto second = capture();
    unsigned changed = 0, filled = 0;
    for (unsigned y = 0; y < 128; ++y)
        for (unsigned x = 0; x < 128; ++x) {
            filled += first.getPixel(x, y).a > 0;
            changed += first.getPixel(x, y) != second.getPixel(x, y);
        }
    EXPECT_GT(filled, 100u);
    EXPECT_GT(changed, 50u);
}
#endif
#ifdef GAMELL_ENABLE_3D
TEST(Hybrid, AlphaAndDepth) {
    auto asset = std::make_shared<model3d::Resource>(*model3d::load("Assets/Models/crate.glb"));
    asset->parts.resize(1);
    auto &m = asset->meshes.front().material;
    m.image = -1;
    m.color = {1, 0, 0, .5};
    m.blend = true;
    model3d::Pose pose(asset);
    model3d::Renderer renderer;
    sf::RenderTexture target;
    ASSERT_TRUE(target.create(128, 128));
    target.clear(sf::Color::Blue);
    ASSERT_TRUE(renderer.draw(target, {64, 80}, {}, {{pose}}));
    target.display();
    auto color = target.getTexture().copyToImage().getPixel(64, 68);
    EXPECT_NEAR(color.r, 128, 2);
    EXPECT_NEAR(color.b, 128, 2);
    auto back = std::make_shared<model3d::Resource>(*asset);
    auto &dark = back->meshes.front().material;
    dark.blend = false;
    dark.color = {0, 1, 0, 1};
    model3d::Pose rear(back);
    auto front = std::make_shared<model3d::Resource>(*asset);
    auto &red = front->meshes.front().material;
    red.blend = false;
    model3d::Pose nearPose(front);
    target.clear(sf::Color::Blue);
    ASSERT_TRUE(renderer.draw(target, {64, 80}, {},
                              {{nearPose}, {rear, glm::translate(glm::mat4(1), {0, -.1f, -.2f})}}));
    target.display();
    EXPECT_EQ(target.getTexture().copyToImage().getPixel(64, 68), sf::Color::Red);
}
#endif

#ifdef GAMELL_ENABLE_3D
#include "Model3D/Software.h"
#include "C_Skeleton.h"
TEST(Hybrid, SkeletalIdsAreIndependent) {
    EXPECT_EQ(unsigned(Component::Skeleton), 16u);
    EXPECT_EQ(unsigned(Component::Model3D), 17u);
    SystemManager systems;
    EntityManagerNew entities(&systems);
    systems.SetEntityManager(&entities);
    Bitmask mask;
    for (auto component : {Component::Position, Component::Skeleton, Component::Model3D})
        mask.turnOnBit(unsigned(component));
    const auto actor = entities.AddEntity(mask);
    EXPECT_NE(entities.GetComponent<C_Skeleton>(actor, Component::Skeleton), nullptr);
    EXPECT_NE(entities.GetComponent<C_Model3D>(actor, Component::Model3D), nullptr);
}

TEST(Hybrid, ClaySoftwareBackendWritesAndAnimatesPixels) {
    sf::RenderTexture target;
    ASSERT_TRUE(target.create(160,160));
    model3d::Instance clay(model3d::load("Assets/Models/clay.glb"));
    ASSERT_EQ(clay.asset->clips.size(), 12u);
    ASSERT_GE(clay.asset->find("weapon_socket"), 0);
    model3d::SoftwareRasterizer renderer;
    auto frame = [&] {
        target.clear(sf::Color::Transparent);
        EXPECT_TRUE(renderer.draw(target, {80,110}, {}, {{clay}}, 128));
        target.display();
        return target.getTexture().copyToImage();
    };
    clay.base.play(*clay.asset, clay.asset->clip("walk"), true, 0);
    clay.update(.01f);
    const auto first = frame();
    clay.update(.5f);
    const auto second = frame();
    unsigned pixels = 0, changed = 0;
    for (unsigned y = 0; y < 160; ++y)
        for (unsigned x = 0; x < 160; ++x) {
            pixels += first.getPixel(x,y).a > 0;
            changed += first.getPixel(x,y) != second.getPixel(x,y);
        }
    EXPECT_GT(pixels, 150u);
    EXPECT_GT(changed, 20u);
}
#endif

#ifdef GAMELL_ENABLE_3D
#include "SkeletonManager.h"
#include "S_SkeletonAnimation.h"
#include <set>
#include <cstdlib>

TEST(Hybrid, ThreeRepresentationsChooseOneAndRecover) {
    SkeletonManager rigs;
    TextureManager textures;
    SystemManager systems;
    EntityManagerNew entities(&systems, &textures);
    systems.SetEntityManager(&entities);
    SharedContext context{};
    context.m_skeletonManager = &rigs;
    systems.SetSharedContext(&context);
    const int id = entities.AddEntity("ObserverBone");
    ASSERT_GE(id, 0);
    ASSERT_TRUE(entities.AddComponent(id, Component::Model3D));
    auto *model = entities.GetComponent<C_Model3D>(id, Component::Model3D);
    auto *renderer = systems.GetSystem<S_Renderer>(System::Renderer);
    auto *animation = systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
    auto *skeleton = entities.GetComponent<C_Skeleton>(id, Component::Skeleton);
    entities.GetComponent<C_Position>(id, Component::Position)->SetPosition(128, 144);
    systems.GetSystem<S_SkeletonAnimation>(System::SkeletonAnimation)->Update(.05f);
    ASSERT_TRUE(skeleton->IsActive());
    renderer->Update(0);
    sf::RenderTexture frame;
    ASSERT_TRUE(frame.create(256, 256));
    auto render = [&] {
        frame.clear(sf::Color::Transparent);
        renderer->RenderWorld(frame, frame.getView(), nullptr);
        frame.display();
        auto pixels = frame.getTexture().copyToImage();
        unsigned filled = 0;
        for (unsigned i = 3; i < 256*256*4; i += 4) filled += pixels.getPixelsPtr()[i] > 0;
        EXPECT_GT(filled, 80u) << model->appearance;
    };
    ASSERT_FALSE(model->open(animation->models, "no-such-model.glb"));
    render();
    EXPECT_EQ(model->appearance, "OpenBone");
    ASSERT_TRUE(model->open(animation->models, "clay.glb"));
    animation->Update(.16f);
    render();
    EXPECT_EQ(model->appearance.find("Model3D"), 0u);
    EXPECT_EQ(renderer->visibleModels, 1u);
    model->enabled = false;
    render();
    EXPECT_EQ(model->appearance, "OpenBone");
    skeleton->SetActive(false);
    render();
    EXPECT_EQ(model->appearance, "SpriteSheet");
    EXPECT_EQ(renderer->visibleModels, 0u);
}

TEST(Hybrid, EmptyTransparentModelIsRejected) {
    auto asset = std::make_shared<model3d::Resource>(*model3d::load("Assets/Models/crate.glb"));
    for (auto &mesh : asset->meshes) {
        mesh.material.blend = true;
        mesh.material.color.a = 0;
    }
    sf::RenderTexture frame;
    ASSERT_TRUE(frame.create(128,128));
    model3d::Renderer renderer;
    model3d::Pose pose(asset);
    EXPECT_FALSE(renderer.draw(frame, {64,72}, {}, {{pose}}));
    EXPECT_FALSE(renderer.lastError().empty());
}

TEST(Hybrid, TwelveClipsMoveDistinctGeometry) {
    sf::RenderTexture frame, grid;
    ASSERT_TRUE(frame.create(240,240));
    ASSERT_TRUE(grid.create(960,720));
    grid.clear(sf::Color(17,21,30));
    sf::Font font;
    ASSERT_TRUE(font.loadFromFile("Assets/Fonts/ARIAL.TTF"));
    model3d::Renderer renderer;
    model3d::Manager manager;
    C_Model3D actor;
    ASSERT_TRUE(actor.open(manager, "clay.glb"));
    actor.weapons["WeaponDefault"] = "pistol.glb";
    actor.equip(manager, "WeaponDefault");
    auto &a = *actor.pose;
    a.yaw = .72f;
    actor.style.scale = 84;
    actor.style.resolution = 256;
    std::set<std::string> frames;
    unsigned tile = 0;
    for (auto clip : {"idle","walk","run","crouch","crouch_walk","aim","shoot","reload",
                      "melee","hurt","death","interact"}) {
        SCOPED_TRACE(clip);
        const int id = actor.clip(clip);
        ASSERT_GE(id, 0);
        auto sample = [&](float k) {
            a.base.play(*a.asset, id, false, 0);
            a.base.time = a.asset->clips[id].duration * k;
            a.update(0);
            frame.clear(sf::Color::Transparent);
            EXPECT_TRUE(renderer.draw(frame, {110,158}, actor.style, actor.draws()));
            frame.display();
            const auto image = frame.getTexture().copyToImage();
            return std::string(reinterpret_cast<const char *>(image.getPixelsPtr()), 240*240*4);
        };
        auto first = sample(.02f);
        auto second = sample(.5f);
        EXPECT_TRUE(first != second);
        EXPECT_TRUE(frames.insert(second).second);
        const float x = 240.f*(tile%4), y = 240.f*(tile/4);
        sf::Sprite sprite(frame.getTexture());
        sprite.setPosition(x,y);
        grid.draw(sprite);
        sf::Text label(clip,font,18);
        label.setPosition(x+18,y+208);
        grid.draw(label);
        ++tile;
    }
    grid.display();
    if (const char *file = std::getenv("GAMELL_POSE_GRID"))
        EXPECT_TRUE(grid.getTexture().copyToImage().saveToFile(file));
}

TEST(Hybrid, ClayAimFullCircleWithMovingLegs) {
    model3d::Manager manager;
    C_Model3D c;
    ASSERT_TRUE(c.open(manager, "clay.glb"));
    c.weapons["gun"] = "pistol.glb";
    c.equip(manager, "gun");
    auto &a = *c.pose;
    a.setMask(c.node("spine"));
    ASSERT_GE(c.node("thigh_L"), 0);
    EXPECT_FALSE(a.mask[c.node("thigh_L")]);
    EXPECT_TRUE(a.mask[c.node("hand_R")]);
    a.base.play(*a.asset, c.clip("walk"), true, 0);
    a.upper.play(*a.asset, c.clip("aim"), true, 0);
    for (int i = 0; i < 36; ++i) {
        float angle = glm::radians(i*10.f);
        sf::Vector2f dir(std::cos(angle),std::sin(angle));
        a.face({60.f,0.f},dir,c.style.pitch);
        a.update(.1f);
        sf::Vector2f hand, muzzle;
        ASSERT_TRUE(c.point("weapon_socket",hand));
        ASSERT_TRUE(c.point("muzzle",muzzle));
        auto barrel = muzzle-hand;
        EXPECT_GT(barrel.x*dir.x + barrel.y*dir.y, 8.f);
        EXPECT_NEAR(barrel.x*dir.y-barrel.y*dir.x, 0, .35f);
        EXPECT_LE(std::abs(a.twist),1.25f);
    }
    a.upper.play(*a.asset, -1, false, .08f);
    a.update(.12f);
    EXPECT_FLOAT_EQ(a.weight,0.f);
}
#endif
