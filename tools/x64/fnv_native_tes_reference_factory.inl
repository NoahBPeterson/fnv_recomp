// The dispatch at 0x00564480 constructs the actual derived object, not a
// TESObjectREFR carrying a derived record tag.
#include "AutoMemContext.h"
#include "BSSimpleList.h"
#include "MEM_CONTEXT.h"
#include "BeamProjectile.h"
#include "Character.h"
#include "ContinuousBeamProjectile.h"
#include "Creature.h"
#include "FlameProjectile.h"
#include "GrenadeProjectile.h"
#include "MissileProjectile.h"

TESObjectREFR* TESObjectREFR::CreateReference(unsigned char type, bool addToProcesses)
{
    const AutoMemContext context(MEM_CONTEXT_MEM_CONTEXT_TES_REFERENCES, true, __FILE__, __LINE__);
    switch (type)
    {
    case 0x16: return new MobileObject; // Runtime talking activator.
    case 0x3a: return new TESObjectREFR;
    case 0x3b: return ::new Character(addToProcesses);
    case 0x3c: return new Creature(addToProcesses);
    case 0x3d: return new MissileProjectile(addToProcesses);
    case 0x3e: return new GrenadeProjectile(addToProcesses);
    case 0x3f: return new BeamProjectile(addToProcesses);
    case 0x40: return new FlameProjectile(addToProcesses);
    case 0x69: return new ContinuousBeamProjectile(addToProcesses);
    default: return nullptr;
    }
}
