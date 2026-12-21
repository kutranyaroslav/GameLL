#pragma once
#include "Occlusion.h"
#include <SFML/Graphics.hpp>
#include <memory>

class JobSystem;
namespace Lighting {
constexpr float Tau = 6.28318530718f;
struct Light {
    Id key = 0; // 0 = transient, never retained
    Point centre;
    float radius = 0;
    sf::Color hot = sf::Color::White;
    float angle = 0, arc = Tau;
    bool shadows = true;
    bool moving = false;
    Rect Bounds() const { return {centre.x - radius, centre.y - radius, 2 * radius, 2 * radius}; }
};

struct Stats {
    std::size_t total{}, visible{}, moving{}, transient{}, hits{}, misses{}, invalidations{};
    std::size_t rebuilt{}, sectors{}, faces{}, candidates{}, vertices{}, draws{}, meshBytes{}, cacheBytes{};
};

struct Batch {
    float arc;
    std::vector<sf::Vertex> triangles;
};

// Full-screen maps follow the world overlays. Keep Count last.
enum class Overlay : unsigned {
    Off, Geometry, Visibility, Collision, Layers, Lightmap, Emissive, Mask, Occluders, Count
};

// CPU stage. Only disjoint cache misses are built in parallel. Submission stays ordered.
class Pipeline {
public:
    void Build(const Field &field, const std::vector<Light> &lights, Rect view, bool shadows = true, JobSystem *jobs = nullptr);
    void Clear();
    const Stats &Counters() const { return m_stats; }
    const std::vector<Batch> &Batches() const { return m_batches; }
    void DrawDebug(sf::RenderTarget &target, const Field &field, const std::vector<Light> &lights,
                   Rect view, Overlay mode) const;
    void RecordDraw() { ++m_stats.draws; }
    void Plot(const Field &field) const;
    static bool Visible(const Light &light, Rect view);
private:
    // The alpha channel stores transmission. Texture coordinates are in
    // light-local space, divided by radius, rotated so a cone points along +X.
    struct Entry {
        Light source;
        std::vector<Id> stamps;
        std::vector<sf::Vertex> mesh;
        Id version{}, frame{};
        bool rebuilt{};
        struct Counts { std::size_t candidates{}, faces{}, sectors{}; } counts;
    };
    void Submit(const Entry &entry);
    void Process(const Field &field, Light light, Entry &entry);

    Stats m_stats;
    Id m_frame{};
    std::unordered_map<Id, Entry> m_cache;
    std::vector<Batch> m_batches;
    std::vector<Light> m_visible;
    double m_shadowMs{};
    std::size_t m_onScreen{}, m_shadowHits{}, m_shadowMisses{};
    struct Builder {
        Stats m_stats;
        struct Face { float plane, lo, hi, depth, transmission; Id owner; bool vertical; };
        struct Hit { float distance; const Face *face; };
        void BuildMesh(const Field &field, Entry &entry);
        void AddFace(Face face, float radius);
        void Cut(Point p);
        void Emit(std::vector<sf::Vertex> &mesh, Point a, Point b, float a0, float b0,
                  float a1, float b1, float transmission);
        std::vector<Shape> m_shapes;
        std::vector<Face> m_faces;
        std::vector<float> m_cuts;
        std::vector<Hit> m_hits;
        std::vector<Id> m_owners;
        Point m_axis, m_origin;
        float m_start{}, m_arc{}, m_inverseRadius{};
    };
    Builder m_serial;
    std::vector<Entry *> m_order, m_dirty;
    std::vector<Entry> m_flashes;
    std::vector<Shape> m_shapes;
};

// Lazy shader creation requires an active graphics context. Tests can force
// the same CPU gradient used on machines without GLSL.
class Renderer {
public:
    bool Initialize(const std::string &directory);
    void Draw(sf::RenderTarget &target, Pipeline &pipeline, bool forceCPU = false);
    bool Ready() const { return m_shader != nullptr; }
private:
    std::unique_ptr<sf::Shader> m_shader;
    std::unique_ptr<sf::Shader> m_omni;
    float m_lastArc = -1.f;
    std::vector<sf::Vertex> m_fallback;
};
}
