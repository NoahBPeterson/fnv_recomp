#include "../../../../include/NiLookAtInterpolator.h"
#include "../../../../include/NiRefObject_inline.h"

// @fnv 0x00a4be20
// pdb: NiLookAtInterpolator::~NiLookAtInterpolator | NiLookAtInterpolator.obj | retail, upstream name already matches, high
NiLookAtInterpolator::~NiLookAtInterpolator()
{
    SetLookAtName(DAT_011f49e0);
    for (int i = 2; i >= 0; --i)
        if (m_aspInterpolators[i])
            m_aspInterpolators[i]->NiRefObject::DecRefCount();
}
