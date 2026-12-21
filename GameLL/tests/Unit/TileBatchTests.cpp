#include <gtest/gtest.h>

#include "TileBatch.h"

#include <cstdlib>

namespace {
    // SFML aborts the process if it cannot open a display, so check first.
    bool HasDisplay() {
#if defined(_WIN32) || defined(__APPLE__)
        return true;
#else
        return std::getenv("DISPLAY") || std::getenv("WAYLAND_DISPLAY");
#endif
    }

    sf::Texture MakePatternTexture(unsigned int i_seed) {
        sf::Image image;
        image.create(64, 64);
        for (unsigned int y = 0; y < 64; ++y) {
            for (unsigned int x = 0; x < 64; ++x) {
                image.setPixel(x, y, sf::Color((x * 4 + i_seed * 37) % 256, (y * 4 + i_seed * 91) % 256,
                                               ((x ^ y) * 8 + i_seed * 13) % 256));
            }
        }
        sf::Texture texture;
        texture.loadFromImage(image);
        return texture;
    }

    bool MakeTarget(sf::RenderTexture &o_target) {
        return o_target.create(256, 256);
    }
}

// Batched tiles must look exactly like tiles drawn one by one.
TEST(TileBatch, MatchesDrawingEachSprite) {
    // Any SFML graphics object creates the shared OpenGL context, so check first.
    if (!HasDisplay()) { GTEST_SKIP() << "No display"; }
    sf::RenderTexture individual, batched;
    if (!MakeTarget(individual) || !MakeTarget(batched)) { GTEST_SKIP() << "No OpenGL context (no display)"; }
    const sf::Texture first = MakePatternTexture(1), second = MakePatternTexture(2);

    std::vector<sf::Sprite> tiles;
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            sf::Sprite tile((x + y) % 3 == 0 ? second : first, sf::IntRect((x % 2) * 32, (y % 2) * 32, 32, 32));
            tile.setPosition(x * 32.f, y * 32.f);
            if (x == 3 && y == 5) { tile.setColor(sf::Color(255, 128, 64, 200)); }
            tiles.push_back(tile);
        }
    }

    individual.clear(sf::Color::Black);
    for (const sf::Sprite &tile: tiles) { individual.draw(tile); }
    individual.display();

    TileBatch batch;
    batched.clear(sf::Color::Black);
    for (const sf::Sprite &tile: tiles) { batch.Add(tile); }
    batch.Draw(batched);
    batched.display();

    EXPECT_EQ(batch.GetLastDrawCalls(), 2u);
    const sf::Image a = individual.getTexture().copyToImage(), b = batched.getTexture().copyToImage();
    ASSERT_EQ(a.getSize(), b.getSize());
    unsigned int differing = 0;
    for (unsigned int y = 0; y < a.getSize().y; ++y) {
        for (unsigned int x = 0; x < a.getSize().x; ++x) {
            if (a.getPixel(x, y) != b.getPixel(x, y)) { ++differing; }
        }
    }
    EXPECT_EQ(differing, 0u);
}

TEST(TileBatch, ReusesStorageAcrossFrames) {
    if (!HasDisplay()) { GTEST_SKIP() << "No display"; }
    sf::RenderTexture target;
    if (!MakeTarget(target)) { GTEST_SKIP() << "No OpenGL context (no display)"; }
    const sf::Texture texture = MakePatternTexture(3);
    TileBatch batch;
    for (int frame = 0; frame < 3; ++frame) {
        for (int i = 0; i < 10; ++i) {
            sf::Sprite tile(texture, sf::IntRect(0, 0, 32, 32));
            tile.setPosition(i * 32.f, 0.f);
            batch.Add(tile);
        }
        batch.Draw(target);
        EXPECT_EQ(batch.GetLastDrawCalls(), 1u);
    }
    batch.Draw(target); // nothing added: nothing drawn
    EXPECT_EQ(batch.GetLastDrawCalls(), 0u);
}

TEST(TileBatch, IgnoresSpritesWithoutTexture) {
    if (!HasDisplay()) { GTEST_SKIP() << "No display"; }
    sf::RenderTexture target;
    if (!MakeTarget(target)) { GTEST_SKIP() << "No OpenGL context (no display)"; }
    TileBatch batch;
    batch.Add(sf::Sprite());
    batch.Draw(target);
    EXPECT_EQ(batch.GetLastDrawCalls(), 0u);
}

TEST(TileBatch, PersistentGeometrySurvivesReuseAndShrinksAfterEdits) {
    if (!HasDisplay()) { GTEST_SKIP() << "No display"; }
    sf::RenderTexture target, reference;
    if (!MakeTarget(target) || !MakeTarget(reference)) { GTEST_SKIP() << "No GL context"; }
    const auto texture = MakePatternTexture(9);
    TileBatch cache;
    for (const int count : {64,32,1,25}) {
        cache.Clear();
        TileBatch block;
        reference.clear();
        for (int i=0; i<count; ++i) {
            sf::Sprite sprite(texture, {0,0,32,32});
            sprite.setPosition(float(i%8*32),float(i/8*32));
            reference.draw(sprite);
            block.Add(sprite);
        }
        reference.display();
        cache.Append(block);
        const auto expected = reference.getTexture().copyToImage();
        for (int repeat=0; repeat<2; ++repeat) {
            target.clear();
            cache.DrawCached(target);
            target.display();
            ASSERT_EQ(cache.GetLastDrawCalls(), 1u);
            const auto actual = target.getTexture().copyToImage();
            EXPECT_TRUE(std::equal(expected.getPixelsPtr(),expected.getPixelsPtr()+256*256*4,
                                   actual.getPixelsPtr())) << count << " tiles";
        }
    }
}
