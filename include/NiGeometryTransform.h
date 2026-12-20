#pragma once

class NiGeometryData;
class NiTransform;
class NiMatrix3;
class NiPoint3;

namespace FnvGeometry
{
    void ApplyTransform(NiGeometryData& data, const NiTransform& local,
                        const NiMatrix3& rotation, const NiPoint3& translation, bool onLeft);
}
