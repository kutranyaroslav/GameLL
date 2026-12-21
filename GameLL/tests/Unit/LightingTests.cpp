#include <gtest/gtest.h>
#include "lighting/Lighting.h"
#include "C_LightSource.h"
#include "Utilitites.h"
#include <cmath>
#include <cstdlib>

namespace {
using namespace Lighting;
const Rect view{-100,-100,200,200};
const Light lamp{1, {0,0}, 90};

// Sample the actual triangles, not the occluder list. Shared edges count once.
float Transmission(const Pipeline &pipe, Point p) {
    auto cross = [](Point a, Point b) { return a.x*b.y - b.x*a.y; };
    float alpha = 0;
    for (const auto &batch : pipe.Batches()) {
        const auto &v = batch.triangles;
        for (std::size_t i = 0; i < v.size(); i += 3) {
            Point a = v[i].position, b = v[i+1].position, c = v[i+2].position;
            if (std::abs(cross(b-a,c-a)) < 1.e-6f) { continue; }
            const float x = cross(b-a,p-a), y = cross(c-b,p-b), z = cross(a-c,p-c);
            if ((x >= 0 && y >= 0 && z >= 0) || (x <= 0 && y <= 0 && z <= 0)) {
                alpha = std::max(alpha, v[i].color.a / 255.f);
            }
        }
    }
    return alpha;
}

TEST(Lighting, OriginalAndExtendedEntityRows) {
    C_LightSource legacy, extended;
    std::stringstream row("220 255 220 160 1.2");
    legacy.ReadIn(row);
    EXPECT_FLOAT_EQ(legacy.GetRadius(),220);
    EXPECT_EQ(legacy.GetColour(),sf::Color(255,220,160));
    EXPECT_TRUE(legacy.Enabled() && legacy.Shadows());
    EXPECT_FLOAT_EQ(legacy.Arc(),Tau);
    std::stringstream extra("90 100 200 30 0.6 -4 6 1.2 0.7 0 1");
    extended.ReadIn(extra);
    EXPECT_EQ(extended.GetOffset(),Point(-4,6));
    EXPECT_FALSE(extended.Shadows());
    EXPECT_TRUE(extended.Enabled());
    EXPECT_FLOAT_EQ(extended.Angle(),1.2f);
    EXPECT_FLOAT_EQ(extended.Arc(),.7f);
    EXPECT_NE(legacy.Key(),extended.Key());
}

TEST(Lighting, EmptyAndClippedCamera) {
    Pipeline p;
    Field field;
    p.Build(field,{lamp, {2,{170,0},80}, {3,{190,0},80}, {4,{},0}, {5,{},10,sf::Color::Black}},view);
    EXPECT_EQ(p.Counters().visible,2u);
    EXPECT_EQ(p.Batches().size(),1u);
    EXPECT_GT(Transmission(p,{30,7}),.99f);
    EXPECT_EQ(Transmission(p,{0,99}),0);
}

TEST(Lighting, HostWallDoesNotDisableOtherWalls) {
    Pipeline p;
    Field f;
    f.ReplaceStatic({{{-10,-10,20,20}},{{25,-50,20,100}}});
    p.Build(f,{lamp},view);
    EXPECT_GT(Transmission(p,{15,1}),.99f);
    EXPECT_EQ(Transmission(p,{60,1}),0);
    EXPECT_GT(Transmission(p,{-60,1}),.99f);
    p.Build(f,{lamp},view,false);
    EXPECT_GT(Transmission(p,{60,1}),.99f);
}

TEST(Lighting, PartialTileNegativeWorldAndChunkBoundary) {
    Pipeline p;
    Field f;
    f.ReplaceStatic({{{-256,-25,2,20}}});
    p.Build(f,{{1,{-280,-7},90}},{-330,-40,200,80});
    EXPECT_EQ(Transmission(p,{-240,-7}),0);
    EXPECT_GT(Transmission(p,{-240,20}),0);
    std::vector<Shape> result;
    f.Query({-257,-40,80,80},result);
    EXPECT_EQ(result.size(),1u);
}

TEST(Lighting, NeighbouringTilesAreSeamlessButKeepTheOpening) {
    Pipeline p;
    Field f;
    f.ReplaceStatic({{{20,-48,8,24}},{{20,-24,8,24}},{{20,0,8,24}},{{20,40,8,16}}});
    ASSERT_EQ(f.Static().size(),2u);
    EXPECT_EQ(f.Merged(),2u);
    p.Build(f,{lamp},view);
    for (int i = -10; i <= 10; ++i) { EXPECT_EQ(Transmission(p,{50,i*.1f}),0); }
    // y=37 at x=32 still clips the lower wall at x=20. The ray to (32,42)
    // passes the opening at y=26.25 on entry and y=36.75 on exit.
    EXPECT_EQ(Transmission(p,{32,37}),0);
    EXPECT_GT(Transmission(p,{32,42}),0);
}

TEST(Lighting, ShadowMaterialIndependentOfCollision) {
    Material m;
    std::vector<Shape> v;
    ASSERT_TRUE(m.Parse("Material 1 Wood Shadow off"));
    m.Append(v,{},true,{0,0,32,32},1);
    EXPECT_TRUE(v.empty());
    ASSERT_TRUE(m.Parse("Shadow rect 1 4 13 3 0"));
    m.Append(v,{10,9},false,{},2);
    ASSERT_EQ(v.size(),1u);
    EXPECT_EQ(v[0].bounds, Rect(11,13,13,3));
    EXPECT_FALSE(m.Parse("Shadow rect 1 1 5 -2 0"));
}

TEST(Lighting, GlassTransmitsOncePerObjectAndMultipliesAcrossObjects) {
    Pipeline p;
    Field f;
    f.ReplaceStatic({{{10,-18,8,36},.5f,7}, {{14,-15,8,30},.5f,7},
                     {{30,-20,3,40},.5f,8}, {{50,-20,5,40}}});
    p.Build(f,{lamp},view);
    EXPECT_NEAR(Transmission(p,{6,.5f}),1,.005);
    EXPECT_NEAR(Transmission(p,{24,.5f}),.5,.005);
    EXPECT_NEAR(Transmission(p,{40,.5f}),.25,.005);
    EXPECT_EQ(Transmission(p,{75,.5f}),0);
}

TEST(Lighting, TintOnlyReusesGeometryButConeRadiusAndPositionRebuild) {
    Pipeline p;
    Field f;
    Light l = lamp;
    p.Build(f,{l},view);
    l.hot = {80,100,30,200};
    p.Build(f,{l},view);
    EXPECT_EQ(p.Counters().hits,1u);
    EXPECT_EQ(p.Counters().sectors,0u);
    EXPECT_EQ(p.Batches().front().triangles.front().color,l.hot);
    l.arc = .95f;
    p.Build(f,{l},view);
    EXPECT_GT(Transmission(p,{40,1}),0);
    EXPECT_EQ(Transmission(p,{-40,1}),0);
    l.angle = 3.14f;
    p.Build(f,{l},view);
    EXPECT_GT(Transmission(p,{-40,1}),0);
    l.radius = 32;
    p.Build(f,{l},view);
    EXPECT_EQ(Transmission(p,{-40,1}),0);
    l.centre.x += 3;
    p.Build(f,{l},view);
    EXPECT_EQ(p.Counters().rebuilt,1u);
}

TEST(Lighting, DynamicDoorOnlyInvalidatesNearbyCache) {
    Pipeline p;
    Field f;
    const std::vector<Light> lights{lamp,{2,{860,10},70}};
    const Rect camera{-100,-100,1100,200};
    const std::vector<Shape> door{{{20,-20,4,40}}};
    f.ReplaceDynamic(door);
    p.Build(f,lights,camera);
    EXPECT_EQ(Transmission(p,{60,2}),0);
    f.ReplaceDynamic({});
    p.Build(f,lights,camera);
    EXPECT_EQ(p.Counters().invalidations,1u);
    EXPECT_EQ(p.Counters().hits,1u);
    EXPECT_GT(Transmission(p,{60,2}),0);
    f.ReplaceDynamic(door);
    p.Build(f,lights,camera);
    EXPECT_EQ(p.Counters().invalidations,1u);
    EXPECT_EQ(Transmission(p,{60,2}),0);
    f.ReplaceDynamic({{{580,-20,4,40}}});
    p.Build(f,lights,camera);
    EXPECT_GT(Transmission(p,{60,2}),0);
}

TEST(Lighting, RemovalRecyclingAndMapChangeDoNotRetainOldShadows) {
    Pipeline p;
    Field f;
    f.ReplaceStatic({{{15,-30,10,60}}});
    p.Build(f,{lamp},view);
    EXPECT_EQ(Transmission(p,{50,3}),0);
    f.Clear();
    p.Build(f,{lamp},view);
    EXPECT_GT(Transmission(p,{50,3}),0);
    p.Build(f,{},view);
    EXPECT_EQ(p.Counters().cacheBytes,0u);
    p.Build(f,{lamp},view);
    EXPECT_EQ(p.Counters().hits,0u);
    C_LightSource first, second;
    EXPECT_NE(first.Key(), second.Key());
    p.Clear();
    EXPECT_TRUE(p.Batches().empty());
}

TEST(Lighting, TransientsNeverGrowCache) {
    Pipeline p;
    Field f;
    p.Build(f,std::vector<Light>(100,Light{0,{5,2},32}),view);
    EXPECT_EQ(p.Counters().transient,100u);
    EXPECT_EQ(p.Counters().cacheBytes,0u);
    EXPECT_EQ(p.Batches().size(),1u);
}

TEST(Lighting, ConeStaysInWorldSpaceAcrossZoomAndRotation) {
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) { GTEST_SKIP(); }
#endif
    sf::RenderTexture target;
    if (!target.create(240,160)) { GTEST_SKIP(); }
    Renderer renderer;
    renderer.Initialize(Utils::GetWorkingDirectory()+"Assets/Shaders/");
    Field field;
    Pipeline pipeline;
    const Point origin(1000,300);
    pipeline.Build(field,{{1,origin,80,sf::Color(90,40,20),Tau/4,1}}, {880,220,240,160});
    for (float rotation : {0.f, 90.f}) {
        sf::View camera(origin,{120,80});
        camera.setRotation(rotation);
        target.setView(camera);
        target.clear(sf::Color::Black);
        renderer.Draw(target,pipeline);
        target.display();
        const auto image = target.getTexture().copyToImage();
        auto red = [&](Point delta) {
            const auto pixel = target.mapCoordsToPixel(origin+delta);
            return image.getPixel(pixel.x,pixel.y).r;
        };
        EXPECT_NEAR(red({0,30}),112,5);
        EXPECT_GT(red({0,30}),red({12,30}));
        EXPECT_GT(red({12,30}),red({20,30}));
        EXPECT_EQ(red({20,30}),0);
        EXPECT_EQ(red({0,-30}),0);
    }
}

TEST(Lighting, OffscreenShaderAndFixedFunctionAgreeOnOcclusionAndFalloff) {
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) { GTEST_SKIP(); }
#endif
    sf::RenderTexture target;
    if (!target.create(160,160)) { GTEST_SKIP(); }
    Renderer renderer;
    const bool shader = renderer.Initialize(Utils::GetWorkingDirectory()+"Assets/Shaders/");
    if (sf::Shader::isAvailable()) { ASSERT_TRUE(shader); }
    Field f;
    f.ReplaceStatic({{{45,-25,4,50},0,1},{{-40,-60,2,120},.5f,2}});
    Pipeline p;
    p.Build(f,{{1,{},80,sf::Color(110,40,20)}},view);
    target.setView(sf::View({0,0},{160,160}));
    for (bool cpu : {false,true}) {
        target.clear(sf::Color::Black);
        renderer.Draw(target,p,cpu);
        target.display();
        const auto image = target.getTexture().copyToImage();
        EXPECT_NEAR(image.getPixel(80,80).r,218,6);
        EXPECT_NEAR(image.getPixel(80,120).r,109,6);
        EXPECT_LE(image.getPixel(145,80).r,2);
        EXPECT_NEAR(image.getPixel(20,80).r,28,5);
    }
}
}
