// gamebryo2.2/corelibs/nianimation/niposkey_decls.h: declares NiAnimationKey, PositionKeyInterpolator
#ifndef NIPOSKEY_DECLS_H
#define NIPOSKEY_DECLS_H
#include "../../../../include/NiTransformKeys.h"

typedef void(__cdecl* NiPosInterpFunction)(float, const NiAnimationKey*, const NiAnimationKey*, void*);
extern NiPosInterpFunction DAT_011f3ca8[NiAnimationKey::NUMKEYTYPES];

#endif
