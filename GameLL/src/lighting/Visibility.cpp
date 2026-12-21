#include "Lighting.h"
#include "dev/Profiler.h"
#include <algorithm>
#include <cmath>

namespace Lighting {
namespace {
    Point Unit(float angle) { return {std::cos(angle), std::sin(angle)}; }
}

void Pipeline::Builder::Cut(Point p) {
    float a = std::atan2(p.y, p.x) - m_start;
    if (a < 0.f) { a += Tau; }
    if (a >= Tau) { a -= Tau; }
    if (a > 0 && a < m_arc) { m_cuts.push_back(a); }
}

void Pipeline::Builder::AddFace(Face face, float radius) {
    if (std::abs(face.plane) >= radius) { return; }
    const float extent = std::sqrt(radius * radius - face.plane * face.plane);
    face.lo = std::max(-extent, face.lo);
    face.hi = std::min(extent, face.hi);
    if (face.hi <= face.lo) { return; }
    for (float end : {face.lo, face.hi}) {
        Cut(face.vertical ? Point(face.plane, end) : Point(end, face.plane));
    }
    // A front face can change from nearest to farthest where two overlapping
    // rectangles cross (e.g. a moving door and a wall).
    for (const auto &other : m_faces) {
        if (face.vertical == other.vertical || face.plane <= other.lo || face.plane >= other.hi ||
            other.plane <= face.lo || other.plane >= face.hi) { continue; }
        Cut(face.vertical ? Point(face.plane, other.plane) : Point(other.plane, face.plane));
    }
    m_faces.push_back(face);
}

void Pipeline::Builder::Emit(std::vector<sf::Vertex> &mesh, Point a, Point b, float a0, float b0,
                    float a1, float b1, float transmission) {
    if (a1 <= a0 && b1 <= b0) { return; }
    sf::Color tint = sf::Color::White;
    tint.a = static_cast<sf::Uint8>(255.f * transmission + 0.5f);
    const auto vertex = [&](Point delta) {
        Point uv(delta.x * m_axis.x + delta.y * m_axis.y, delta.y * m_axis.x - delta.x * m_axis.y);
        return sf::Vertex(m_origin + delta, tint, uv * m_inverseRadius);
    };
    mesh.push_back(vertex(a * a0));
    mesh.push_back(vertex(a * a1));
    mesh.push_back(vertex(b * b1));
    if (a0 || b0) {
        mesh.push_back(vertex(a * a0));
        mesh.push_back(vertex(b * b1));
        mesh.push_back(vertex(b * b0));
    }
}

void Pipeline::Builder::BuildMesh(const Field &field, Entry &entry) {
    GAMELL_PROFILE_SCOPE("Lighting / Visibility Polygon");
    const auto &light = entry.source;
    auto &mesh = entry.mesh;
    mesh.clear();
    m_faces.clear();
    m_cuts.clear();
    m_origin = light.centre;
    m_arc = light.arc;
    m_start = std::remainder(light.angle - m_arc / 2, Tau);
    m_axis = Unit(light.angle);
    m_inverseRadius = 1.f / light.radius;
    const int steps = std::max(16, int(std::ceil(96 * m_arc / Tau)));
    for (int i = 0; i < steps; ++i) { m_cuts.push_back(m_arc * i / steps); }
    m_cuts.push_back(m_arc);
    if (light.shadows) {
        GAMELL_PROFILE_SCOPE("Lighting / Occlusion Query");
        field.Query(light.Bounds(), m_shapes);
        m_stats.candidates += m_shapes.size();
        for (const auto &shape : m_shapes) {
            const Rect &box = shape.bounds;
            const float l = box.left - m_origin.x, r = l + box.width;
            const float t = box.top - m_origin.y, b = t + box.height;
            // A lamp mounted inside a wall ignores its host, not all other blockers.
            // At a boundary, face the outside normally but stop inward-facing rays.
            constexpr float eps = 0.0001f;
            if (l >= 0 || r <= 0) {
                AddFace({l >= 0 ? std::max(eps, l) : std::min(-eps, r), t, b, box.width,
                         shape.transmission, shape.owner, true}, light.radius);
            }
            if (t >= 0 || b <= 0) {
                AddFace({t >= 0 ? std::max(eps, t) : std::min(-eps, b), l, r, box.height,
                         shape.transmission, shape.owner, false}, light.radius);
            }
        }
        m_stats.faces += m_faces.size();
    }
    if (!m_faces.empty()) {
        GAMELL_PROFILE_SCOPE("Lighting / Sort Angles");
        std::sort(m_cuts.begin(), m_cuts.end());
        m_cuts.erase(std::unique(m_cuts.begin(), m_cuts.end()), m_cuts.end());
    }
    // A face can start, stop, or swap depth only at a cut. One midpoint
    // classifies the entire sector. Intersect its endpoints with that SAME
    // plane so a discontinuity never interpolates light through a corner.
    GAMELL_PROFILE_SCOPE("Lighting / Mesh Generation");
    Point a = Unit(m_start);
    m_stats.sectors += m_cuts.size() - 1;
    const float radius = light.radius;
    for (std::size_t i = 1; i < m_cuts.size(); ++i) {
        Point b = i + 1 == m_cuts.size() && m_arc == Tau ? Unit(m_start) : Unit(m_start + m_cuts[i]);
        const Point mid = a + b;
        m_hits.clear();
        float nearest = radius;
        const Face *opaque = nullptr;
        for (const auto &face : m_faces) {
            const float axis = face.vertical ? mid.x : mid.y;
            if (axis * face.plane <= 0) { continue; }
            const float distance = face.plane / axis; // measured in units of the midpoint vector
            const float across = distance * (face.vertical ? mid.y : mid.x);
            if (across < face.lo || across > face.hi) { continue; }
            if (face.transmission > 0) { m_hits.push_back({distance, &face}); }
            else if (distance < nearest) {
                nearest = distance;
                opaque = &face;
            }
        }
        float fromA = 0, fromB = 0, energy = 1;
        const auto depth = [radius](const Face &f, Point ray) {
            const float axis = f.vertical ? ray.x : ray.y;
            if (axis * f.plane <= 0) { return radius; }
            return std::min(radius, f.plane / axis);
        };
        if (!m_hits.empty()) {
            std::sort(m_hits.begin(), m_hits.end(), [](const Hit &x, const Hit &y) {
                return x.distance < y.distance;
            });
            m_owners.clear();
            for (const Hit &hit : m_hits) {
                if (hit.distance >= nearest) { break; }
                const Face &f = *hit.face;
                if (f.owner) {
                    if (std::find(m_owners.begin(), m_owners.end(), f.owner) != m_owners.end()) { continue; }
                    m_owners.push_back(f.owner);
                }
                const float toA = depth(f, a), toB = depth(f, b);
                Emit(mesh, a, b, fromA, fromB, toA, toB, energy);
                fromA = toA;
                fromB = toB;
                energy *= f.transmission;
            }
        }
        float toA = radius, toB = radius;
        if (opaque) {
            // Light the first six pixels of wall as in the original art. Never
            // extend through a thin wall or beyond the end of the hit face.
            const auto end = [&](Point ray) {
                const float d = depth(*opaque, ray);
                const float across = opaque->vertical ? ray.y : ray.x;
                const float exit = across == 0 ? radius : (across > 0 ? opaque->hi : opaque->lo) / across;
                return std::max(d, std::min({radius, exit, d + std::min(6.f, opaque->depth)}));
            };
            toA = end(a);
            toB = end(b);
        }
        Emit(mesh, a, b, fromA, fromB, toA, toB, energy);
        a = b;
    }
}
}
