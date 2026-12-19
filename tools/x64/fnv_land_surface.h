#pragma once

#include "fnv_land_heights.h"
#include "fnv_tes_metadata.h"
#include <memory>
#include <vector>

namespace FnvTES {
// CPU data for PC 00539500/00535d00. Material IDs are always 32-bit; they
// are not texture pointers. Keep the 8-float shader stride (6 paint layers).
struct LandSurface
{
    static constexpr unsigned Side = 17, Count = Side * Side, Layers = 6;
    struct Point { float x, y, z; };
    struct Color { float r, g, b, a; };
    struct Bounds { Point center, extent; };
    struct Material { unsigned id; bool present; };
    struct Block
    {
        Point positions[Count], normals[Count];
        Color colors[Count];
        Material base, paint[Layers];
        float weights[Count][8];
    };
    Block blocks[4]{};
    Point origin{};
    std::unique_ptr<LandHeights> inherited; // only for streamed parent worlds
    std::vector<unsigned char> collision;

    // PC 0053a630: the first largest weight wins. Index 0 selects the
    // default texture; a nonzero index selects paint[index - 1].
    unsigned MainTexture(unsigned block, unsigned vertex) const
    {
        if (block >= 4 || vertex >= Count)
            return 0;
        const auto& b = blocks[block];
        unsigned winner = 0;
        for (unsigned i = 1; i < Layers; ++i)
            if (b.weights[vertex][i] > b.weights[vertex][winner])
                winner = i;
        const auto& material = winner ? b.paint[winner - 1] : b.base;
        return material.present ? material.id : 0;
    }

    // 005374f0: the four AABBs use world coordinates and independent
    // vertical ranges, not the cell-wide displacement used to store Z.
    bool GetBounds(unsigned q, Bounds& result) const
    {
        if (q >= 4)
            return false;
        const auto& points = blocks[q].positions;
        float low = points[0].z, high = low;
        for (const auto& p : points)
        {
            if (p.z < low) low = p.z;
            if (p.z > high) high = p.z;
        }
        result.center = {origin.x + points[0].x + 1024, origin.y + points[0].y + 1024,
                         origin.z + (low + high) * 0.5f};
        result.extent = {1024, 1024, (high - low) * 0.5f};
        return true;
    }

    // PC 0053b550: keep the preceding square on an exact boundary, even
    // where two blocks meet. The first entry is the off-diagonal corner.
    struct Location
    {
        float x, y, blockX, blockY;
        int column, row, block;
        float u, v;
        int squareX, squareY, quad;
        Point position;
        int nearest, triangle[3];
        bool flip, upper;
    };
    static_assert(sizeof(Location) == 0x50);

    bool Locate(float worldX, float worldY, Location& loc, bool snap = false) const
    {
        const float x = worldX - (origin.x - 2048), y = worldY - (origin.y - 2048);
        if (!(x >= 0 && x <= 4096 && y >= 0 && y <= 4096))
            return false;
        loc.x = x;
        loc.y = y;
        const int sx = int(LandHeights::Square(x)), sy = int(LandHeights::Square(y));
        loc.column = sx / 16;
        loc.row = sy / 16;
        loc.block = loc.quad = loc.column + 2 * loc.row;
        loc.blockX = x - float(loc.column * 2048);
        loc.blockY = y - float(loc.row * 2048);
        loc.squareX = sx % 16;
        loc.squareY = sy % 16;
        loc.u = x - float(sx * 128);
        loc.v = y - float(sy * 128);
        loc.flip = ((sx + sy) & 1) != 0;
        loc.upper = loc.flip ? loc.u + loc.v > 128 : loc.v >= loc.u;
        const int sw = loc.squareY * 17 + loc.squareX;
        loc.triangle[0] = sw + (loc.flip ? (loc.upper ? 18 : 0) : (loc.upper ? 17 : 1));
        loc.triangle[1] = sw + (loc.flip ? 1 : 0);
        loc.triangle[2] = sw + (loc.flip ? 17 : 18);
        float best = -1;
        for (const auto i : loc.triangle)
        {
            const auto& p = blocks[loc.block].positions[i];
            const float dx = p.x - (x - 2048), dy = p.y - (y - 2048);
            const float distance = dx*dx + dy*dy;
            if (best < 0 || distance < best)
            {
                best = distance;
                loc.nearest = i;
                loc.position = {p.x + origin.x, p.y + origin.y, p.z + origin.z};
            }
        }
        return !snap || Locate(loc.position.x, loc.position.y, loc);
    }

    static constexpr unsigned Index(unsigned block, unsigned v)
    {
        return ((block / 2) * 16 + v / Side) * LandHeights::Side + (block % 2) * 16 + v % Side;
    }

    // Shared edges must have identical vertex positions and normals. Paint
    // weights, by contrast, are indexed within each individual block.
    void Build(const LandHeights* heights, int cellX, int cellY, float defaultHeight,
               const unsigned char* normals, const unsigned char* colors)
    {
        origin = {float(cellX) * 4096 + 2048, float(cellY) * 4096 + 2048,
                  heights ? (heights->low + heights->high) * 0.5f : 0.0f};
        for (unsigned q = 0; q < 4; ++q)
        {
            auto& b = blocks[q];
            for (unsigned v = 0; v < Count; ++v)
            {
                const auto i = Index(q, v);
                b.positions[v] = {float(i % 33) * 128 - 2048, float(i / 33) * 128 - 2048,
                                  heights ? heights->values[i] - origin.z : defaultHeight};
                b.normals[v] = {0, 0, 1};
                if (normals)
                {
                    const auto* n = normals + 3 * i;
                    const auto axis = [](int x) { return float(x < 128 ? x : x - 256) / 127.0f; };
                    const float x = axis(n[0]), y = axis(n[1]), z = axis(n[2]);
                    const float length = std::sqrt(x*x + y*y + z*z);
                    if (length > 0)
                        b.normals[v] = {x / length, y / length, z / length};
                }
                if (colors)
                {
                    const auto* c = colors + 3 * i;
                    b.colors[v] = {c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, 1};
                }
                else
                    b.colors[v] = {1, 1, 1, 0};
            }
        }
    }
};

// Parse into temporary state. While indexing forms we only retain heights;
// the second pass expands just the cells selected for streaming.
class LandReader
{
public:
    explicit LandReader(LandSurface* destination) : surface(destination) {}
    std::unique_ptr<LandHeights> heights;
    unsigned flags = 0;

    static bool Known(unsigned tag)
    {
        switch (tag)
        {
        case Tag('D','A','T','A'): case Tag('V','H','G','T'): case Tag('V','N','M','L'):
        case Tag('V','C','L','R'): case Tag('B','T','X','T'): case Tag('A','T','X','T'):
        case Tag('V','T','X','T'): case Tag('M','P','C','D'): return true;
        default: return false;
        }
    }

    bool Add(unsigned tag, const unsigned char* data, unsigned size, bool swap)
    {
        if (size && !data)
            return false;
        const auto read = [swap](const unsigned char* p, unsigned n) {
            return static_cast<unsigned>(ReadInteger(p, n, swap));
        };
        const bool hasLayer = pending;
        pending = false;
        switch (tag)
        {
        case Tag('D','A','T','A'):
            if (seenFlags || size != 4)
                return false;
            seenFlags = true;
            flags = read(data, 4) & ~(8u | 0x400u); // loaded/remapped are runtime state
            break;
        case Tag('V','H','G','T'):
            if (heights)
                return false;
            heights = std::make_unique<LandHeights>();
            return heights->Decode(data, size, swap);
        case Tag('V','N','M','L'):
        case Tag('V','C','L','R'):
        {
            const bool normal = tag == Tag('V','N','M','L');
            bool& seen = normal ? seenNormals : seenColors;
            if (seen || size != 3 * LandHeights::Count)
                return false;
            seen = true;
            if (surface)
                (normal ? normals : colors).assign(data, data + size);
            break;
        }
        case Tag('B','T','X','T'):
        case Tag('A','T','X','T'):
        {
            if (size != 8 || data[4] >= 4)
                return false;
            block = data[4];
            pending = tag == Tag('A','T','X','T');
            layer = pending ? read(data + 6, 2) : 0;
            if (layer >= LandSurface::Layers)
                return false;
            if (surface)
            {
                auto& b = surface->blocks[block];
                auto& material = pending ? b.paint[layer] : b.base;
                if (material.present)
                    return false;
                material = {read(data, 4), true};
            }
            break;
        }
        case Tag('V','T','X','T'):
            if (!hasLayer || size % 8 || size > LandSurface::Count * 8)
                return false;
            for (unsigned i = 0; i < size; i += 8)
            {
                const auto v = read(data + i, 2);
                const auto bits = read(data + i + 4, 4);
                float weight;
                std::memcpy(&weight, &bits, sizeof weight);
                if (v >= LandSurface::Count || !std::isfinite(weight))
                    return false;
                if (surface)
                    surface->blocks[block].weights[v][layer] = weight > 0 ? weight : 0;
            }
            break;
        case Tag('M','P','C','D'):
            if (surface && size)
                surface->collision.assign(data, data + size);
            break;
        }
        return true;
    }

    bool Finish(int x, int y, float defaultHeight)
    {
        if (!seenFlags || bool(flags & 1u) != bool(heights) || bool(flags & 2u) != seenColors)
            return false;
        if (surface)
            surface->Build(heights.get(), x, y, defaultHeight, normals.empty() ? nullptr : normals.data(),
                           colors.empty() ? nullptr : colors.data());
        return true;
    }

private:
    LandSurface* surface;
    std::vector<unsigned char> normals, colors;
    bool seenFlags = false, seenNormals = false, seenColors = false, pending = false;
    unsigned block = 0, layer = 0;
};
} // namespace FnvTES
