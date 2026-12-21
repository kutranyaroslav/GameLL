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
    SystemManager systems;
    EntityManagerNew entities(&systems);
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
    ASSERT_TRUE(entities.AddComponent(actor, Component::State));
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
