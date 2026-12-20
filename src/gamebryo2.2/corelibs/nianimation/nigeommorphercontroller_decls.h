#ifndef FNV_NIGEOMMORPHERCONTROLLER_DECLS_H
#define FNV_NIGEOMMORPHERCONTROLLER_DECLS_H

#include "../../../../include/NiGeomMorpherController.h"

inline void NiInterpolator::DecRefCount()
{
    NiRefObject::DecRefCount();
}

__declspec(nothrow) __forceinline NiGeomMorpherController::InterpItem::~InterpItem()
{
}

#endif
