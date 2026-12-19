#pragma once

#include "NiTMapStorage.inl"

// Emit the derived policy (including its vtable and the base construction
// path) and just the verified operations. A whole-base instantiation would
// also request unrelated members such as Resize.
template <class K, class V>
using NiScalarMapBase = NiTMapBase<DFALL<NiTMapItem<K, V>>, K, V>;

#define FNV_INSTANTIATE_SCALAR_MAP(K, V)                                   \
    template class NiTMap<K, V>;                                           \
    template bool NiScalarMapBase<K, V>::GetAt(K, V&) const;                \
    template void NiScalarMapBase<K, V>::SetAt(K, V);                       \
    template bool NiScalarMapBase<K, V>::RemoveAt(K);                       \
    template void NiScalarMapBase<K, V>::RemoveAll();                       \
    template void* NiScalarMapBase<K, V>::GetFirstPos() const;              \
    template void NiScalarMapBase<K, V>::GetNext(void*&, K&, V&) const
