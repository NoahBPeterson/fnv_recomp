#pragma once
#include "NiRTTI.h"

class NiAVObject;
class NiPoint3;
class NiCollisionObject;
class hkpWorldObject;
class hkpAllCdPointCollector;

namespace FnvCollision {
unsigned int LandMaterial(const NiPoint3&);
const NiRTTI* BaseType();
const NiRTTI* ObjectType();
NiCollisionObject* FromWorldObject(const hkpWorldObject*);
NiAVObject* SceneObject(const hkpWorldObject*);
NiAVObject* PhantomScene(const hkpWorldObject*);
NiCollisionObject* RigidCollision(const hkpWorldObject*);
NiAVObject* LandParent(const NiPoint3&);

struct DecalHit {
    float position[3];
    float normal[3];
};
NiAVObject* DecalObject(const hkpAllCdPointCollector*, int index, DecalHit&);

// Matching declarations may type the key as an unrelated mutable pointer.
// They use only its identity; never copy a tag or its bytes into a new object.
template<class Key>
Key LegacyKey(const NiRTTI* tag)
{
    return reinterpret_cast<Key>(const_cast<NiRTTI*>(tag));
}
}
