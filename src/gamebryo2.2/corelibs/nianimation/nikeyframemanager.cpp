// gamebryo2.2/corelibs/nianimation/nikeyframemanager.cpp: NiGeomMorpherController (1 function)

#include "../../../../include/NiGeomMorpherController.h"

// @fnv 0x008d3ed0
// pdb: NiGeomMorpherController::GetNumTargets | Character.obj | debug, upstream name already matches, high
unsigned int NiGeomMorpherController::GetNumTargets() const
{
    const auto* data = m_spMorphData.m_pObject;
    return data ? data->m_uiNumTargets : 0;
}
