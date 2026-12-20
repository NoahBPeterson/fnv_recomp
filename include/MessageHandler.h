#pragma once

#include "BSCoreMessage.h"

// pdb: class MessageHandler, size 0x8, bases: BSCoreMessage, 1 members
class MessageHandler : public BSCoreMessage
{
public:
    explicit MessageHandler(bool isStatic);
    ~MessageHandler() override;
    int __cdecl Report(const char* file, int line, const char* message) override;
    unsigned vf04(unsigned) override;

    bool bStatic;

    static MessageHandler* pHandler;
    static MessageHandler& Handler();
    static void SetWarningCount(int count);

    const char* GetWarningFileName();
    float GetSpeechProgress();
    void vprintf(const char* format, ...);
    void BSCoreMessage_DisableContextMessages(unsigned int);
};

static_assert(offsetof(MessageHandler, bStatic) == sizeof(void*), "MessageHandler flag follows vptr");
static_assert(sizeof(MessageHandler) == 2 * sizeof(void*), "MessageHandler layout");
