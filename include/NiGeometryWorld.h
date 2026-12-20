#pragma once

class NiAVObject;
class NiBound;
class NiGeometryData;
class NiObject;
class NiSkinInstance;
class NiTransform;
struct SkinBoneData;

namespace FnvGeometry
{
    void ComputeSkinBound(NiBound& result, const SkinBoneData* bones, unsigned count,
                          NiObject* const* objects, const NiTransform& rootWorld, const NiTransform& skin);
    void UpdateWorldBound(NiAVObject& object, const NiGeometryData* model, const NiSkinInstance* skin);
    void UpdateParticleBound(NiBound& world, const NiBound& model, bool scaleOnly,
                             float scale, const NiTransform& unmodified);
}
