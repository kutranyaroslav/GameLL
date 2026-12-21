#include "Occlusion.h"
#include "dev/Profiler.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <sstream>
#include <tuple>

namespace Lighting {
namespace {
    // Stamp zero is reserved for absent buckets, including after object removal.
    Id Stamp() {
        static std::atomic<Id> sequence{1};
        return sequence.fetch_add(1, std::memory_order_relaxed);
    }
    bool Valid(Rect r) {
        return r.width > 0 && r.height > 0 && std::abs(r.left) < 1.e8f &&
               std::abs(r.top) < 1.e8f && r.width <= 65536 && r.height <= 65536;
    }
    int Index(float x) { return static_cast<int>(std::floor(x / Field::ChunkSize)); }
    template<class F> void Cells(Rect r, F visit) {
        if (!Valid(r)) { return; }
        const int right = Index(std::nextafter(r.left + r.width, r.left));
        const int bottom = Index(std::nextafter(r.top + r.height, r.top));
        for (int y = Index(r.top); y <= bottom; ++y) {
            for (int x = Index(r.left); x <= right; ++x) { visit(Cell{x, y}); }
        }
    }

    // Only coalesce intervals with an identical orthogonal span. No bounding
    // rectangle around a concave object, which would fill doorways or L shapes.
    void Merge(std::vector<Shape> &shapes, bool vertical) {
        auto key = [vertical](const Shape &s) {
            const Rect r = s.bounds;
            return std::make_tuple(s.transmission, s.owner, vertical ? r.left : r.top,
                vertical ? r.width : r.height, vertical ? r.top : r.left, vertical ? r.height : r.width);
        };
        std::sort(shapes.begin(), shapes.end(), [&](const Shape &a, const Shape &b) { return key(a) < key(b); });
        std::size_t count = 0;
        for (const auto &s : shapes) {
            if (count && (s.transmission == 0 || s.owner)) {
                auto &prev = shapes[count - 1];
                auto &a = prev.bounds;
                const auto &b = s.bounds;
                if (prev.transmission == s.transmission && prev.owner == s.owner) {
                    if (!vertical && a.top == b.top && a.height == b.height && b.left <= a.left + a.width &&
                        b.left + b.width - a.left <= 65536) {
                        a.width = std::max(a.width, b.left + b.width - a.left);
                        continue;
                    }
                    if (vertical && a.left == b.left && a.width == b.width && b.top <= a.top + a.height &&
                        b.top + b.height - a.top <= 65536) {
                        a.height = std::max(a.height, b.top + b.height - a.top);
                        continue;
                    }
                }
            }
            shapes[count++] = s;
        }
        shapes.resize(count);
    }
}

bool Material::Parse(const std::string &tail) {
    std::istringstream input(tail);
    std::string token;
    while (input >> token && token != "Shadow") {}
    if (token != "Shadow") { return true; }
    Material parsed;
    if (!(input >> token)) { return false; }
    if (token == "off") { parsed.policy = Policy::None; }
    else {
        parsed.policy = Policy::Explicit;
        do {
            Shape s;
            auto &r = s.bounds;
            if (token != "rect" || !(input >> r.left >> r.top >> r.width >> r.height >> s.transmission)
                || !Valid(r) || !(s.transmission >= 0 && s.transmission <= 1)) { return false; }
            parsed.local.push_back(s);
        } while (input >> token);
    }
    *this = std::move(parsed);
    return true;
}

void Material::Append(std::vector<Shape> &out, Point origin, bool solid, Rect collider, Id owner) const {
    if (policy == Policy::Legacy && solid) {
        out.push_back({{origin + collider.getPosition(), collider.getSize()}});
    } else if (policy == Policy::Explicit) {
        for (const auto &s : local) {
            if (s.transmission < 1) {
                out.push_back({{origin + s.bounds.getPosition(), s.bounds.getSize()}, s.transmission, owner});
            }
        }
    }
}

void Field::Reindex(Grid &grid, const std::vector<Shape> &shapes) {
    Grid next;
    for (const auto &s : shapes) {
        if (s.transmission >= 0 && s.transmission < 1) {
            Cells(s.bounds, [&](Cell c) { next[c].shapes.push_back(s); });
        }
    }
    for (auto &[key, bucket] : next) {
        const auto old = grid.find(key);
        if (old != grid.end() && old->second.shapes == bucket.shapes) {
            bucket.version = old->second.version;
        } else {
            bucket.version = Stamp();
            m_dirtyShapes += bucket.shapes.size();
            m_dirty.push_back(key);
        }
    }
    for (const auto &pair : grid) {
        if (!next.count(pair.first)) {
            m_dirty.push_back(pair.first);
            m_dirtyShapes += pair.second.shapes.size();
        }
    }
    grid.swap(next);
    m_version = Stamp();
}

void Field::ReplaceStatic(std::vector<Shape> shapes) {
    GAMELL_PROFILE_SCOPE("Shadows / Static Occluders");
    shapes.erase(std::remove_if(shapes.begin(), shapes.end(), [](const Shape &s) {
        return !Valid(s.bounds) || !(s.transmission >= 0 && s.transmission < 1);
    }), shapes.end());
    const auto initial = shapes.size();
    {
        GAMELL_PROFILE_SCOPE("Shadows / Geometry Merge");
        for (auto &s : shapes) { if (s.transmission == 0) { s.owner = 0; } }
        Merge(shapes, false);
        Merge(shapes, true);
    }
    m_merged = initial - shapes.size();
    if (shapes == m_static) { return; }
    m_static = std::move(shapes);
    Reindex(m_fixed, m_static);
}

void Field::ReplaceDynamic(const std::vector<Shape> &shapes) {
    if (m_dynamic == shapes) { return; }
    GAMELL_PROFILE_SCOPE("Shadows / Dynamic Occluders");
    m_dynamic = shapes;
    Reindex(m_mobile, m_dynamic);
}

void Field::Clear() {
    m_fixed.clear();
    m_mobile.clear();
    m_dynamic.clear();
    m_static.clear();
    Acknowledge();
    m_merged = 0;
    m_version = Stamp();
}

bool Field::Match(Rect bounds, std::vector<Id> &versions) const {
    GAMELL_PROFILE_SCOPE("Shadows / Cache Lookup");
    bool same = true;
    std::size_t cursor = 0;
    Cells(bounds, [&](Cell key) {
        for (const auto *grid : {&m_fixed, &m_mobile}) {
            const auto it = grid->find(key);
            const Id stamp = it == grid->end() ? 0 : it->second.version;
            if (cursor == versions.size()) { versions.push_back(stamp); same = false; }
            else if (versions[cursor] != stamp) { versions[cursor] = stamp; same = false; }
            ++cursor;
        }
    });
    same = same && versions.size() == cursor;
    versions.resize(cursor);
    return same;
}

void Field::Query(Rect bounds, std::vector<Shape> &out) const {
    GAMELL_PROFILE_SCOPE("Shadows / Spatial Query");
    out.clear();
    Cells(bounds, [&](Cell key) {
        for (const auto *grid : {&m_fixed, &m_mobile}) {
            const auto it = grid->find(key);
            if (it == grid->end()) { continue; }
            for (const auto &shape : it->second.shapes) {
                Rect overlap;
                // Process spanning shapes exactly once, in the first overlapping cell.
                if (bounds.intersects(shape.bounds, overlap) &&
                    Index(overlap.left) == key.x && Index(overlap.top) == key.y) { out.push_back(shape); }
            }
        }
    });
}
}
