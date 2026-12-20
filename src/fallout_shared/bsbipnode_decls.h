// BSBipNode updates the existing multi-target controller, not a derived allocation.
#ifndef FNV_BSBIPNODE_DECLS_H
#define FNV_BSBIPNODE_DECLS_H

#include "../../include/NiBlendInterpolator.h"
#include "../../include/NiBlendTransformInterpolator.h"
#include "../../include/NiInterpController.h"
#include "../../include/NiInterpolator.h"
#include "../../include/NiMultiTargetTransformController.h"
#include "../../include/NiQuatTransform.h"
#include "../../include/NiQuaternion.h"
#include "../../include/NiTimeController.h"

#include "../../include/NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(BSBipMulti_size, sizeof(NiMultiTargetTransformController), 0x40, 0x60);
FNV_NI_LAYOUT_CHECK(BSBipMulti_blend, offsetof(NiMultiTargetTransformController, m_pkBlendInterpolators), 0x34, 0x48);
FNV_NI_LAYOUT_CHECK(BSBipMulti_targets, offsetof(NiMultiTargetTransformController, m_ppTargetObjects), 0x38, 0x50);
FNV_NI_LAYOUT_CHECK(BSBipMulti_count, offsetof(NiMultiTargetTransformController, m_usNumInterps), 0x3c, 0x58);

#endif
