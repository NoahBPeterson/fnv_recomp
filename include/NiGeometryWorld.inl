#include "NiGeometryWorld.h"
#include "NiGeometryData.h"
#include "NiSkinBoneData.h"
#include "NiSkinData.h"
#include "NiSkinInstance.h"
#include "NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(NiSkinInstance_root, offsetof(NiSkinInstance, m_pRootParent), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(NiSkinInstance_bones, offsetof(NiSkinInstance, m_ppBones), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(NiSkinData_transform, offsetof(NiSkinData, m_kSkinTransform), 0x0c, 0x18);
FNV_NI_LAYOUT_CHECK(NiSkinData_bones, offsetof(NiSkinData, m_pBoneData), 0x40, 0x50);
FNV_NI_LAYOUT_CHECK(NiSkinData_count, offsetof(NiSkinData, m_uiBoneCount), 0x44, 0x58);

namespace
{
NiBound BoneSphere(const SkinBoneData& bone)
{
    const NiSphere& source = bone.m_kBound;
    NiBound bound;
    bound.m_kCenter.x = source.m_kCenter;
    bound.m_kCenter.y = source.y;
    bound.m_kCenter.z = source.z;
    bound.m_fRadius = source.m_fRadius;
    return bound;
}
}

void FnvGeometry::ComputeSkinBound(NiBound& result, const SkinBoneData* bones, unsigned count,
                                    NiObject* const* objects, const NiTransform& rootWorld, const NiTransform& skin)
{
    // A86530 always transforms bone zero. Only subsequent bones with scale
    // exactly one take the PC path that omits rotation.
    result.Update(BoneSphere(bones[0]), static_cast<const NiAVObject*>(objects[0])->m_kWorld);
    for (unsigned i = 1; i < count; ++i)
    {
        const NiTransform& world = static_cast<const NiAVObject*>(objects[i])->m_kWorld;
        NiBound next = BoneSphere(bones[i]);
        if (world.m_fScale == 1.0f)
            next.m_kCenter += world.m_Translate;
        else
            next.Update(next, world);
        result.Merge(&next);
    }
    NiTransform inverse;
    rootWorld.InvertTransform(inverse);
    result.TransformPoint(skin * inverse);
}

// @fnv 0x00a86530 - the skin instance owns the root and bone references.
void NiSkinInstance::UpdateModelBound(NiBound& result) const
{
    const auto* data = static_cast<const NiSkinData*>(m_pSkinData.m_pObject);
    const auto* root = static_cast<const NiAVObject*>(m_pRootParent);
    FnvGeometry::ComputeSkinBound(result, data->m_pBoneData, data->m_uiBoneCount,
                                  m_ppBones, root->m_kWorld, data->m_kSkinTransform);
}

void FnvGeometry::UpdateWorldBound(NiAVObject& object, const NiGeometryData* model, const NiSkinInstance* skin)
{
    // Take a copy even when GetBoundingVolume returns the shared default.
    const NiBound previous = object.GetBoundingVolume();
    if ((object.m_uFlags & 0x82000u) != 0x80000u && previous.m_fRadius != 0.0f)
        return;
    object.EnsureWorldBound();
    NiBound& world = object.GetBoundingVolume();
    if (skin)
    {
        skin->UpdateModelBound(world);
        world.TransformPoint(object.m_kWorld);
    }
    else
        world.Update(model->m_kBound, object.m_kWorld);

    // A80710 never enables this bit on a previously unmarked object.
    if ((object.m_uFlags & 0x400000u) && !(world == previous))
        object.m_uFlags &= ~0x400000u;
}

void FnvGeometry::UpdateParticleBound(NiBound& world, const NiBound& model, bool scaleOnly,
                                       float scale, const NiTransform& unmodified)
{
    if (scaleOnly)
    {
        world.m_kCenter = model.m_kCenter;
        world.m_kCenter *= scale;
        world.m_fRadius = model.m_fRadius * scale;
    }
    else
        world.Update(model, unmodified);
}
