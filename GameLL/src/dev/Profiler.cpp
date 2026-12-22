#include "Profiler.h"

#ifdef TRACY_ENABLE
#include <chrono>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#elif defined(__APPLE__)
#include <mach/mach.h>
#elif defined(__linux__)
#include <cstdio>
#include <unistd.h>
#endif

namespace GameLL::Profile {
    namespace {
        using Clock = std::chrono::steady_clock;
        Clock::time_point start, nextSample;

        void SampleMemory() {
            GAMELL_PROFILE_SCOPE("Profiler / process memory");
#if defined(_WIN32)
            PROCESS_MEMORY_COUNTERS_EX data{};
            if (GetProcessMemoryInfo(GetCurrentProcess(),
                    reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&data), sizeof(data))) {
                GAMELL_PROFILE_PLOT("Process / resident MiB", data.WorkingSetSize / 1048576.0);
                GAMELL_PROFILE_PLOT("Process / private MiB", data.PrivateUsage / 1048576.0);
            }
#elif defined(__APPLE__)
            mach_task_basic_info_data_t data{};
            mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
            if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
                          reinterpret_cast<task_info_t>(&data), &count) == KERN_SUCCESS) {
                GAMELL_PROFILE_PLOT("Process / resident MiB", data.resident_size / 1048576.0);
            }
#elif defined(__linux__)
            if (auto *file = std::fopen("/proc/self/statm", "r")) {
                unsigned long pages{};
                const auto pageSize = sysconf(_SC_PAGESIZE);
                if (std::fscanf(file, "%*s %lu", &pages) == 1 && pageSize > 0) {
                    GAMELL_PROFILE_PLOT("Process / resident MiB", pages * (pageSize / 1048576.0));
                }
                std::fclose(file);
            }
#endif
        }
    }

    // Give each virtual call site a stable name without allocating a name per tick.
    const tracy::SourceLocationData *SystemLocation(System id) {
#define GAMELL_SYSTEM_CASE(key, type) \
        case System::key: { \
            static constexpr tracy::SourceLocationData source{#type "::Update", "SystemManager::Update", \
                                                               TracyFile, TracyLine, 0}; \
            return &source; \
        }
        switch (id) {
            GAMELL_SYSTEM_CASE(Control, S_Control)
            GAMELL_SYSTEM_CASE(Movement, S_Movement)
            GAMELL_SYSTEM_CASE(State, S_State)
            GAMELL_SYSTEM_CASE(Renderer, S_Renderer)
            GAMELL_SYSTEM_CASE(Collision, S_Collision)
            GAMELL_SYSTEM_CASE(SheetAnimation, S_SheetAnimation)
            GAMELL_SYSTEM_CASE(Sound, S_Sound)
            GAMELL_SYSTEM_CASE(Lighting, S_Lighting)
            GAMELL_SYSTEM_CASE(Particles, S_Particles)
            GAMELL_SYSTEM_CASE(Interaction, S_Interaction)
            GAMELL_SYSTEM_CASE(Health, S_HP)
            GAMELL_SYSTEM_CASE(Weapon, S_Weapon)
            GAMELL_SYSTEM_CASE(NPC, S_NPC)
            GAMELL_SYSTEM_CASE(SkeletonAnimation, S_SkeletonAnimation)
#ifdef GAMELL_ENABLE_3D
            GAMELL_SYSTEM_CASE(Model3DAnimation, S_Model3DAnimation)
#endif
        }
#undef GAMELL_SYSTEM_CASE
        static constexpr tracy::SourceLocationData fallback{"ECS / update", "SystemManager::Update",
                                                            TracyFile, TracyLine, 0};
        return &fallback;
    }

    const tracy::SourceLocationData *DisplayLocation(bool vsync, unsigned limit) {
        static constexpr tracy::SourceLocationData modes[] = {
            {"Window / display (uncapped)", "Window::EndDraw", TracyFile, TracyLine, 0},
            {"Window / display (FPS limiter)", "Window::EndDraw", TracyFile, TracyLine, 0},
            {"Window / display (VSync requested)", "Window::EndDraw", TracyFile, TracyLine, 0},
            {"Window / display (VSync + fallback cap)", "Window::EndDraw", TracyFile, TracyLine, 0}
        };
        return &modes[(vsync ? 2 : 0) + (limit ? 1 : 0)];
    }

    void BeginFrame() {
        start = Clock::now();
        frame = {};
    }

    void EndFrame() {
        const auto now = Clock::now();
        const double ms = std::chrono::duration<double, std::milli>(now - start).count();
        GAMELL_PROFILE_PLOT("Frame / ms", ms);
        GAMELL_PROFILE_PLOT("Timing / render delta ms", frame.renderSeconds * 1000.);
        GAMELL_PROFILE_PLOT("Timing / gameplay substeps", frame.simulationSteps);
        GAMELL_PROFILE_PLOT("Timing / simulation step ms", frame.simulationSteps ?
            frame.simulationSeconds * 1000. / frame.simulationSteps : 0.);
        GAMELL_PROFILE_PLOT("Timing / animation transitions", frame.transitions);
        if (frame.cycles) { GAMELL_PROFILE_PLOT("Timing / mean completed cycle ms", frame.cycleMs / frame.cycles); }
        static auto since = start;
        static decltype(frame) totals{};
        totals.simulationSeconds += frame.simulationSeconds;
        totals.animationSeconds += frame.animationSeconds;
        totals.simulationSteps += frame.simulationSteps;
        totals.animationSteps += frame.animationSteps;
        totals.transitions += frame.transitions;
        const double seconds = std::chrono::duration<double>(now - since).count();
        if (seconds >= 1.) {
            GAMELL_PROFILE_PLOT("Timing / elapsed wall seconds", seconds);
            GAMELL_PROFILE_PLOT("Timing / simulation seconds per second", totals.simulationSeconds / seconds);
            GAMELL_PROFILE_PLOT("Timing / animation seconds per second", totals.animationSeconds / seconds);
            GAMELL_PROFILE_PLOT("Timing / simulation updates per second", totals.simulationSteps / seconds);
            GAMELL_PROFILE_PLOT("Timing / animation updates per second", totals.animationSteps / seconds);
            GAMELL_PROFILE_PLOT("Timing / transitions per second", totals.transitions / seconds);
            since = now;
            totals = {};
        }
        if (ms > 0) { GAMELL_PROFILE_PLOT("Frame / FPS", 1000.0 / ms); }
        GAMELL_PROFILE_PLOT("ECS / events", frame.events);
        GAMELL_PROFILE_PLOT("Messages / dispatched", frame.messages);
        GAMELL_PROFILE_PLOT("Messages / enqueued", frame.queued);
        GAMELL_PROFILE_PLOT("Messages / observer calls", frame.deliveries);
        GAMELL_PROFILE_PLOT("Collision / tile candidates", frame.candidates);
        GAMELL_PROFILE_PLOT("Collision / resolved contacts", frame.contacts);
        GAMELL_PROFILE_PLOT("Rendering / tiles", frame.tiles);
        GAMELL_PROFILE_PLOT("Tiles / submitted vertices", frame.tileVertices);
        GAMELL_PROFILE_PLOT("Tiles / vector allocations", frame.tileStorageGrowth);
        GAMELL_PROFILE_PLOT("Tiles / buffer uploads", frame.tileUploads);
        GAMELL_PROFILE_PLOT("Tiles / invalidated chunks", frame.tileDirty);
        GAMELL_PROFILE_PLOT("Tiles / texture submissions", frame.tileChanges);
        GAMELL_PROFILE_PLOT("Tiles / CPU submit ms", frame.tileSubmitMs);
        GAMELL_PROFILE_PLOT("Sprites / submitted vertices", frame.spriteVertices);
        GAMELL_PROFILE_PLOT("Sprites / vector growth", frame.spriteGrowth);
        GAMELL_PROFILE_PLOT("Sprites / texture submissions", frame.spriteTextures);
        GAMELL_PROFILE_PLOT("Sprites / batches", frame.spriteBatches);
        GAMELL_PROFILE_PLOT("Sprites / separate contact shadows", frame.shadowDraws);
        GAMELL_PROFILE_PLOT("Sprites / atlas sprites", frame.packedSprites);
        GAMELL_PROFILE_PLOT("Sprites / CPU submit ms", frame.spriteSubmitMs);
        GAMELL_PROFILE_PLOT("Overlay / draws", frame.hudDraws);
        GAMELL_PROFILE_PLOT("Overlay / label rebuilds", frame.hudRebuilds);
        GAMELL_PROFILE_PLOT("Timing / clip starts", frame.clipRestarts);
        GAMELL_PROFILE_PLOT("Timing / dropped ms", frame.discardedUs / 1000.);
        GAMELL_PROFILE_PLOT("Rendering / tile draw calls", frame.tileDraws);
        GAMELL_PROFILE_PLOT("Rendering / visible entities", frame.visible);
        GAMELL_PROFILE_PLOT("Rendering / culled entities", frame.culled);
        GAMELL_PROFILE_PLOT("Rendering / particles", frame.particles);
        GAMELL_PROFILE_PLOT("Rendering / draw calls (world)", frame.tileDraws+frame.spriteDraws+frame.particleDraws+frame.lightDraws);
        GAMELL_PROFILE_PLOT("Rendering / texture submissions", frame.bindings);
        GAMELL_PROFILE_PLOT("Rendering / sprite draws", frame.spriteDraws);
        GAMELL_PROFILE_PLOT("Rendering / sprites and parts", frame.sprites);
        GAMELL_PROFILE_PLOT("Rendering / vertices (world)", frame.vertices);
        GAMELL_PROFILE_PLOT("Rendering / visible tile chunks", frame.chunks);
        GAMELL_PROFILE_PLOT("Rendering / rebuilt tile chunks", frame.rebuiltChunks);
        GAMELL_PROFILE_PLOT("Rendering / visible particles", frame.visibleParticles);
        GAMELL_PROFILE_PLOT("Rendering / particle draws", frame.particleDraws);
        GAMELL_PROFILE_PLOT("Rendering / shader changes", frame.shaderChanges);
        GAMELL_PROFILE_PLOT("Rendering / Shader Passes", frame.shaderPasses);
        GAMELL_PROFILE_PLOT("Rendering / RenderTarget Switches", frame.targetSwitches);
        GAMELL_PROFILE_PLOT("Resources / loaded", frame.loads);
        GAMELL_PROFILE_PLOT("Resources / unloaded", frame.unloads);
        GAMELL_PROFILE_PLOT("Tracked / allocations", frame.allocations);
        GAMELL_PROFILE_PLOT("Tracked / frees", frame.frees);
        GAMELL_PROFILE_PLOT("Tracked / allocated bytes", frame.bytes);
        if (now >= nextSample) {
            SampleMemory();
            nextSample = now + std::chrono::seconds(1);
        }
        FrameMark;
    }
}
#endif
