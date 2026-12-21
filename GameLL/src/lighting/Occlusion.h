#pragma once
#include <SFML/Graphics/Rect.hpp>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Lighting {
using Id = std::uint64_t;
using Rect = sf::FloatRect;
using Point = sf::Vector2f;

// Owner 0 denotes an anonymous shape. Nonzero owners transmit once per ray,
// even when several component rectangles overlap.
struct Shape {
    Rect bounds;
    float transmission = 0.f;
    Id owner = 0;
    bool operator==(const Shape &b) const {
        return bounds == b.bounds && transmission == b.transmission && owner == b.owner;
    }
};

enum class Policy { Legacy, None, Explicit };
struct Material {
    Policy policy = Policy::Legacy;
    std::vector<Shape> local;
    // Optional tileset suffix: Shadow off | Shadow rect x y w h transmission
    bool Parse(const std::string &tail);
    void Append(std::vector<Shape> &out, Point origin, bool solid, Rect collider, Id owner) const;
};

struct Cell {
    int x, y;
    bool operator==(const Cell &b) const { return x == b.x && y == b.y; }
};
struct HashCell {
    std::size_t operator()(Cell c) const {
        return std::hash<Id>{}((Id(std::uint32_t(c.x)) << 32) | std::uint32_t(c.y));
    }
};

class Field {
public:
    static constexpr int ChunkSize = 256;
    // Static is replaced on a map edit. Dynamic is an ECS snapshot without pointers.
    void ReplaceStatic(std::vector<Shape> shapes);
    void ReplaceDynamic(const std::vector<Shape> &shapes);
    void Clear();
    void Query(Rect bounds, std::vector<Shape> &out) const;
    bool Match(Rect bounds, std::vector<Id> &versions) const;
    const std::vector<Shape> &Static() const { return m_static; }
    const std::vector<Shape> &Dynamic() const { return m_dynamic; }
    std::size_t Merged() const { return m_merged; }
    const std::vector<Cell> &Dirty() const { return m_dirty; }
    void Acknowledge() { m_dirty.clear(); m_dirtyShapes = 0; }
    Id Version() const { return m_version; }
    std::size_t DirtyShapes() const { return m_dirtyShapes; }
private:
    struct Bucket {
        std::vector<Shape> shapes;
        Id version = 0;
    };
    using Grid = std::unordered_map<Cell, Bucket, HashCell>;
    void Reindex(Grid &grid, const std::vector<Shape> &shapes);
    Grid m_fixed, m_mobile;
    std::vector<Shape> m_static, m_dynamic;
    std::vector<Cell> m_dirty;
    Id m_version = 0;
    std::size_t m_merged = 0;
    std::size_t m_dirtyShapes = 0;
};
}
