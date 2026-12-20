#pragma once

#include "NiTransformController.h"

// The legacy constructor is still unresolved. Do not substitute the unrelated
// stream-factory placeholder for it.
struct LcCtlrNew : NiTransformController
{
    LcCtlrNew();
};
class NiLookAtController;

void __cdecl CopyControllerSettings(const NiTimeController* source, NiTimeController* dest);
void __cdecl NiOldAnimationConverter_ConvertLookAtController(NiLookAtController* controller);
