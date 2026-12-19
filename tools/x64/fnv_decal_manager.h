#pragma once
#include "NiPointer.h"
#include <list>

class BSRenderedTexture;
class BSTempEffectSimpleDecal;
class BSShaderAccumulator;
class NiCamera;
class NiRefObject;
struct ImpactData;
namespace DecalAdd { struct DecalRequest; }

// 0x004a2c70 writes count, finished, impact, particle reference in that
// order. The impact is borrowed, but the particle reference is retained.
struct BGSDecalEmitter
{
    int remaining;
    bool finished = false;
    ImpactData* impact;
    NiPointer<NiRefObject> particle;
    BGSDecalEmitter(NiRefObject* data, ImpactData* hit, int count)
        : remaining(count), impact(hit), particle(data) {}
    void BGSDecalEmitter_Update();
};

class BGSDecalManager
{
public:
    NiPointer<BSRenderedTexture> m_pDecalRenderTexture;
    bool m_bDecalRenderingEnabled = false;
    std::list<NiPointer<BSTempEffectSimpleDecal>> m_kSimpleDecalList;
    std::list<BGSDecalEmitter*> BGSDecalEmitterList;
    NiPointer<BSShaderAccumulator> m_spShaderAccumulator;
    NiPointer<NiCamera> m_pDecalCamera;

    using DecalRequest = DecalAdd::DecalRequest;
    BGSDecalManager();
    ~BGSDecalManager();
    static BGSDecalManager* GetInstance();
    void ClearPendingQueries();
    void UpdateSimpleDecals();
    void UpdateDecalEmitters();
    void RemoveDecal(BSTempEffectSimpleDecal*);
    void BGSDecalManager_AddGeometryDecalRecurse(DecalRequest*);
    void BGSDecalManager_AddProjectedDecalRecurse(DecalRequest*);
};
void __fastcall BGSDecalManager_UpdateDecals(BGSDecalManager*);
