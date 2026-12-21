#pragma once
#include "Profiler.h"

// OpenGL portion of the existing GameLL profiler. Tracy 0.15 explicitly
// disables its OpenGL implementation on Apple. No timer emulation or glFinish.
#if defined(TRACY_ENABLE) && !defined(__APPLE__) && !defined(TRACY_OPENGL_DISABLE)
#include <SFML/OpenGL.hpp>
#include <SFML/Window/Context.hpp>
#include <cstdlib>
#include <algorithm>

#ifndef GL_TIMESTAMP
#define GL_TIMESTAMP 0x8E28
#endif
#ifndef GL_QUERY_COUNTER_BITS
#define GL_QUERY_COUNTER_BITS 0x8864
#define GL_QUERY_RESULT 0x8866
#define GL_QUERY_RESULT_AVAILABLE 0x8867
#endif

namespace GameLL::Profile::GL {
#if defined(_WIN32)
#define GAMELL_GL_CALL __stdcall
#else
#define GAMELL_GL_CALL
#endif
    // SFML 2 has no public GL loader beyond Context::getFunction.
    inline void (GAMELL_GL_CALL *gen)(GLsizei, GLuint *);
    inline void (GAMELL_GL_CALL *precision)(GLenum, GLenum, GLint *);
    inline void (GAMELL_GL_CALL *result)(GLuint, GLenum, GLint *);
    inline void (GAMELL_GL_CALL *timestamp)(GLuint, GLenum, std::uint64_t *);
    inline void (GAMELL_GL_CALL *counter)(GLuint, GLenum);
    inline void (GAMELL_GL_CALL *integer)(GLenum, std::int64_t *);
    inline const GLubyte *(GAMELL_GL_CALL *extension)(GLenum, GLuint);
#undef GAMELL_GL_CALL
    template<class T> bool Load(T &fn, const char *name) {
        fn = reinterpret_cast<T>(sf::Context::getFunction(name));
        return fn != nullptr;
    }
}

#define glGenQueries GameLL::Profile::GL::gen
#define glGetQueryiv GameLL::Profile::GL::precision
#define glGetQueryObjectiv GameLL::Profile::GL::result
#define glGetQueryObjectui64v GameLL::Profile::GL::timestamp
#define glQueryCounter GameLL::Profile::GL::counter
#define glGetInteger64v GameLL::Profile::GL::integer
#define glGetStringi GameLL::Profile::GL::extension
#include <tracy/TracyOpenGL.hpp>
#undef glGenQueries
#undef glGetQueryiv
#undef glGetQueryObjectiv
#undef glGetQueryObjectui64v
#undef glQueryCounter
#undef glGetInteger64v
#undef glGetStringi

namespace GameLL::Profile::GL {
    inline thread_local sf::Uint64 context = 0;
    // Timestamp pairs are read only after completion, on a later frame.
    // The pair covers world + post + HUD. No glFinish or synchronous readback.
    struct FrameTimers {
        GLuint stamp[4]{};
        unsigned interval = 1, frame = 0, slot = 0;
        bool pending[2]{}, sample = false, measuring = false;
    };
    inline thread_local FrameTimers timers;
    inline bool Current() { return context && context == sf::Context::getActiveContextId(); }
    inline bool Active() { return timers.sample && Current(); }
    inline void Initialize() {
        static thread_local bool attempted = false;
        if (attempted || !TracyIsConnected || !sf::Context::getActiveContextId()) { return; }
        attempted = true;
        // Virtualized timer queries can stall the entire frame. Allow CPU
        // captures with the same executable and all CPU instrumentation intact.
        const char *timers = std::getenv("GAMELL_GPU_TIMERS");
        if (timers && timers[0] == '0' && timers[1] == '\0') { return; }
        if (!sf::Context::isExtensionAvailable("GL_ARB_timer_query") ||
            !Load(gen, "glGenQueries") || !Load(precision, "glGetQueryiv") ||
            !Load(result, "glGetQueryObjectiv") || !Load(timestamp, "glGetQueryObjectui64v") ||
            !Load(integer, "glGetInteger64v") || !Load(counter, "glQueryCounter")) { return; }
#if defined(GL_VERSION_3_0) || defined(GL_ES_VERSION_3_0)
        if (!Load(extension, "glGetStringi")) { return; }
#endif
        GLint bits = 0;
        precision(GL_TIMESTAMP, GL_QUERY_COUNTER_BITS, &bits);
        if (bits <= 0) { return; }
        TracyGpuContext;
        context = sf::Context::getActiveContextId();
        auto &t = GameLL::Profile::GL::timers;
#ifdef _WIN32
        t.interval = 8; // amortize virtualization and timer query round trips
#endif
        if (const char *n = std::getenv("GAMELL_GPU_INTERVAL")) {
            char *end = nullptr;
            const auto v = std::strtoul(n,&end,10);
            if (end != n && !*end && v >= 1 && v <= 120) { t.interval = unsigned(v); }
        }
        gen(4,t.stamp);
    }

    inline void Begin() {
        Initialize();
        auto &t = timers;
        t.sample = false;
        if (!Current()) { return; }
        if (!TracyIsConnected) {
            if (t.frame) { TracyGpuCollect; t.frame = 0; }
            t.pending[0] = t.pending[1] = false;
            return;
        }
        if ((t.frame++ % t.interval) != 0) { return; }
        if (t.frame > 1) { TracyGpuCollect; }
        t.sample = true;
        const auto i = t.slot;
        auto *q = t.stamp + 2*i;
        if (!q[0] || !q[1]) { return; }
        if (t.pending[i]) {
            GLint ready = 0;
            result(q[1],GL_QUERY_RESULT_AVAILABLE,&ready);
            if (!ready) { return; }
            std::uint64_t a = 0, b = 0;
            timestamp(q[0],GL_QUERY_RESULT,&a);
            timestamp(q[1],GL_QUERY_RESULT,&b);
            if (b > a) { GAMELL_PROFILE_PLOT("GPU / scene through HUD ms", (b-a)/1.e6); }
            t.pending[i] = false;
        }
        counter(q[0],GL_TIMESTAMP);
        t.measuring = true;
    }

    inline void End() {
        auto &t = timers;
        if (t.measuring && Current()) {
            counter(t.stamp[2*t.slot+1],GL_TIMESTAMP);
            t.pending[t.slot] = true;
            t.slot ^= 1;
        }
        t.measuring = false;
        t.sample = false;
    }
}
#define GAMELL_PROFILE_GPU_BEGIN() ::GameLL::Profile::GL::Begin()
#define GAMELL_PROFILE_GPU(name) TracyGpuNamedZone(TracyConcat(gamellGpu_,__LINE__), name, ::GameLL::Profile::GL::Active())
#define GAMELL_PROFILE_GPU_COLLECT() ::GameLL::Profile::GL::End()
#else
#define GAMELL_PROFILE_GPU_BEGIN() ((void)0)
#define GAMELL_PROFILE_GPU(name) ((void)0)
#define GAMELL_PROFILE_GPU_COLLECT() ((void)0)
#endif
