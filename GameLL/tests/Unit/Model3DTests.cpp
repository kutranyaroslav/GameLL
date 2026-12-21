#ifdef GAMELL_ENABLE_3D
#include <gtest/gtest.h>
#include "Model3D/Model.h"
using namespace model3d;
TEST(Model3D, Import) {
    for (auto file : {"crate.glb", "crate.gltf"}) {
        auto a = load(std::string("Assets/Models/") + file);
        ASSERT_EQ(a->parts.size(), 3u);
        EXPECT_EQ(a->meshes[0].vertices.size(), 24u);
        EXPECT_EQ(a->meshes[0].indices.size(), 36u);
        EXPECT_EQ(a->meshes[0].vertices[1].uv.x, 1.f);
        EXPECT_EQ(a->images.at(0).getSize().x, 4u);
        EXPECT_EQ(a->meshes[0].material.image, 0);
    }
}
TEST(Model3D, Invalid) {
    EXPECT_THROW(load("CMakeLists.txt"), std::runtime_error);
    EXPECT_THROW(load("bad.glb"), std::runtime_error);
}
TEST(Model3D, MissingTexture) {
    auto a = load("Assets/Models/missing.gltf");
    EXPECT_EQ(a->warnings.size(), 1u);
    EXPECT_EQ(a->images[0].getPixel(0, 0), sf::Color::Magenta);
}
TEST(Model3D, Hierarchy) {
    auto a = load("Assets/Models/agent.glb");
    EXPECT_EQ(a->nodes.at(a->find("spine")).parent, a->find("pelvis"));
    EXPECT_EQ(a->find("?"), -1);
    EXPECT_EQ(a->clips.size(), 10u);
    EXPECT_TRUE(a->skins.empty());
}
TEST(Model3D, Skin) {
    auto a = load("Assets/Models/skin.glb");
    EXPECT_EQ(a->skins.at(0).inverseBind.at(1)[3].y, -.5f);
    EXPECT_EQ(a->parts[0].skin, 0);
}
#endif
#ifdef GAMELL_ENABLE_3D
#include "Model3D/Animation.h"
TEST(Model3D, BindAndParent) {
    auto r = load("Assets/Models/skin.glb");
    Instance a(r);
    auto j = r->find("joint");
    EXPECT_FLOAT_EQ((a.global[j] * r->skins[0].inverseBind[1])[3].y, 0);
    a.local[0].translation.x = 3;
    a.matrices();
    EXPECT_FLOAT_EQ(a.global[j][3].x, 3);
    a.base.play(*r, 0, false, 0);
    a.update(.5);
    EXPECT_NEAR(a.global[j][1].z, std::sin(1.4f), 1e-5);
}
TEST(Model3D, QuaternionAndCurves) {
    Track t{0, Path::Rotation, Mode::Linear, {0, 1}, {{0, 0, 0, 1}, {0, 1, 0, 0}}};
    EXPECT_NEAR(sample(t, .5).y, .7071068, 1e-5);
    t.mode = Mode::Step;
    EXPECT_EQ(sample(t, .8).y, 0);
    t.mode = Mode::Cubic;
    t.path = Path::Translation;
    t.values = {vec4(0), vec4(0), vec4(0), vec4(0), vec4(1), vec4(0)};
    EXPECT_FLOAT_EQ(sample(t, .5).x, .5);
}
TEST(Model3D, LoopAndBlend) {
    auto r = load("Assets/Models/agent.glb");
    Instance a(r), b(r);
    a.base.play(*r, r->clip("walk"), true, 0);
    a.speed = 2;
    a.update(.625);
    EXPECT_FLOAT_EQ(a.base.time, .25);
    EXPECT_EQ(b.base.time, 0);
    int thigh = r->find("thigh_l");
    a.update(.125);
    float angle = glm::angle(a.local[thigh].rotation);
    a.base.play(*r, r->clip("idle"), true, .4);
    a.update(.1);
    EXPECT_NEAR(glm::angle(a.local[thigh].rotation), angle * .5, 1e-5);
    a.paused = true;
    a.update(1);
    EXPECT_FLOAT_EQ(a.base.time, .2);
    a.paused = false;
    a.base.play(*r, r->clip("death"), false, 0);
    a.update(4);
    EXPECT_EQ(a.base.time, 1);
}
#endif
#ifdef GAMELL_ENABLE_3D
TEST(Model3D, AimAndMask) {
    auto r = load("Assets/Models/agent.glb");
    Instance a(r);
    a.setMask(r->find("spine"));
    EXPECT_FALSE(a.mask[r->find("thigh_l")]);
    EXPECT_TRUE(a.mask[r->find("weapon_socket")]);
    Style s;
    for (int k = 0; k < 32; ++k) {
        float angle = k * glm::radians(11.25f);
        sf::Vector2f aim(std::cos(angle), std::sin(angle));
        a.face({30, 0}, aim, s.pitch);
        auto dir = s.project({std::sin(a.yaw + a.twist), 0, std::cos(a.yaw + a.twist)});
        EXPECT_NEAR(dir.x * aim.y - dir.y * aim.x, 0, 1e-4);
        EXPECT_GT(dir.x * aim.x + dir.y * aim.y, 0);
    }
    a.recoil = .2f;
    a.update(.1f);
    EXPECT_LT(a.recoil, .05);
}
#endif
#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
TEST(Model3D, AliasAndAttachment) {
    model3d::Manager manager;
    C_Model3D c;
    std::stringstream settings("agent.glb 30 3 6 0 bone.grip=hand_r clip.stand=idle");
    c.ReadIn(settings);
    ASSERT_TRUE(c.open(manager, c.file));
    ASSERT_EQ(c.node("grip"), c.node("hand_r"));
    ASSERT_EQ(c.clip("stand"), c.clip("idle"));
    sf::Vector2f a, b;
    ASSERT_TRUE(c.point("grip", a));
    ASSERT_TRUE(c.point("hand_r", b));
    EXPECT_EQ(a, b);
    ASSERT_TRUE(c.point("root", a));
    EXPECT_EQ(a, sf::Vector2f(3, 6));
    ASSERT_FALSE(c.open(manager, "invalid_file.glb"));
    EXPECT_EQ(c.file, "agent.glb");
}
#endif
#ifdef GAMELL_ENABLE_3D
TEST(Model3D, BlockbenchExporter) {
    auto r = load("Assets/Models/exporter.glb");
    ASSERT_EQ(r->parts.size(), 1u);
    EXPECT_EQ(r->meshes.at(0).indices.size(), 36u);
    EXPECT_EQ(r->images.at(0).getSize().y, 4u);
    ASSERT_EQ(r->clips.at(0).name, "idle");
    ASSERT_EQ(r->nodes.at(1).parent, 2);
    Instance a(r);
    a.base.play(*r, 0, true, 0);
    a.update(.5);
    EXPECT_NEAR(a.global[0][3].x, -.375f * std::sin(.8f), 1.e-5);
}
#endif
