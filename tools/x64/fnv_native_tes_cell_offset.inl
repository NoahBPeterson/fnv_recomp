// 0x0054de10, 0x0054de40, 0x0054de80. An exterior cell owns a
// world-space pointer here; an interior cell stores an on-disk offset.
bool TESObjectCELL::IsInterior() { return IsCellInterior(); }
bool TESObjectCELL::IsCellPersistent() { return (iFormFlags & 0x400) != 0; } // 0x005516c0.

TESWorldSpace* TESObjectCELL::GetParentWorldSpace()
{
    return IsCellInterior() ? nullptr : pParentWorldSpace;
}

void TESObjectCELL::SetWorldSpace(TESWorldSpace* world)
{
    if (!IsCellInterior())
        pParentWorldSpace = world;
}

unsigned TESObjectCELL::GetTempDataOffset() const
{
    return IsCellInterior() ? iTempDataOffset : 0;
}

void TESObjectCELL::SetTempDataOffset(unsigned value)
{
    if (IsCellInterior())
        iTempDataOffset = value;
}
