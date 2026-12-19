// Included only by the audio manager variant on the native build.
#include "fnv_audio_message.h"

// PC 0x00ae75f0: trim a long, idle bottomless stack instead of recycling.
void AudioMessageStack::Push(SoundMessageRecord* message)
{
    if (!message)
        return;
    if (bBottomless && iCount > 0x200 && GetTickCount() - iTimeLastAllocated > 1000)
    {
        delete message;
        return;
    }
    message->SetNext(pTop);
    pTop = message;
    ++iCount;
}

// PC 0x00ae76b0: detach the next link before returning a reusable message.
SoundMessageRecord* AudioMessageStack::Pop()
{
    if (pTop)
    {
        auto* message = pTop;
        pTop = message->Next();
        message->SetArgument2(0);
        --iCount;
        return message;
    }
    if (!bBottomless)
        return nullptr;
    auto* message = SoundMessageRecord::Allocate();
    iTimeLastAllocated = GetTickCount();
    return message;
}

// PC 0x00ae7550: drain without growing the stack.
void AudioMessageStack::Clear()
{
    while (pTop)
    {
        auto* message = pTop;
        pTop = message->Next();
        message->SetArgument2(0);
        --iCount;
        delete message;
    }
}

AudioMessageStack::~AudioMessageStack() { Clear(); }
