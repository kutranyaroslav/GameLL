#include <gtest/gtest.h>
#include "JobSystem.h"
#include "SimulationTime.h"
#include "lighting/Lighting.h"
#include "Anim_Directional.h"
#include "SpriteSheet.h"
#include <stdexcept>

TEST(JobSystemTest, NestedAndSerialRangesCompleteExactlyOnce) {
    for (unsigned workers : {0u, 2u, 4u}) {
        JobSystem pool(workers);
        std::vector<unsigned> results(307);
        pool.ParallelFor(results.size(), 8, [&](auto first, auto last) {
            pool.ParallelFor(last-first, 3, [&](auto a, auto b) {
                for (auto i = a; i < b; ++i) { ++results[first+i]; }
            });
        });
        EXPECT_EQ(results, std::vector<unsigned>(307, 1));
        EXPECT_EQ(pool.Sample().pending, 0u);
    }
}

TEST(JobSystemTest, DrainsFailuresSealsGroupsAndJoinsOnShutdown) {
    for (unsigned workers : {0u, 2u}) {
        std::atomic<int> completed{0};
        JobSystem pool(workers);
        JobSystem::Group group, finish;
        auto lifetime = std::make_shared<int>(1);
        std::weak_ptr<int> check = lifetime;
        pool.Submit(group, [lifetime] { throw std::runtime_error("expected"); });
        lifetime.reset();
        pool.Submit(group, [&] { ++completed; });
        EXPECT_THROW(pool.Wait(group), std::runtime_error);
        EXPECT_TRUE(check.expired());
        EXPECT_EQ(completed.load(), 1);
        EXPECT_THROW(pool.Submit(group, [] {}), std::logic_error);
        for (int i = 0; i < 128; ++i) { pool.Submit(finish, [&] { ++completed; }); }
        pool.Shutdown();
        pool.Shutdown();
        EXPECT_EQ(completed.load(), 129);
        EXPECT_THROW(pool.Submit(finish, [] {}), std::logic_error);
    }
}

TEST(JobSystemTest, ParallelShadowGeometryMatchesSerialInSubmissionOrder) {
    using namespace Lighting;
    Field field;
    field.ReplaceStatic({{{120,40,32,90}}, {{200,60,30,30},.45f,18}});
    JobSystem pool(4);
    Pipeline serial, parallel;
    std::vector<Light> lights;
    for (unsigned i = 1; i <= 96; ++i) {
        lights.push_back({i%5 ? Id(i) : Id(0),{float(i*13%280),80},145,sf::Color::White,
                          0,i%3 ? Tau : .9f,true,bool(i%2)});
    }
    for (int pass = 0; pass < 3; ++pass) {
        for (auto &light : lights) { if (light.moving) { light.centre.x += 3; } }
        if (pass == 2) { field.ReplaceDynamic({{{100,50,12,70}}}); }
        serial.Build(field,lights,{0,0,320,240});
        parallel.Build(field,lights,{0,0,320,240},true,&pool);
        ASSERT_GT(pool.Sample().jobs, 0u);
        ASSERT_EQ(serial.Batches().size(), parallel.Batches().size());
        for (std::size_t n = 0; n < serial.Batches().size(); ++n) {
            const auto &a = serial.Batches()[n], &b = parallel.Batches()[n];
            EXPECT_EQ(a.arc,b.arc);
            ASSERT_EQ(a.triangles.size(),b.triangles.size());
            for (std::size_t i = 0; i < a.triangles.size(); ++i) {
                ASSERT_EQ(a.triangles[i].position,b.triangles[i].position);
                ASSERT_EQ(a.triangles[i].texCoords,b.triangles[i].texCoords);
                ASSERT_EQ(a.triangles[i].color,b.triangles[i].color);
            }
        }
        field.Acknowledge();
    }
}

TEST(SimulationTimeTest, ConservesMicrosecondsAndBoundsCatchUp) {
    for (auto us : {-1,0,33333,66667,250000,2000000}) {
        sf::Int64 total = 0;
        const int steps = SimulationTime::Advance(sf::microseconds(us), [&](sf::Time dt) {
            EXPECT_LE(dt.asMicroseconds(),16667);
            total += dt.asMicroseconds();
        });
        EXPECT_LE(steps,15);
        EXPECT_EQ(total,std::clamp(us,0,250000));
    }
}

TEST(SpriteTimingTest, ReverseClipZeroBoundActionWindowAndPause) {
    SpriteSheet sheet(nullptr);
    sheet.SetSpriteSize({8,8});
    struct TestClip : Anim_Directional { using Anim_Directional::CropSprite; } clip;
    std::stringstream config("3 1 0 2 3 0 0.04 1 2 0");
    ASSERT_TRUE(config >> clip);
    clip.SetSpriteSheet(&sheet);
    sheet.SetSpriteDir(Direction::Left);
    clip.Reset();
    clip.Play();
    clip.Update(sf::milliseconds(39));
    clip.Pause();
    clip.Update(sf::seconds(3));
    EXPECT_EQ(clip.GetCurrentFrame(),3u);
    clip.Play();
    std::vector<unsigned> frames;
    clip.Advance(sf::milliseconds(120), [&](Frame frame) {
        frames.push_back(frame);
        EXPECT_EQ(clip.IsInAction(), frame != 0);
        return true;
    });
    EXPECT_EQ(frames,(std::vector<unsigned>{2,1,0}));
    EXPECT_TRUE(clip.IsPlaying());
    clip.Update(sf::milliseconds(1));
    EXPECT_FALSE(clip.IsPlaying());
    EXPECT_FALSE(clip.CheckMoved());
    clip.Reset();
    clip.Play();
    clip.Update(sf::milliseconds(80));
    sheet.SetSpriteDir(Direction::Up);
    clip.CropSprite(); // normally invoked by the sheet owning the active clip
    clip.Update(sf::milliseconds(40));
    EXPECT_EQ(clip.GetCurrentFrame(),2u);
    EXPECT_FALSE(clip.IsPlaying());
}

