#include <gtest/gtest.h>
#include "Map.h"
#include "S_Lighting.h"
#include "C_Position.h"
#include "C_Interactable.h"
#include "SystemManager.h"
#include "lighting/Lighting.h"
#include <cstdlib>

namespace {
class ShadowLayers : public testing::Test {
protected:
    SharedContext context;
    SystemManager systems;
    EntityManagerNew entities{&systems};
    TileInfo top{&context}, front{&context};
    Map map{&context};
    Lighting::Pipeline pipeline;
    const std::vector<Lighting::Light> lamps{{1,{20,48},150}};
    void SetUp() override {
        systems.SetEntityManager(&entities);
        context.m_entityManager = &entities;
        context.m_systemManager = &systems;
        systems.SetSharedContext(&context);
    }
    void Build() { pipeline.Build(map.ShadowField(),lamps,{0,0,160,100}); }
};

TEST_F(ShadowLayers, DoorMessagesMoveAndRemoveTheLiveBlocker) {
    auto *lighting = systems.GetSystem<S_Lighting>(System::Lighting);
    ASSERT_NE(lighting,nullptr);
    Bitmask mask;
    for (auto component : {Component::Position, Component::State, Component::Interactable}) {
        mask.turnOnBit(static_cast<unsigned>(component));
    }
    const auto id = entities.AddEntity(mask);
    auto *actor = entities.GetComponent<C_Interactable>(id,Component::Interactable);
    auto *pos = entities.GetComponent<C_Position>(id,Component::Position);
    ASSERT_NE(actor,nullptr);
    ASSERT_NE(pos,nullptr);
    std::stringstream door("1 0 0 3 Shadow rect -4 -16 8 32 0");
    actor->ReadIn(door);
    pos->SetPosition(70,48);
    auto &field = map.ShadowField();
    auto refresh = [&] { lighting->CollectOccluders(field); Build(); };
    refresh();
    ASSERT_EQ(field.Dynamic().size(),1u);
    EXPECT_EQ(field.Dynamic().front().bounds,sf::FloatRect(66,32,8,32));
    refresh();
    EXPECT_EQ(pipeline.Counters().hits,1u);
    Message completed((MessageType)EntityMessage::Interaction_Completed);
    completed.m_receiver = id;
    for (int open : {1,0}) {
        completed.m_int = open;
        systems.GetMessageHandler()->Dispatch(completed);
        refresh();
        EXPECT_EQ(field.Dynamic().empty(),open != 0);
        EXPECT_EQ(pipeline.Counters().invalidations,1u);
    }
    pos->SetPosition(100,48);
    refresh();
    ASSERT_EQ(field.Dynamic().size(),1u);
    EXPECT_FLOAT_EQ(field.Dynamic().front().bounds.left,96);
    EXPECT_EQ(pipeline.Counters().invalidations,1u);
    ASSERT_TRUE(entities.RemoveEntity(id));
    refresh();
    EXPECT_TRUE(field.Dynamic().empty());
    EXPECT_EQ(pipeline.Counters().invalidations,1u);
}

TEST_F(ShadowLayers, MovingSamePlacementBetweenLayersPreservesVisibility) {
    top.m_solid = true;
    map.PlaceTile(2,1,3,&top);
    Build();
    const auto first = map.ShadowField().Static();
    ASSERT_EQ(first.size(),1u);
    EXPECT_EQ(first[0].bounds,sf::FloatRect(64,32,32,32));
    map.RemoveTile(2,1,3);
    map.PlaceTile(2,1,4,&top);
    Build();
    EXPECT_EQ(first,map.ShadowField().Static());
    EXPECT_EQ(pipeline.Counters().hits,1u);
    map.PlaceTile(2,1,3,&top);
    Build();
    EXPECT_EQ(first,map.ShadowField().Static());
}

TEST_F(ShadowLayers, TwoPartDeskHasOneIndependentFootprint) {
    top.m_solid = true;
    top.m_shadow.Parse("Shadow off");
    front.m_shadow.Parse("Shadow off");
    map.PlaceTile(2,1,3,&top);
    map.PlaceTile(2,2,4,&front);
    map.SetShadowObject("desk",{{{62,48,36,32}}});
    Build();
    const auto &shapes = map.ShadowField().Static();
    ASSERT_EQ(shapes.size(),1u);
    EXPECT_EQ(shapes[0].bounds,sf::FloatRect(62,48,36,32));
    map.SetShadowObject("desk",{{{62,40,36,50}}});
    Build();
    EXPECT_EQ(pipeline.Counters().invalidations,1u);
    EXPECT_EQ(map.GetTile(2,1,3)->m_properties,&top);
    EXPECT_EQ(map.GetTile(2,2,4)->m_properties,&front);
    map.SetShadowObject("desk",{});
    Build();
    EXPECT_TRUE(map.ShadowField().Static().empty());
}

TEST_F(ShadowLayers, SolidGlassAndIntangibleBlocker) {
    top.m_solid = true;
    top.m_shadow.Parse("Shadow off");
    front.m_shadow.Parse("Shadow rect 4 3 9 10 0");
    map.PlaceTile(1,1,3,&top);
    map.PlaceTile(1,1,4,&front);
    sf::FloatRect bounds;
    ASSERT_TRUE(map.SolidTileBounds(1,1,bounds));
    EXPECT_EQ(bounds,sf::FloatRect(0,0,32,32));
    ASSERT_EQ(map.ShadowField().Static().size(),1u);
    EXPECT_EQ(map.ShadowField().Static()[0].bounds,sf::FloatRect(36,35,9,10));
    map.RemoveTile(1,1,3);
    EXPECT_FALSE(map.SolidTileBounds(1,1,bounds));
    EXPECT_EQ(map.ShadowField().Static().size(),1u);
    map.RemoveTile(1,1,4);
    EXPECT_TRUE(map.ShadowField().Static().empty());
}

TEST_F(ShadowLayers, EditLegacySolidAndPartialBounds) {
    map.PlaceTile(1,1,2,&top);
    Build();
    EXPECT_TRUE(map.ShadowField().Static().empty());
    top.m_solid = true;
    top.m_collisionBounds = {5,6,7,9};
    top.m_hasCustomCollisionBounds = true;
    map.InvalidateShadows();
    Build();
    ASSERT_EQ(map.ShadowField().Static().size(),1u);
    EXPECT_EQ(map.ShadowField().Static()[0].bounds,sf::FloatRect(37,38,7,9));
    EXPECT_EQ(pipeline.Counters().invalidations,1u);
}

TEST_F(ShadowLayers, TableFrontOccludesFeetOnlyWhenDrawnAfterCharacter) {
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) { GTEST_SKIP(); }
#endif
    sf::RenderTexture target;
    if (!target.create(128,128)) { GTEST_SKIP(); }
    sf::Image image;
    image.create(32,32,sf::Color::Red);
    sf::Texture wood;
    ASSERT_TRUE(wood.loadFromImage(image));
    top.m_sprite.setTexture(wood,true);
    front.m_sprite.setTexture(wood,true);
    map.PlaceTile(2,1,3,&top);
    map.PlaceTile(2,2,4,&front);
    sf::RectangleShape actor({10,32});
    actor.setFillColor(sf::Color::Green);
    actor.setPosition(73,40);
    auto draw = [&](unsigned actorLayer) {
        target.clear();
        for (unsigned layer=0; layer < Sheet::Num_Layers; ++layer) {
            map.Draw(target,target.getView(),layer);
            if (actorLayer == layer) { target.draw(actor); }
        }
        target.display();
        return target.getTexture().copyToImage();
    };
    const auto behind = draw(3);
    EXPECT_EQ(behind.getPixel(75,45),sf::Color::Green);
    EXPECT_EQ(behind.getPixel(75,70),sf::Color::Red);
    EXPECT_EQ(draw(4).getPixel(75,70),sf::Color::Green);
}
}
