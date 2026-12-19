#pragma once

// PC 0x00af33f0, vftable 0x010a42cc. The PC's two dialog slots do
// not display anything. Registering the idle callback is a different
// operation: it stores a native function pointer for the singleton.
class BSMsgDialogSystemUtility
{
public:
    using IdleCallback = int (*)();
    virtual ~BSMsgDialogSystemUtility() = default;
    virtual int Open(const char*, unsigned, unsigned);
    virtual void ShowTimed(const char*, unsigned);

    void SetIdleCallback(IdleCallback callback);

private:
    IdleCallback m_idleCallback = nullptr;
};

BSMsgDialogSystemUtility* BSMsgDialogSystemUtility_QInstance();
