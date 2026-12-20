#pragma once

class NiObject;
class NiRTTI;

// The PC wrappers accept a null object. DynamicCast walks parent types;
// IsExactKindOf checks only the descriptor the object's virtual method returns.
NiObject* __cdecl NiObject_DynamicCast(const NiRTTI* type, NiObject* object);
bool __cdecl NiObject_IsExactKindOf(const NiRTTI* type, const NiObject* object);
