#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../include/NiAVObjectPropertyLink.h"
#include "../../include/NiAlphaProperty.h"

// @fnv 0x00439410
// PC: check the property type, then insert at the head of the object's list.
// The old per-file declarations all refer to this same entry point.
void NiAVObject::AttachProperty(NiObject* object)
{
    auto* property = static_cast<NiProperty*>(object);
    if (property && property->GetType() < NiProperty::COUNT)
        AddPropertyLink(*this, *property);
}

void NiAVObject::AttachProperty(NiAlphaProperty* property)
{
    AttachProperty(static_cast<NiObject*>(property));
}

void NiAVObject::NiAVObject_AttachProperty(void* property)
{
    AttachProperty(static_cast<NiObject*>(property));
}
