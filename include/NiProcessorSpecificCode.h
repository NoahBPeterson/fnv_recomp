#pragma once

class NiMatrix3;
class NiPoint3;
class NiTransform;

namespace NiProcessorSpecificCode
{
    using PointTransform = void (__cdecl*)(unsigned short, const NiPoint3*, NiPoint3*, const NiTransform*);
    using VectorTransform = void (__cdecl*)(unsigned short, const NiPoint3*, NiPoint3*, const NiMatrix3*);

    // The two dispatch slots are valid even before NiMainSDM initializes.
    extern PointTransform TransformPoints;
    extern VectorTransform TransformVectors;
    extern int processor;
    extern bool identified;
}

void __cdecl NiProcessorSpecificCode_IdentifyProcessor();
void __cdecl NiProcessorSpecificCode_OptimizeMainEngineForProcessor();
void __cdecl NiProcessorSpecificCode_SetPointTransformFunction(NiProcessorSpecificCode::PointTransform);
void __cdecl NiProcessorSpecificCode_SetVectorTransformFunction(NiProcessorSpecificCode::VectorTransform);
void __cdecl NiProcessorSpecificCode_TransformPointsBasic(unsigned short, const NiPoint3*, NiPoint3*, const NiTransform*);
void __cdecl NiProcessorSpecificCode_TransformVectorsBasic(unsigned short, const NiPoint3*, NiPoint3*, const NiMatrix3*);
void __cdecl NiTransformPointsPentium(unsigned short, const NiPoint3*, NiPoint3*, const NiTransform*);
void __cdecl NiTransformVectorsPentium(unsigned short, const NiPoint3*, NiPoint3*, const NiMatrix3*);
