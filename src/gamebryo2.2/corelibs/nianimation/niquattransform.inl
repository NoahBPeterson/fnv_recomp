#include "../../../../include/NiQuatTransform.h"

#include <float.h>

// @fnv 0x00494260
// The PC invalid point, quaternion (initialized at 0x00fb4b60), and scale
// all contain the same sentinel. No retail constant storage is needed.
NiQuatTransform::NiQuatTransform()
    : m_kTranslate(-FLT_MAX), y(-FLT_MAX), z(-FLT_MAX),
      m_kRotate(-FLT_MAX), qy(-FLT_MAX), qz(-FLT_MAX), qw(-FLT_MAX),
      m_fScale(-FLT_MAX)
{}
// @fnv 0x00a39180
bool NiQuatTransform::IsInvalid() const
{
    return m_fScale == -3.4028234663852886e+38 && qy == -3.4028234663852886e+38 && m_kTranslate == -3.4028234663852886e+38;
}

