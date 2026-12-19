// Typed owner/global entries from the PC ExtraDataObjects vtables.
ExtraOwnership::ExtraOwnership(TESForm* owner) : BSExtraData(0x21), pOwner(owner) {}
ExtraOwnership::ExtraOwnership() : ExtraOwnership(nullptr) {}
ExtraOwnership::~ExtraOwnership() = default;
bool ExtraOwnership::Compare(BSExtraData* rhs)
{
    const auto* other = dynamic_cast<ExtraOwnership*>(rhs);
    return !other || pOwner != other->pOwner;
}
ExtraGlobal::~ExtraGlobal() = default;
