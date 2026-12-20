// PC 00fb58f0 / 00fb6050 / 00fb5c70 / 00fb5c20. These are the data
// descriptors, not the NiGeometry, NiTriShape or NiTriStrips scene nodes.
#include "NiRTTI.h"
#include "NiTriShapeData.h"
#include "NiTriStripsData.h"

const NiRTTI NiGeometryData::ms_kRTTI("NiGeometryData", &NiObject::ms_RTTI);
const NiRTTI NiTriBasedGeomData::ms_kRTTI("NiTriBasedGeomData", &NiGeometryData::ms_kRTTI);
const NiRTTI NiTriShapeData::ms_kRTTI("NiTriShapeData", &NiTriBasedGeomData::ms_kRTTI);
const NiRTTI NiTriStripsData::ms_kRTTI("NiTriStripsData", &NiTriBasedGeomData::ms_kRTTI);

// @fnv 0x00a67bf0
const NiRTTI* NiGeometryData::GetRTTI() const { return &ms_kRTTI; }

// @fnv 0x00a8a9f0
const NiRTTI* NiTriBasedGeomData::GetRTTI() const { return &ms_kRTTI; }

// @fnv 0x00a7b860
const NiRTTI* NiTriShapeData::GetRTTI() const { return &ms_kRTTI; }
