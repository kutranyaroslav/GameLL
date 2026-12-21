// Deterministic render-thread benchmark. Does not require a GPU or a window.
#include "lighting/Lighting.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include "JobSystem.h"

namespace {
using namespace Lighting;
using Clock = std::chrono::steady_clock;

void Run(JobSystem &jobs, int count, const std::string &scenario, int frames) {
    Field field;
    Pipeline pipeline;
    const Rect camera{0,0,960,540};
    const bool large = scenario == "large";
    const bool dense = scenario == "dense";
    std::vector<Shape> objects;
    const int size = large ? 512 : 36;
    for (int y = -4; y < size; ++y) {
        for (int x = -4; x < size; ++x) {
            if ((y % (dense ? 4 : 9) == 1 && x % 6 != 2) ||
                (x % (dense ? 4 : 12) == 3 && y % 5 == 2)) {
                objects.push_back({{x*32.f,y*32.f,32,32}});
            }
        }
    }
    // A multi-part transmissive desk. Both pieces share one owner.
    objects.push_back({{305,230,60,30},.45f,18});
    objects.push_back({{330,236,64,16},.45f,18});
    field.ReplaceStatic(std::move(objects));
    std::vector<Light> lights;
    std::vector<Shape> doors;
    for (int i = 0; i < count; ++i) {
        bool flash = scenario == "transient" || (scenario == "mixed" && i % 10 == 8);
        bool moving = dense || scenario == "dynamic" || (scenario == "mixed" && i % 5 == 0);
        lights.push_back({flash ? 0 : Id(i+1),{0,0}, i % 7 ? 160.f : 300.f, sf::Color(220,154,120),
                          0, i % 7 ? Tau : .95f, true, moving});
    }
    std::vector<double> times;
    double visible=0, hits=0, misses=0, sectors=0, vertices=0, calls=0, cache=0;
    for (int frame = -20; frame < frames; ++frame) {
        if (!frame) { jobs.Sample(); }
        doors.clear();
        if (scenario == "mixed" && (frame / 6) % 2 == 0) { doors.push_back({{280,30,16,96}}); }
        for (int i = 0; i < count; ++i) {
            Light &l = lights[i];
            const float phase = frame * .032f + i;
            l.centre = {float((i*149+91)%940),float((i*97+83)%515)};
            if (large && i % 5) { l.centre.x += 1200 + i*50; }
            if (l.moving || !l.key) {
                l.angle = phase;
                l.centre += Point(18*std::cos(phase), 11*std::sin(phase));
            }
            l.hot.a = sf::Uint8(190 + frame % 50);
        }
        const auto start = Clock::now();
        field.ReplaceDynamic(doors);
        pipeline.Build(field,lights,camera,true,&jobs);
        field.Acknowledge();
        const auto stop = Clock::now();
        if (frame < 0) { continue; }
        times.push_back(std::chrono::duration<double, std::milli>(stop-start).count());
        const auto &s=pipeline.Counters();
        visible+=s.visible; hits+=s.hits; misses+=s.misses; sectors+=s.sectors; vertices+=s.vertices;
        calls+=pipeline.Batches().size(); cache+=s.cacheBytes;
    }
    const auto stats = jobs.Sample();
    std::sort(times.begin(),times.end());
    const auto at = [&](double q) { return times[std::size_t((frames-1)*q)]; };
    std::cout << scenario << ',' << count << ',' << visible/frames << ',' << field.Static().size() << ','
              << std::accumulate(times.begin(),times.end(),0.)/frames << ',' << at(.5) << ',' << at(.95) << ','
              << at(.99) << ',' << (hits+misses ? 100*hits/(hits+misses) : 0) << ',' << sectors/frames << ','
              << vertices/frames << ',' << calls/frames << ',' << cache/frames/1024
              << ',' << jobs.Workers() << ',' << stats.jobs/double(frames) << ',' << stats.workerMs/frames
              << ',' << stats.waitMs/frames << ',' << stats.utilization << '\n';
}
}

int main(int argc, char **argv) {
    JobSystem jobs;
    const int frames = argc > 1 ? std::max(1,std::atoi(argv[1])) : 180;
    std::cout << std::fixed << std::setprecision(4)
              << "scenario,placed,visible,static_shapes,mean_ms,p50_ms,p95_ms,p99_ms,hit_pct,sectors,vertices,batches,cache_kib,workers,jobs,worker_ms,wait_ms,busy_pct\n";
    for (auto scenario : {"static","dynamic","mixed","large","dense","transient"}) {
        for (int n : {1,10,25,50,100,200}) {
            if (argc < 3 || argv[2] == std::string(scenario)) { Run(jobs,n,scenario,frames); }
        }
    }
}
