#pragma once

class NiAVObject;

// PC 00CB9650: operates on the supplied scene and descends through its nodes.
void __cdecl bhkForceController_RemoveForce(NiAVObject* object);
