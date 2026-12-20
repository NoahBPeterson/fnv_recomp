// gamebryo2.2/corelibs/nimain/nidynamiceffect_decls.h: stream and pool helpers
#ifndef FNV_NIDYNAMICEFFECT_DECLS_H
#define FNV_NIDYNAMICEFFECT_DECLS_H

#include "../../../../include/NiDynamicEffect.h"
#include "../../../../include/NiTListItem.h"

template <class T> inline void ReadBinaryValue(NiStream& stream, T& value)
{
    stream.m_pkIstr->Read(&value, sizeof(T));
}
#endif
