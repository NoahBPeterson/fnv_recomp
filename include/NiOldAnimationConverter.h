#pragma once

#include "NiTransformController.h"

class NiLookAtController;

void __cdecl CopyControllerSettings(const NiTimeController* source, NiTimeController* dest);
void __cdecl NiOldAnimationConverter_ConvertLookAtController(NiLookAtController* controller);
