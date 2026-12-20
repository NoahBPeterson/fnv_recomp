#include "../../include/BSSimpleList.h"
// fallout_shared/bgslistform_decls.h: local list interfaces and shared form definitions
#ifndef FNV_BGSLISTFORM_DECLS_H
#define FNV_BGSLISTFORM_DECLS_H

#include "layout_support.h"

#include "../../include/BGSLoadFormBuffer.h"
#include "../../include/BGSLoadGameBuffer.h"
#include "../../include/BGSRadiationStage.h"
#include "../../include/TESForm.h"



#include "../../include/BGSListForm.h"

#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
FNV_STATIC_ASSERT(sizeof(BGSListForm) == 36);
FNV_STATIC_ASSERT(offsetof(BGSListForm, m_kFormList) == 24);
FNV_STATIC_ASSERT(offsetof(BGSListForm, m_uiFormCount) == 32);
#endif

int Warning(const char*, ...);
#endif
