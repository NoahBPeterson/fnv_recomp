#include "../../../../include/NiSharedNormalBlock.h"
#include "../../../../include/NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(NiSharedNormalBlock_size, sizeof(NiTriShapeData__SNAMemBlock), 0x14, 0x20);
FNV_NI_LAYOUT_CHECK(NiSharedNormalBlock_remaining, offsetof(NiTriShapeData__SNAMemBlock, m_uiRemaining), 0x0c, 0x14);
FNV_NI_LAYOUT_CHECK(NiSharedNormalBlock_next, offsetof(NiTriShapeData__SNAMemBlock, m_pkNext), 0x10, 0x18);
