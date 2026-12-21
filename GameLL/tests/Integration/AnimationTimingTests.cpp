#include <gtest/gtest.h>
#include "SimulationTime.h"
#include "S_SheetAnimation.h"
#include "EntityManagerNew.h"
#include "StateManager.h"
#include "EventManager.h"
#include "SystemManager.h"
#include <cstdlib>

namespace {
struct FrameLog : Observer {
    std::vector<int> frames;
    void Notify(const Message &msg) override { frames.push_back(msg.m_int); }
};
}

TEST(AnimationIntegration, GameSubstepsRealSheetAndMessagesAgreeAtAllRates) {
#if defined(__linux__)
    if (!std::getenv("DISPLAY")) { GTEST_SKIP() << "SFML needs an X display"; }
#endif
    SharedContext context{};
    EventManager events;
    TextureManager textures;
    JobSystem pool(2);
    textures.Prefetch({"FacilityOperativeIdle","FacilityOperativeRun","FacilityOperativeIdle"},&pool);
    ASSERT_TRUE(textures.RequireResource("FacilityOperativeRun"));
    {
        const auto actual = textures.GetResource("FacilityOperativeRun")->copyToImage();
        sf::Image reference;
        ASSERT_TRUE(reference.loadFromFile(Utils::GetWorkingDirectory()+textures.GetPath("FacilityOperativeRun")));
        ASSERT_EQ(actual.getSize(),reference.getSize());
        const auto n = std::size_t(actual.getSize().x)*actual.getSize().y*4;
        EXPECT_TRUE(std::equal(actual.getPixelsPtr(),actual.getPixelsPtr()+n,reference.getPixelsPtr()));
    }
    textures.ReleaseResource("FacilityOperativeRun");
    FrameLog log;
    SystemManager systems;
    EntityManagerNew entities(&systems,&textures,nullptr);
    context.m_eventManager = &events;
    context.m_textureManager = &textures;
    context.m_systemManager = &systems;
    context.m_entityManager = &entities;
    systems.SetSharedContext(&context);
    systems.SetEntityManager(&entities);
    Bitmask mask;
    mask.turnOnBit(unsigned(Component::SpriteSheet));
    mask.turnOnBit(unsigned(Component::State));
    const auto id = entities.AddEntity(mask);
    auto *sprite = entities.GetComponent<C_SpriteSheet>(id,Component::SpriteSheet);
    ASSERT_NE(sprite,nullptr);
    sprite->Create(&textures,"Operative");
    auto *sheet = sprite->GetSpriteSheet();
    ASSERT_NE(sheet,nullptr);
    systems.GetMessageHandler()->Subscribe(EntityMessage::Frame_Change,&log);
    auto renderFrame = [&](int us) {
        SimulationTime::Advance(sf::microseconds(us),[&](sf::Time dt) { systems.Update(dt.asSeconds()); });
    };
    renderFrame(0);
    std::vector<int> expected;
    for (int i = 1; i <= 40; ++i) { expected.push_back(i%10); } // 4 x 650 ms
    for (int fps : {15,30,60,120,144,240,0}) {
        SCOPED_TRACE(fps);
        ASSERT_TRUE(sheet->SetStateAnimation(EntityState::Run,"Run",true,true));
        log.frames.clear();
        int elapsed = 0;
        const int jitter[] = {1000,8000,16000,220000,17333,75000};
        for (int n = 1; elapsed < 2600000; ++n) {
            const int next = std::min(2600000, fps ? n*1000000/fps : elapsed+jitter[n%6]);
            sheet->SetSpriteDir(Direction(n%8));
            renderFrame(next-elapsed);
            elapsed = next;
        }
        EXPECT_EQ(log.frames,expected);
        EXPECT_EQ(sheet->GetCurrentAnim()->GetCurrentFrame(),0u);
        sheet->GetCurrentAnim()->Pause();
        renderFrame(230000);
        sheet->GetCurrentAnim()->Play();
        renderFrame(65000);
        EXPECT_EQ(log.frames.size(),41u);
        EXPECT_EQ(sheet->GetCurrentAnim()->GetCurrentFrame(),1u);
        ASSERT_TRUE(sheet->SetStateAnimation(EntityState::Attack_Gun,"Attack_Gun",true,false));
        log.frames.clear();
        int remaining = 239999;
        while (remaining > 0) {
            const int step = std::min(remaining, fps ? 1000000/fps : 210000);
            renderFrame(step);
            remaining -= step;
        }
        EXPECT_TRUE(sheet->GetCurrentAnim()->IsPlaying());
        renderFrame(1);
        EXPECT_EQ(log.frames,(std::vector<int>{1,2,3,4,5}));
        EXPECT_EQ(sheet->GetCurrentAnim()->GetName(),"Idle");
    }
    ASSERT_TRUE(sheet->SetStateAnimation(EntityState::Attack_Gun,"Attack_Gun",true,false));
    log.frames.clear();
    systems.GetSystem<S_SheetAnimation>(System::SheetAnimation)->Update(.24f);
    EXPECT_EQ(log.frames,(std::vector<int>{1,2,3,4,5}));
}


TEST(SpriteAtlas, PreservesPickupPixelsAndLayerOrder) {
#if defined(__linux__)
    if (!std::getenv("DISPLAY")) { GTEST_SKIP() << "SFML needs an X display"; }
#endif
    TextureManager textures;
    SpriteSheet a(&textures), b(&textures);
    ASSERT_TRUE(a.LoadSheet("Assets/SpriteSheets/PickupAmmo9mm.sheet"));
    ASSERT_TRUE(b.LoadSheet("Assets/SpriteSheets/PickupGrenade.sheet"));
    sf::RenderTexture reference, target;
    ASSERT_TRUE(reference.create(128,128));
    ASSERT_TRUE(target.create(128,128));
    reference.clear();
    target.clear();
    a.SetSpritePos({61,60});
    b.SetSpritePos({66,63});
    std::vector<sf::Vertex> triangles;
    const sf::Texture *atlas = nullptr;
    for (auto *sheet : {&a,&b,&a}) {
        sf::Vector2f offset;
        const auto *tex = sheet->PackedTexture(offset);
        ASSERT_NE(tex,nullptr);
        if (atlas) { ASSERT_EQ(tex,atlas); }
        atlas = tex;
        reference.draw(*sheet->GetSprite());
        sheet->AppendLayer(triangles,3,3,true,offset);
    }
    target.draw(triangles.data(),triangles.size(),sf::Triangles,sf::RenderStates(atlas));
    target.display();
    reference.display();
    const auto x = reference.getTexture().copyToImage(), y = target.getTexture().copyToImage();
    EXPECT_TRUE(std::equal(x.getPixelsPtr(),x.getPixelsPtr()+128*128*4,y.getPixelsPtr()));
}
