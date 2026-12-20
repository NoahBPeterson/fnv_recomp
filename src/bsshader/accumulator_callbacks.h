#pragma once

class BSShaderAccumulator;
class NiGeometry;
class NiPropertyState;
class BSShaderProperty;
class NiShader;

// PC 0xb63f10 pushes shader, shader property, property state, geometry,
// accumulator. Even modes that ignore some inputs use this same ABI.
using RegisterShaderObject = bool __cdecl(BSShaderAccumulator*, NiGeometry*, NiPropertyState*,
                                          BSShaderProperty*, NiShader*);
using FinishShaderPass = void __cdecl(BSShaderAccumulator*);

RegisterShaderObject ProcessCommands;
RegisterShaderObject InsertNodeAtHead;
RegisterShaderObject ThisCall_Ret1;
RegisterShaderObject AccumulateRenderPasses;
RegisterShaderObject Object_ProcessAndReturnValue_00b64440;
RegisterShaderObject AddEntriesToAccumulator;
RegisterShaderObject BSShaderAccumulator_RegisterObject_ConstAlpha;
FinishShaderPass BSShaderAccumulator_FinishAccumulating_Standard;
FinishShaderPass RenderAccumulationPasses;
FinishShaderPass BSShaderAccumulator_FinishAccumulating_Interface;
FinishShaderPass BSShaderAccumulator_FinishAccumulating_WaterDepth;
namespace fnv_00b65ae0 { FinishShaderPass BSShaderAccumulator_FinishAccumulating_Standard_PreResolveDepth; }
namespace fnv_00b65c60 { FinishShaderPass BSShaderAccumulator_FinishAccumulating_Standard_PostResolveDepth; }

namespace ShaderCallbacks
{
    constexpr unsigned ModeCount = 16;
    extern RegisterShaderObject* registration[ModeCount];
    extern FinishShaderPass* finish[ModeCount];
    extern RegisterShaderObject* currentRegistration;
    extern FinishShaderPass* currentFinish;
    void Initialize();
}
