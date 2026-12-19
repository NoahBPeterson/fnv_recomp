#pragma once
#include <cstddef>

// PC 009aa4b0/009aad80 clear/copy 80 + 12 bytes. These are encoded
// integer values, not references. Neither array grows with pointer width.
class CombatWorldStateArray
{
public:
    int iValues[20]{};
    int iSpecifiedVariables[3]{};

    void CombatWorldStateArray_ClearValues() { *this = {}; }
    void CopyFrom(CombatWorldStateArray* other) { *this = *other; }
    CombatWorldStateArray* CombatWorldStateArray_0(CombatWorldStateArray*);

    // 00984470/009aad20: 3fff8h + 4 * (-65514 .. -65512) = 50h, 54h, 58h.
    static bool IsVariable(int code) { return code >= -65514 && code < -65511; }
    int GetVariable(int code) const
    {
        return IsVariable(code) ? iSpecifiedVariables[code + 65514] : 0;
    }
    void SetItem(int code, int value)
    {
        if (IsVariable(code))
            iSpecifiedVariables[code + 65514] = value;
    }
    int CombatWorldStateArray_GetStateValue(int code, int fallback) const
    {
        if (code == -1)
            code = fallback;
        return IsVariable(code) ? GetVariable(code) : code;
    }
    void CombatWorldStateArray_SetValue(unsigned state, int value)
    {
        if (state < 20)
            iValues[state] = value;
    }

    static bool IsMask(unsigned state)
    {
        // Flag bytes at 011a55b4, stride 8.
        return state == 1 || state == 2 || state == 12 || state == 13 || state == 18;
    }
    bool CombatWorldStateArray_IsTrue(unsigned state, int value)
    {
        if (state >= 20)
            return false;
        if (IsMask(state))
            return (static_cast<unsigned>(iValues[state]) & (1u << (unsigned(value) & 31))) != 0;
        return iValues[state] == value;
    }
    void CombatWorldStateArray_ApplyWorldState(unsigned state, int value)
    {
        if (IsMask(state))
            iValues[state] |= 1u << (unsigned(value) & 31);
        else
            CombatWorldStateArray_SetValue(state, value);
    }
};

static_assert(offsetof(CombatWorldStateArray, iSpecifiedVariables) == 0x50, "variable offsets");
static_assert(sizeof(CombatWorldStateArray) == 0x5c, "world state record");
