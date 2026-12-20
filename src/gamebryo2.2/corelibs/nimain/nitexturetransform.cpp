// PC Gamebryo texture map transform: streaming, animation and matrix cache.
#include "../../../../include/NiStream.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiTextureTransform.h"
#include "../../../../include/MemoryManager.h"
#include "NiTrigTables.h"

extern MemoryManager g_memoryManager;
extern NiPoint2 DAT_011f4980;

void* TextureMapTransform::operator new(std::size_t size)
{
    return g_memoryManager.Allocate(size);
}
void TextureMapTransform::operator delete(void* memory)
{
    g_memoryManager.Deallocate(memory);
}

// @fnv 0x00a69b00
TextureMapTransform::TextureMapTransform() throw()
    : translate(DAT_011f4980), rotate(0.0f), dirty(true), method(2)
{
    scale.x = scale.y = 1.0f;
    center.x = center.y = 0.5f;
}

// @fnv 0x00a88eb0
TextureMapTransform::TextureMapTransform(const NiPoint2& translation, float angle,
    const NiPoint2& factors, const NiPoint2& pivot, int mode) throw()
    : translate(translation), rotate(angle), scale(factors), center(pivot), method(mode)
{
    UpdateMatrix();
}

// @fnv 0x00a46220
void TextureMapTransform::SetTranslate(const NiPoint2& value)
{
    dirty = dirty || !(translate == value);
    translate = value;
}

// @fnv 0x00a46270
void TextureMapTransform::SetRotate(float value)
{
    dirty = dirty || rotate != value;
    rotate = value;
}

// @fnv 0x00a462b0
void TextureMapTransform::SetScale(const NiPoint2& value)
{
    dirty = dirty || !(scale == value);
    scale = value;
}

// @fnv 0x00a88c60
bool TextureMapTransform::IsDifferent(const TextureMapTransform& other) const
{
    return rotate != other.rotate || !(translate == other.translate) ||
        !(scale == other.scale) || method != other.method || !(center == other.center);
}

static void TexXformSinCos(float angle, float& sine, float& cosine)
{
    // The PC divides double 512.0 by the float at 011AB590, then truncates.
    constexpr float revolution = 6.283185307179586f;
    int index = static_cast<int>(512.0 / revolution * angle) & 0x1ff;
    sine = DAT_011f52e0[index];
    cosine = DAT_011f4ae0[index];
}

// @fnv 0x00a88cd0
void TextureMapTransform::UpdateMatrix()
{
    float fSin, fCos;
    TexXformSinCos(rotate, fSin, fCos);

    switch (method)
    {
    case 0:
        matrix.SetCol(0, fCos * scale.x, fSin * scale.x, 0.0f);
        matrix.SetCol(1, -fSin * scale.y, fCos * scale.y, 0.0f);
        matrix.SetCol(2,
            (fCos * (translate.x - center.x) + (-fSin) * (translate.y - center.y)) + center.x,
            fSin * (translate.x - center.x) + fCos * (translate.y - center.y) + center.y,
            1.0f);
        break;
    case 1:
        matrix.SetCol(0, fCos * scale.x, -fSin * scale.y, 0.0f);
        matrix.SetCol(1, fSin * scale.x, fCos * scale.y, 0.0f);
        matrix.SetCol(2,
            (fSin * (translate.y - center.y) + fCos * (-center.x - translate.x)) * scale.x + center.x,
            (fCos * (translate.y - center.y) - fSin * (-center.x - translate.x)) * scale.y + center.y,
            1.0f);
        break;
    case 2:
        matrix.SetCol(0, fCos * scale.x, -fSin * scale.x, 0.0f);
        matrix.SetCol(1, -fSin * scale.y, -fCos * scale.y, 0.0f);
        matrix.SetCol(2,
            fSin * (1.0f - (translate.y + center.y)) + fCos * (translate.x - center.x) + center.x,
            fSin * (center.x - translate.x) + fCos * (1.0f - (translate.y + center.y)) + center.y,
            1.0f);
        break;
    }
    dirty = false;
}

template <class T> inline unsigned int NiBinaryStream::BinaryRead(T* value, unsigned int count)
{
    unsigned int size = sizeof(T);
    return BinaryRead(value, sizeof(T) * count, &size, 1);
}

template <class T> inline unsigned int WriteBinaryValue(NiBinaryStream* stream, const T* value)
{
    unsigned int size = sizeof(T);
    return stream->BinaryWrite(value, sizeof(T), &size, 1);
}

template <class T> inline void ReadBinaryValue(NiStream& stream, T& value)
{
    stream.m_pkIstr->BinaryRead(&value);
}

// @fnv 0x00a88f00
void TextureMapTransform::LoadBinary(NiStream& stream)
{
    translate.LoadBinary(stream);
    scale.LoadBinary(stream);
    ReadBinaryValue(stream, rotate);
    ReadBinaryValue(stream, method);
    center.LoadBinary(stream);
    dirty = true;
}

// @fnv 0x00a88f80
void TextureMapTransform::SaveBinary(NiStream& stream)
{
    translate.SaveBinary(&stream);
    scale.SaveBinary(&stream);
    WriteBinaryValue(stream.m_pkOstr, &rotate);
    WriteBinaryValue(stream.m_pkOstr, &method);
    center.SaveBinary(&stream);
}
