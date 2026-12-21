#include "Lighting.h"
#include "JobSystem.h"
#include "dev/Profiler.h"
#include <algorithm>
#include <cmath>
#include <chrono>

namespace Lighting {
bool Pipeline::Visible(const Light &light, Rect view) {
    if (!(light.radius > 0 && light.radius <= 32768 && light.arc > 0) || !std::isfinite(light.angle)
        || !std::isfinite(light.arc) || !light.hot.a || !(light.hot.r || light.hot.g || light.hot.b)) {
        return false;
    }
    const auto p = light.centre;
    const float dx = std::clamp(p.x, view.left, view.left + view.width) - p.x;
    const float dy = std::clamp(p.y, view.top, view.top + view.height) - p.y;
    return dx * dx + dy * dy < light.radius * light.radius;
}

void Pipeline::Clear() {
    m_cache.clear();
    m_batches.clear();
    m_visible.clear();
    m_stats = {};
    m_order.clear();
    m_dirty.clear();
    m_flashes.clear();
}

void Pipeline::Build(const Field &field, const std::vector<Light> &lights, Rect view, bool shadows, JobSystem *jobs) {
    GAMELL_PROFILE_SCOPE("Lighting / Update");
    m_stats = {};
    m_stats.total = lights.size();
#ifdef TRACY_ENABLE
    m_shadowMs = 0;
    m_onScreen = m_shadowHits = m_shadowMisses = 0;
    if (TracyIsConnected) {
        field.Query(view, m_shapes);
        m_onScreen = m_shapes.size();
    }
#endif
    ++m_frame;
    for (auto &batch : m_batches) { batch.triangles.clear(); }
    {
        GAMELL_PROFILE_SCOPE("Lighting / Culling");
        m_visible.clear();
        for (auto light : lights) {
            if (!Visible(light, view)) { continue; }
            ++m_stats.visible;
            if (light.arc >= Tau - 0.0001f) { light.arc = Tau; light.angle = 0; }
            light.shadows = shadows && light.shadows;
            m_visible.push_back(light);
        }
    }
    // Finish all hash table mutations before publishing work. Rehashing an
    // unordered_map preserves references to its elements. Flash slots are fixed
    // before scheduling and shared keys never produce aliased output buffers.
    m_order.clear();
    m_dirty.clear();
    m_flashes.resize(std::count_if(m_visible.begin(),m_visible.end(),[](const Light &l){ return !l.key; }));
    std::size_t flash = 0;
    for (const auto &light : m_visible) {
        Entry &entry = light.key ? m_cache[light.key] : m_flashes[flash++];
        if (light.key && entry.frame == m_frame) { continue; }
        Process(field,light,entry);
        m_order.push_back(&entry);
        if (entry.rebuilt) { m_dirty.push_back(&entry); }
    }
    if (!m_dirty.empty()) {
        GAMELL_PROFILE_SCOPE("Lighting / Cache Rebuild");
#ifdef TRACY_ENABLE
        const auto start = std::chrono::steady_clock::now();
#endif
        // At most eight workers and the caller. Each range owns all its scratch,
        // output meshes and counters until the implicit ParallelFor barrier.
        const bool parallel = jobs && jobs->Workers() && m_dirty.size() >= 24;
        auto build = [&](std::size_t first, std::size_t last) {
            thread_local Builder scratch;
            auto &builder = parallel ? scratch : m_serial;
            builder.m_stats = {};
            for (auto i=first; i<last; ++i) { builder.BuildMesh(field,*m_dirty[i]); }
            // Only the first slot in a range carries its totals.
            auto &out = m_dirty[first]->counts;
            out = {builder.m_stats.candidates,builder.m_stats.faces,builder.m_stats.sectors};
        };
        try {
            if (parallel) {
                GAMELL_PROFILE_SCOPE("Lighting / parallel visibility");
                jobs->ParallelFor(m_dirty.size(),12,build);
            } else { build(0,m_dirty.size()); }
        } catch (...) {
            // A partial mesh must never be treated as a hit on the next frame.
            for (auto *e : m_dirty) { e->frame = 0; }
            throw;
        }
        for (auto *e : m_dirty) {
            m_stats.candidates += e->counts.candidates;
            m_stats.faces += e->counts.faces;
            m_stats.sectors += e->counts.sectors;
            e->counts = {};
        }
#ifdef TRACY_ENABLE
        m_shadowMs = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
#endif
    }
    for (const auto *entry : m_order) { Submit(*entry); }
    // A deleted or culled light leaves no resident geometry. A recycled ECS
    // id gets a different key from the new component, even within one frame.
    for (auto i = m_cache.begin(); i != m_cache.end();) {
        if (i->second.frame != m_frame) { i = m_cache.erase(i); }
        else {
            const auto &e = i->second;
            m_stats.cacheBytes += sizeof(Entry) + sizeof(Id) * e.stamps.capacity() +
                                  sizeof(sf::Vertex) * e.mesh.capacity();
            ++i;
        }
    }
    m_batches.erase(std::remove_if(m_batches.begin(), m_batches.end(),
        [](const Batch &b) { return b.triangles.empty(); }), m_batches.end());
    for (const auto &batch : m_batches) {
        m_stats.vertices += batch.triangles.size();
        m_stats.meshBytes += batch.triangles.capacity() * sizeof(sf::Vertex);
    }
}

void Pipeline::Process(const Field &field, Light light, Entry &e) {
    if (!light.key) { ++m_stats.transient; }
    else if (light.moving) { ++m_stats.moving; }
    bool rebuild = false;
    {
        GAMELL_PROFILE_SCOPE("Lighting / Cache Lookup");
        const auto &old = e.source;
        rebuild = !light.key || !e.frame || old.centre != light.centre || old.radius != light.radius ||
                  old.angle != light.angle || old.arc != light.arc || old.shadows != light.shadows;
        if (light.key && light.shadows && (rebuild || e.version != field.Version())) {
            GAMELL_PROFILE_SCOPE("Lighting / Cache Invalidation");
            const bool match = field.Match(light.Bounds(), e.stamps);
            if (!rebuild && !match) { ++m_stats.invalidations; rebuild = true; }
        }
        e.version = field.Version();
        e.source = light;
        e.frame = m_frame;
        e.rebuilt = rebuild;
    }
    if (rebuild) {
        if (light.key) { ++m_stats.misses; }
        ++m_stats.rebuilt;
        e.counts = {};
    } else { ++m_stats.hits; }
#ifdef TRACY_ENABLE
    if (light.key && light.shadows) { ++(rebuild ? m_shadowMisses : m_shadowHits); }
#endif
}

void Pipeline::Submit(const Entry &entry) {
    GAMELL_PROFILE_SCOPE("Lighting / Batch Generation");
    const auto &l = entry.source;
    auto it = std::find_if(m_batches.begin(), m_batches.end(), [&](const Batch &b) { return b.arc == l.arc; });
    if (it == m_batches.end()) {
        m_batches.push_back({l.arc, {}});
        it = m_batches.end() - 1;
    }
    auto &dst = it->triangles;
    const auto start = dst.size();
    dst.insert(dst.end(), entry.mesh.begin(), entry.mesh.end());
    for (std::size_t i = start; i < dst.size(); ++i) {
        const auto alpha = (dst[i].color.a * l.hot.a + 127) / 255;
        dst[i].color = l.hot;
        dst[i].color.a = static_cast<sf::Uint8>(alpha);
    }
}

void Pipeline::Plot(const Field &field) const {
#ifdef TRACY_ENABLE
    const auto &s = m_stats;
    GAMELL_PROFILE_PLOT("Lighting / Total Lights", s.total);
    GAMELL_PROFILE_PLOT("Lighting / Visible Lights", s.visible);
    GAMELL_PROFILE_PLOT("Lighting / Culled Lights", s.total - s.visible);
    GAMELL_PROFILE_PLOT("Lighting / Static Lights", s.visible - s.transient - s.moving);
    GAMELL_PROFILE_PLOT("Lighting / Dynamic Lights", s.moving);
    GAMELL_PROFILE_PLOT("Lighting / Transient Lights", s.transient);
    GAMELL_PROFILE_PLOT("Lighting / Cache Hits", s.hits);
    GAMELL_PROFILE_PLOT("Lighting / Cache Misses", s.misses);
    GAMELL_PROFILE_PLOT("Lighting / Cache Hit Rate", s.hits + s.misses ? 100. * s.hits / (s.hits + s.misses) : 0.);
    GAMELL_PROFILE_PLOT("Lighting / Cache Invalidations", s.invalidations);
    GAMELL_PROFILE_PLOT("Lighting / Rebuilt Lights", s.rebuilt);
    GAMELL_PROFILE_PLOT("Lighting / Sector Tests", s.sectors);
    GAMELL_PROFILE_PLOT("Lighting / Vertices", s.vertices);
    GAMELL_PROFILE_PLOT("Lighting / Triangles", s.vertices / 3);
    GAMELL_PROFILE_PLOT("Lighting / Draw Calls", s.draws);
    GAMELL_PROFILE_PLOT("Lighting / Mesh Memory", s.meshBytes);
    GAMELL_PROFILE_PLOT("Lighting / Cache Memory", s.cacheBytes);
    GAMELL_PROFILE_PLOT("Shadows / Static Occluders", field.Static().size());
    GAMELL_PROFILE_PLOT("Shadows / Dynamic Occluders", field.Dynamic().size());
    GAMELL_PROFILE_PLOT("Shadows / Total Occluders", field.Static().size() + field.Dynamic().size());
    GAMELL_PROFILE_PLOT("Shadows / Candidates", s.candidates);
    GAMELL_PROFILE_PLOT("Shadows / Dirty Chunks", field.Dirty().size());
    GAMELL_PROFILE_PLOT("Shadows / Segments", s.faces);
    GAMELL_PROFILE_PLOT("Shadows / Merged Geometry", field.Merged());
    GAMELL_PROFILE_PLOT("Shadows / Frame Time", m_shadowMs);
    GAMELL_PROFILE_PLOT("Shadows / Visible Occluders", m_onScreen);
    GAMELL_PROFILE_PLOT("Shadows / Dirty Occluders", field.DirtyShapes());
    GAMELL_PROFILE_PLOT("Shadows / Polygons", s.rebuilt);
    GAMELL_PROFILE_PLOT("Shadows / Cache Hit Rate", m_shadowHits+m_shadowMisses ?
        100. * m_shadowHits / (m_shadowHits + m_shadowMisses) : 0.);
    // The visibility mesh is submitted by the light pass, no separate shadow pass.
    GAMELL_PROFILE_PLOT("Shadows / Draw Calls", 0);
    GAMELL_PROFILE_PLOT("Lighting / Rays Per Frame", 0);
    GAMELL_PROFILE_PLOT("Lighting / Tile Queries Per Frame", 0);
#else
    (void)field;
#endif
}
}
