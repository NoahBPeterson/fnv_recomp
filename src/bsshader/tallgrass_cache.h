#pragma once

#include "../../include/MemoryManager.h"

template <class T> class NiPointer;
template <class T> class NiTPointerAllocator;
template <class A, class K, class V> class NiTMapBase;

// pdb: class TallGrassShaderProperty, size 0x98 (here 0x1), bases: BSShaderLightingProperty, 6 members
class TallGrassShaderProperty
{
  public:
    class TallGrassCacheData;
    static unsigned long GetCacheIdentifier();
    __declspec(noalias) static NiTMapBase<NiTPointerAllocator<unsigned int>, unsigned long,
                                          TallGrassCacheData*>* GetCacheDataMap();
    static void RemoveAllGrass();
    class GeometryCacheEntry;
    __declspec(noalias) static NiTMapBase<NiTPointerAllocator<unsigned int>, const char*,
                                          NiPointer<GeometryCacheEntry> >* GetGeometryCacheMap();
    static void ClearCaches();
};
