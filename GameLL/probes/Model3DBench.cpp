#include "Model3D/ECS.h"
#define GL_SILENCE_DEPRECATION
#include <SFML/OpenGL.hpp>
#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <thread>
#if defined(GAMELL_TRACY) || defined(TRACY_ENABLE)
#include <tracy/Tracy.hpp>
#endif
#include <iostream>
#include <iomanip>
#if defined(__APPLE__)
#include <mach/mach.h>
#elif defined(__linux__)
#include <unistd.h>
#include <fstream>
#endif
#ifndef APIENTRY
#define APIENTRY
#endif
namespace {
struct Timer {
    static constexpr GLenum elapsed = 0x88BF;
    using Gen = void(APIENTRY *)(GLsizei, GLuint *);
    using Delete = void(APIENTRY *)(GLsizei, const GLuint *);
    using Begin = void(APIENTRY *)(GLenum, GLuint);
    using End = void(APIENTRY *)(GLenum);
    using Read = void(APIENTRY *)(GLuint, GLenum, std::uint64_t *);
    Gen gen = reinterpret_cast<Gen>(sf::Context::getFunction("glGenQueries"));
    Delete release = reinterpret_cast<Delete>(sf::Context::getFunction("glDeleteQueries"));
    Begin begin = reinterpret_cast<Begin>(sf::Context::getFunction("glBeginQuery"));
    End end = reinterpret_cast<End>(sf::Context::getFunction("glEndQuery"));
    Read read = reinterpret_cast<Read>(sf::Context::getFunction(
        sf::Context::isExtensionAvailable("GL_ARB_timer_query") ? "glGetQueryObjectui64v"
                                                                : "glGetQueryObjectui64vEXT"));
    GLuint id = 0;
    Timer() {
        if (gen && release && begin && end && read &&
            (sf::Context::isExtensionAvailable("GL_ARB_timer_query") ||
             sf::Context::isExtensionAvailable("GL_EXT_timer_query")))
            gen(1, &id);
    }
    ~Timer() {
        if (id)
            release(1, &id);
    }
    double result() {
        if (!id)
            return -1;
        std::uint64_t ns = 0;
        read(id, 0x8866, &ns);
        return glGetError() == GL_NO_ERROR && ns ? double(ns) * 1.e-6 : -1;
    }
};

using Clock = std::chrono::steady_clock;
double ms(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}
double rss() {
#if defined(__APPLE__)
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &n) ==
        KERN_SUCCESS)
        return info.resident_size / 1048576.;
#elif defined(__linux__)
    size_t pages, resident;
    if (std::ifstream("/proc/self/statm") >> pages >> resident)
        return resident * double(sysconf(_SC_PAGESIZE)) / 1048576.;
#endif
    return -1;
}
} // namespace
int main(int argc, char **argv) {
#if defined(GAMELL_TRACY) || defined(TRACY_ENABLE)
    // Allow a local capture client to attach before the first load.
    for (int i = 0; i < 100 && std::getenv("GAMELL_WAIT_TRACY") && !TracyIsConnected; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
#endif
    sf::RenderTexture target;
    if (!target.create(960, 540))
        return 1;
    target.setActive(true);
    std::cout << glGetString(GL_VERSION) << " | " << glGetString(GL_RENDERER)
              << " | ARB_timer_query=" << sf::Context::isExtensionAvailable("GL_ARB_timer_query")
              << ", EXT_timer_query=" << sf::Context::isExtensionAvailable("GL_EXT_timer_query") << "\n";
    model3d::Manager manager;
    auto start = Clock::now();
    const std::string file = argc > 1 ? argv[1] : "agent.glb";
    auto asset = manager.get(file);
    auto loaded = Clock::now();
    auto cached = manager.get(file);
    auto end = Clock::now();
    std::cout << std::fixed << std::setprecision(5) << "load_ms=" << ms(start, loaded)
              << " cache_ms=" << ms(loaded, end) << "\n";
    std::cout << "count,cpu_submit_ms,animation_ms,render_submit_ms,frame_with_finish_ms,draw_calls,rss_MiB,"
                 "gpu_ms,gpu_samples\n";
    Timer timer;
    model3d::Renderer renderer;
    for (int n : {0, 1, 5, 10, 25, 50}) {
        std::vector<model3d::Instance> actors;
        for (int i = 0; i < n; ++i) {
            auto &a = actors.emplace_back(asset);
            a.base.play(*asset, asset->clip("walk"), true, 0);
            a.base.time = i * .01f;
            a.update(0);
            a.upper.play(*asset, asset->clip("idle"), true, 0);
            a.upper.update(*asset, 0);
            a.setMask(asset->find("spine"));
            a.upper.play(*asset, asset->clip("aim"), true, .12f);
        }
        const int frames = argc > 2 ? std::clamp(std::atoi(argv[2]), 1, 10000) : 100;
        int samples = 0;
        double anim = 0, render = 0, total = 0, gpu = 0;
        for (int frame = -15; frame < frames; ++frame) {
            renderer.calls = 0;
            auto t = Clock::now();
            for (auto &actor : actors)
                actor.update(1.f / 60);
            auto u = Clock::now();
            if (timer.id)
                timer.begin(Timer::elapsed, timer.id);
            target.clear(sf::Color::Black);
            for (int i = 0; i < n; ++i) {
                if (!renderer.draw(target, {48.f + 96 * (i % 10), 90.f + 104 * (i / 10)}, {}, {{actors[i]}}))
                    return 2;
            }
            target.display();
            if (timer.id)
                timer.end(Timer::elapsed);
            auto v = Clock::now();
            glFinish();
            auto w = Clock::now();
#if defined(GAMELL_TRACY) || defined(TRACY_ENABLE)
            FrameMark;
#endif
            double measured = timer.result();
            if (frame >= 0) {
                if (measured > 0) {
                    gpu += measured;
                    ++samples;
                }
                anim += ms(t, u);
                render += ms(u, v);
                total += ms(t, w);
            }
        }
        if (n) std::cerr << file << " n=" << n << " backend=" << (renderer.usedSoftware() ? "cpu" : "gl")
                         << " fallback=" << renderer.lastError() << std::endl;
        std::cout << n << "," << (anim + render) / frames << "," << anim / frames << "," << render / frames
                  << "," << total / frames << "," << renderer.calls << "," << rss() << ","
                  << (samples ? gpu / samples : -1) << "," << samples << std::endl;
    }
}
