// PC NiShader table 0109F584. These defaults are for the base class only:
// D3D shaders have distinct implementations even where some slots are folded.
#include "NiShader.h"
#include "NiShaderRTTI.h"

// @fnv 0x00a8f440
NiShader::NiShader() : m_uiImplementation(0), m_bInitialized(false) {}

// @fnv 0x00a8f490
// 00a8f4d0 is the corresponding scalar deleting destructor.
NiShader::~NiShader() = default;

// @fnv 0x00a8f480
const NiRTTI* NiShader::GetRTTI() const { return &NiShaderTypes::NiShader; }

// PC slots 3..17 all return null (00e7cd40).
NiNode* NiShader::IsNiNode() { return nullptr; }
BSFadeNode* NiShader::IsFadeNode() { return nullptr; }
BSMultiBoundNode* NiShader::IsMultiBoundNode() { return nullptr; }
NiGeometry* NiShader::IsGeometry() { return nullptr; }
NiTriBasedGeom* NiShader::IsTriBasedGeometry() { return nullptr; }
NiTriStrips* NiShader::IsTriStrips() { return nullptr; }
NiTriShape* NiShader::IsTriShape() { return nullptr; }
BSSegmentedTriShape* NiShader::IsSegmentedTriShape() { return nullptr; }
BSResizableTriShape* NiShader::IsResizableTriShape() { return nullptr; }
NiParticles* NiShader::IsParticlesGeom() { return nullptr; }
NiLines* NiShader::IsLineGeometry() { return nullptr; }
bhkNiCollisionObject* NiShader::IsBhkNiCollisionObject() { return nullptr; }
bhkBlendCollisionObject* NiShader::IsBhkBlendCollisionObject() { return nullptr; }
bhkRigidBody* NiShader::IsBhkRigidBody() { return nullptr; }
bhkLimitedHingeConstraint* NiShader::IsBhkLimitedHingeConstraint() { return nullptr; }

// @fnv 0x00b79d70
bool NiShader::IsInitialized() { return m_bInitialized; }

// @fnv 0x00a8f3d0
bool NiShader::Initialize()
{
    m_bInitialized = true;
    return true;
}

// Slot 20 (00aa09d0) accepts any geometry.
bool NiShader::SetupGeometry(NiGeometry*) { return true; }

// @fnv 0x00a8f3e0
unsigned int NiShader::GetGeometryRenderCount(NiGeometry*, const NiSkinInstance*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

unsigned int NiShader::SetupGeometryShader(NiGeometry*, const NiSkinInstance*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

unsigned int NiShader::UpdateGeometryEffects(NiGeometry*, const NiSkinInstance*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

// @fnv 0x00a8f3f0
unsigned int NiShader::RenderPartitionedSkinGeometry(NiGeometry*, const NiSkinInstance*, const NiSkinPartition::Partition*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

unsigned int NiShader::SetupTransformationsAlt(NiGeometry*, const NiSkinInstance*, const NiSkinPartition::Partition*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

unsigned int NiShader::RenderPartitionedGeometry(NiGeometry*, const NiSkinInstance*, const NiSkinPartition::Partition*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

// @fnv 0x00a8f400
NiGeometryBufferData* NiShader::vPrepareGeometryForRendering(NiGeometry*, const NiSkinPartition::Partition*,
    NiGeometryBufferData*, const NiPropertyState*)
{
    return nullptr;
}

unsigned int NiShader::GetGeometryPassCount(NiGeometry*, const NiSkinInstance*, const NiSkinPartition::Partition*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

unsigned int NiShader::RenderUnpartitionedGeometry(NiGeometry*, const NiSkinInstance*,
    NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&)
{
    return 0;
}

// Slots 30..35 only pop the arguments (00a89af0 and 00d070a0).
void NiShader::SetupTextures(NiPropertyState*) {}
void NiShader::UpdateConstants(NiPropertyState*) {}
void NiShader::SetBlendAlpha(NiPropertyState*) {}
void NiShader::SetTestAlpha(NiPropertyState*) {}
void NiShader::PreRenderSetup(NiPropertyState*, bool) {}
void NiShader::PostRenderSetup(NiPropertyState*) {}

int NiShader::HasPasses() { return 0; }
int NiShader::GetMaxPasses() { return 0; }
bool NiShader::StreamCanSkip() { return false; }

// @fnv 0x00a8f410
NiShaderDeclaration* NiShader::BuildShaderDeclaration(unsigned int, unsigned int) { return nullptr; }

// Both reference parameters in slots 40 and 43 are left untouched.
bool NiShader::GetNextPass(unsigned int&) { return false; }

// @fnv 0x00a8f420
bool NiShader::SetAlphaBlend(unsigned int, bool, bool, NiAlphaProperty::AlphaFunction,
    bool, NiAlphaProperty::AlphaFunction)
{
    return false;
}

bool NiShader::SetUsesNiRenderState(bool) { return false; }
bool NiShader::BindGPUProgram(unsigned int, NiGPUProgram*, unsigned int&) { return false; }
NiShaderConstantMap* NiShader::CreateShaderConstantMap(unsigned int, unsigned int) { return nullptr; }

// @fnv 0x00a8f430
bool NiShader::ResolveSamplerId(unsigned int, unsigned int&, const NiFixedString&, const NiFixedString&, unsigned int)
{
    return false;
}

void* NiShader::GetShaderInstanceDesc() { return nullptr; }
