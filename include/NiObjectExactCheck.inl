#pragma once
#include "NiObject.h"
#include "NiObjectTypeChecks.h"

// @fnv 0x0045bad0
// src: XBOX_PDB 0x0045bad0
// pdb: NiObject::IsExactKindOf | ModelLoader.obj | retail, upstream name already matches, high
// pdb params: pkRTTI, pkObject
bool __cdecl NiObject_IsExactKindOf(const NiRTTI* pkRTTI, const NiObject* pkObject)
{
    return pkObject && pkObject->IsExactKindOf(pkRTTI);
}
