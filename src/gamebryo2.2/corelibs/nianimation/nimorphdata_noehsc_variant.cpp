// NiMorphData: PC 00A41A40 loads legacy per-target keys before the vertex data.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiMorphData.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiFloatInterpolator.h"
#include "../../../../include/MemoryManagerGlobals.h"
#include "../../../../include/NiTrackStream.h"
#include "NiRefObject_inline.h"
#include "fnv_float_track.h"
#include <stdio.h>

inline void NiInterpolator::IncRefCount() { NiRefObject::IncRefCount(); }
inline void NiInterpolator::DecRefCount() { NiRefObject::DecRefCount(); }

// @fnv 0x00a41a40
void NiMorphData::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    NiTrackStream::Read(stream, m_uiNumTargets);
    NiTrackStream::Read(stream, m_uiNumVertsPerTarget);
    unsigned char relative;
    NiTrackStream::Read(stream, relative);
    m_bRelativeTargets = relative == 1;
    m_aMorphTargets = new MorphTarget[m_uiNumTargets];
    for (unsigned int i = 0; i < m_uiNumTargets; ++i)
    {
        auto& target = m_aMorphTargets[i];
        if (stream.m_uiNifFileVersion >= 0x0a010068)
        {
            target.LoadBinary(stream, m_uiNumVertsPerTarget);
            continue;
        }

        unsigned int count, type;
        NiTrackStream::Read(stream, count);
        NiTrackStream::Read(stream, type); // Present even on a zero-key track.
        if (count)
        {
            using Create = void* (__cdecl*)(NiStream&, unsigned);
            using Fill = void (__cdecl*)(void*, unsigned, unsigned char);
            auto* keys = FnvKeys::FloatOp<Create>(FnvKeys::Create, type)(stream, count);
            FnvKeys::FloatOp<Fill>(FnvKeys::Fill, type)(keys, count, FnvKeys::registry.sizes[type]);
            auto* track = new NiFloatInterpolator(nullptr);
            track->SetAnimationKeys(static_cast<TimedAnimationKey*>(keys), count,
                                    static_cast<NiAnimationKey::KeyType>(type));
            target.m_spLegacyInterpolator = track;
            track->Collapse();
        }
        char name[256];
        sprintf_s(name, "MT %d", i);
        target.m_kName = static_cast<const char*>(name);
        auto* verts = static_cast<NiPoint3*>(g_memoryManager.Allocate(m_uiNumVertsPerTarget * sizeof(NiPoint3)));
        for (unsigned int v = 0; v < m_uiNumVertsPerTarget; ++v)
            verts[v].LoadBinary(stream);
        g_memoryManager.Deallocate(target.m_aTargetVerts);
        target.m_aTargetVerts = verts;
    }
}

