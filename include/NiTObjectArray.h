#ifndef FNV64_NITOBJECTARRAY_H
#define FNV64_NITOBJECTARRAY_H

#include "NiTArray.h"

// Gamebryo 2.2 NiTArray.h. RTTI: NiTObjectArray<T> : NiTArray<T, NiTNewInterface<T> >, one vftable slot (its own destructor,
// e.g. NiTObjectArray<Animation *> vftable 0x01082808 -> 0x00869c90), no data members of its own.
template <class T> class NiTObjectArray : public NiTArray<T, NiTNewInterface<T> >
{
  public:
    NiTObjectArray(unsigned int uiMaxSize = 0, unsigned int uiGrowBy = 1);
    // no user-declared destructor (Gamebryo declares none): the implicit virtual one, e.g. 0x00869c90 -> 0x00869cc0, calls
    // ~NiTArray without storing a vftable, which a user-declared one would
};

#ifdef FNV64_NITARRAY_INLINE_BODIES
template <class T>
inline NiTObjectArray<T>::NiTObjectArray(unsigned int uiMaxSize, unsigned int uiGrowBy)
    : NiTArray<T, NiTNewInterface<T> >(uiMaxSize, uiGrowBy)
{
}
#endif
#endif
