// fallout/audio/falloutaudiomedia_decls.h: declares FalloutAudioMedia and audio support
#ifndef FALLOUTAUDIOMEDIA_DECLS_H
#define FALLOUTAUDIOMEDIA_DECLS_H


#include "../../../include/MEDIATYPE.h"
#include "../../../include/FalloutAudioMediaState.h"

unsigned long GetCurrentThreadId();
void FalloutAudioMedia_MediaAccessLeave();
extern unsigned char DAT_011dd313;
// pdb: class FalloutAudioMedia, size 0x1, 0 members
class FalloutAudioMedia
{
  public:
    static void BeginMediaUpdate();
    static void EndMediaUpdate();
    static void FadeOutMedia(int, MEDIATYPE);
    static void PlayMedia(BGSMusicType*);
    static void PlayMedia(MEDIATYPE, const char*, unsigned int, bool, bool, float, unsigned int);
    static char IsRadioPlaying();
    static bool IsMediaPlaying(MEDIATYPE, bool);
    static void Startup();
    static void Update();
};

namespace fnv_anon_falloutaudiomedia {}
using namespace fnv_anon_falloutaudiomedia;
namespace fnv_anon_falloutaudiomedia {
class FAMThread
{
  public:
    char inheritedPadding[0x34];
    unsigned int threadID;
    unsigned int parentID;
    unsigned int state;
    void* event;

    void WaitForThread();
    unsigned int ThreadProc();
};
}

void EnsureArenaAllocated(void*);
void FalloutAudioMedia_ThreadProc(void*);
void DoThreadShutdown(void*);

#endif
