#pragma once

// TRACY_ENABLE is a PUBLIC usage requirement of Tracy::TracyClient.
// Only GAMELL_PROFILE in CMake links that target.
#ifdef TRACY_ENABLE

#include <tracy/Tracy.hpp>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include "ECS_Types.h"

namespace GameLL::Profile {
    // These counters belong to the game thread. Texture workers emit zones only.
    struct Counters {
        std::size_t events{}, messages{}, queued{}, deliveries{};
        std::size_t tiles{}, tileDraws{}, visible{}, culled{}, particles{};
        std::size_t candidates{}, contacts{}, loads{}, unloads{};
        std::size_t allocations{}, frees{}, bytes{};
        std::size_t shaderPasses{}, targetSwitches{};
        std::size_t spriteDraws{}, sprites{}, bindings{}, vertices{}, chunks{}, rebuiltChunks{};
        std::size_t particleDraws{}, visibleParticles{}, lightDraws{}, shaderChanges{};
        std::size_t tileVertices{}, tileStorageGrowth{}, tileUploads{}, tileDirty{}, tileChanges{};
        std::size_t spriteVertices{}, spriteGrowth{}, spriteTextures{}, spriteBatches{}, shadowDraws{}, packedSprites{};
        std::size_t hudDraws{}, hudRebuilds{};
        std::size_t clipRestarts{}, discardedUs{};
        double tileSubmitMs{}, spriteSubmitMs{};
        std::size_t animationSteps{}, transitions{}, cycles{}, simulationSteps{};
        double simulationSeconds{}, animationSeconds{}, renderSeconds{}, cycleMs{};
    };

    inline thread_local Counters frame;
    const tracy::SourceLocationData *SystemLocation(System id);
    const tracy::SourceLocationData *DisplayLocation(bool vsync, unsigned limit);
    void BeginFrame();
    void EndFrame();

    inline void ZoneLabel(tracy::ScopedZone &zone, std::string_view text) {
        // Tracy stores the length of zone text in a 16-bit field.
        if (!text.empty()) { zone.Text(text.data(), text.substr(0, 65534).size()); }
    }

    inline void Allocate(const void *ptr, std::size_t size) {
        if (!ptr) { return; }
        TracyAlloc(ptr, size);
        ++frame.allocations;
        frame.bytes += size;
    }

    inline void Free(const void *ptr) {
        if (!ptr) { return; }
        TracyFree(ptr);
        ++frame.frees;
    }
}

// One zone per source line. A zone ends at the closing brace of its scope.
#define GAMELL_DETAIL_ZONE TracyConcat(gamellZone_, __LINE__)
#define GAMELL_PROFILE_DISPLAY(vsync, limit) \
    tracy::ScopedZone GAMELL_DETAIL_ZONE(::GameLL::Profile::DisplayLocation(vsync, limit), TRACY_CALLSTACK)
#define GAMELL_PROFILE_SYSTEM(id, count) \
    tracy::ScopedZone GAMELL_DETAIL_ZONE(::GameLL::Profile::SystemLocation(id), TRACY_CALLSTACK); \
    ZoneValueV(GAMELL_DETAIL_ZONE, static_cast<std::uint64_t>(count))
#define GAMELL_PROFILE_FUNCTION() ZoneNamed(GAMELL_DETAIL_ZONE, true)
#define GAMELL_PROFILE_SCOPE(name) ZoneNamedN(GAMELL_DETAIL_ZONE, name, true)
#define GAMELL_PROFILE_SCOPE_VALUE(name, value) \
    GAMELL_PROFILE_SCOPE(name); ZoneValueV(GAMELL_DETAIL_ZONE, static_cast<std::uint64_t>(value))
#define GAMELL_PROFILE_SCOPE_TEXT(name, text) \
    GAMELL_PROFILE_SCOPE(name); ::GameLL::Profile::ZoneLabel(GAMELL_DETAIL_ZONE, (text))
#define GAMELL_PROFILE_BEGIN_FRAME() ::GameLL::Profile::BeginFrame()
#define GAMELL_PROFILE_FRAME() ::GameLL::Profile::EndFrame()
#define GAMELL_PROFILE_PLOT(name, value) TracyPlot(name, static_cast<double>(value))
#define GAMELL_PROFILE_COUNT(field, amount) (::GameLL::Profile::frame.field += (amount))
#define GAMELL_PROFILE_ALLOC(ptr, size) ::GameLL::Profile::Allocate((ptr), (size))
#define GAMELL_PROFILE_FREE(ptr) ::GameLL::Profile::Free(ptr)
#define GAMELL_PROFILE_THREAD(name) tracy::SetThreadName(name)

#else

#define GAMELL_PROFILE_DISPLAY(vsync, limit) ((void)0)
#define GAMELL_PROFILE_SYSTEM(id, count) ((void)0)
#define GAMELL_PROFILE_FUNCTION() ((void)0)
#define GAMELL_PROFILE_SCOPE(name) ((void)0)
#define GAMELL_PROFILE_SCOPE_VALUE(name, value) ((void)0)
#define GAMELL_PROFILE_SCOPE_TEXT(name, text) ((void)0)
#define GAMELL_PROFILE_BEGIN_FRAME() ((void)0)
#define GAMELL_PROFILE_FRAME() ((void)0)
#define GAMELL_PROFILE_PLOT(name, value) ((void)0)
#define GAMELL_PROFILE_COUNT(field, amount) ((void)0)
#define GAMELL_PROFILE_ALLOC(ptr, size) ((void)0)
#define GAMELL_PROFILE_FREE(ptr) ((void)0)
#define GAMELL_PROFILE_THREAD(name) ((void)0)

#endif
