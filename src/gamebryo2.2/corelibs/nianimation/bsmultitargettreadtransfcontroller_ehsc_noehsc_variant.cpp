// Win32 allocation variant: all other methods are owned by the main controller unit.
#include "bsmultitargettreadtransfcontroller_decls.h"
#include "../../../../include/BSBlendTreadTransfInterpolator.h"
#include <cstring>
void* __cdecl _NiMalloc_00aa1070(unsigned int bytes);

// @fnv 0x00a35a80
void BSMultiTargetTreadTransfController::AllocateStorage(unsigned short count, unsigned short links)
{
    blendCount = count;
    targetCount = links;
    if (!count)
        return;

    entries = new BSBlendTreadTransfInterpolator[count];
    for (unsigned short i = 0; i < count; ++i)
        entries[i].IncRefCount();

    const unsigned int bytes = links * sizeof(*targets);
    targets = static_cast<TargetSlot**>(_NiMalloc_00aa1070(bytes));
    std::memset(targets, 0, bytes);
    for (unsigned short i = 0; i < links; ++i)
        targets[i] = new TargetSlot();
}
