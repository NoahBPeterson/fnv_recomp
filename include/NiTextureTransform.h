#pragma once

#include <cstddef>
#include "NiPoint2.h"

// NiTextureTransform in the PC game. Maps own this object. The stream
// contains eight scalar components, never the dirty bit or cached matrix.
class TextureMapTransform
{
  public:
    struct Matrix
    {
        float m[3][3];
        void SetCol(unsigned column, float x, float y, float z)
        {
            m[0][column] = x;
            m[1][column] = y;
            m[2][column] = z;
        }
    };

    NiPoint2 translate;
    float rotate;
    NiPoint2 scale;
    NiPoint2 center;
    bool dirty;
    Matrix matrix;
    int method;

    TextureMapTransform() throw();
    TextureMapTransform(const NiPoint2& translation, float angle, const NiPoint2& factors,
                        const NiPoint2& pivot, int mode) throw();
    static void* operator new(std::size_t size);
    static void operator delete(void* memory);
    static void* operator new(std::size_t, void* memory) noexcept { return memory; }

    void LoadBinary(NiStream& stream);
    void SaveBinary(NiStream& stream);
    void SetTranslate(const NiPoint2& value);
    void SetRotate(float value);
    void SetScale(const NiPoint2& value);
    bool IsDifferent(const TextureMapTransform& other) const;
    void UpdateMatrix();
    Matrix& GetMatrix()
    {
        if (dirty)
            UpdateMatrix();
        return matrix;
    }
};
static_assert(sizeof(TextureMapTransform) == 0x48);
static_assert(offsetof(TextureMapTransform, rotate) == 0x08);
static_assert(offsetof(TextureMapTransform, scale) == 0x0c);
static_assert(offsetof(TextureMapTransform, center) == 0x14);
static_assert(offsetof(TextureMapTransform, dirty) == 0x1c);
static_assert(offsetof(TextureMapTransform, matrix) == 0x20);
static_assert(offsetof(TextureMapTransform, method) == 0x44);
