"""Use one pointer-width message and stack in the native audio units."""

AUDIO = 'src/bsaudio/'


def port_audio(source, path):
    if path == AUDIO + 'bsaudiodefines_decls.h':
        # Preserve the header's list declarations and refcount helpers,
        # but all native message callers must use the one complete class.
        start = source.index('void __cdecl NiObjectGarbage_Add(NiAVObject*);')
        return source[:start] + '#include "fnv_audio_message.h"\n#endif\n'
    if path == AUDIO + 'bsaudiodefines.h':
        start = source.index('// @fnv 0x00ae86d0')
        return source[:start] + '#endif\n'
    if path == AUDIO + 'bsaudiodefines_h_unit.cpp':
        return source + '\n#include "fnv_audio_message.inl"\n'
    if path == 'include/BSAudioManagerThread.h':
        return source.replace('    void __thiscall ForwardCall_00aa6590(int, int);\n', '')
    if path == AUDIO + 'bsaudiomanager.cpp':
        # Retail 0x00aa6590 only passes the given code to Win32 ExitThread.
        # This is the existing thread exit path, not a replacement thread.
        signature = 'void BSAudioManagerThread::ExitThread_00ae7ac0()\n'
        start = source.index(signature)
        end = source.index('\n}', start)
        body = source[start:end].replace('    ForwardCall_00aa6590(0, 0);',
                                         '    ::ExitThread(0);')
        return ('extern "C" __declspec(dllimport) __declspec(noreturn) void __stdcall ExitThread(unsigned long);\n'
                + source[:start] + body + source[end:])
    if path == AUDIO + 'bsaudiomanager_ob1_variant.cpp':
        return port_audio_variant(source)
    return source


def port_audio_variant(source):
    # The matching translation has two unrelated descriptions of this
    # record: the consumer's payload view and the recycling stack view.
    source = source.replace('struct SoundMessageRecord;\n', '')
    start = source.index('enum AudioMessageType_adf080\n')
    end = source.index('struct AudioMessageNode_adf080', start)
    source = source[:start] + 'using ::SoundMessageRecord;\n\n' + source[end:]
    source = source.replace('reinterpret_cast<fnv_00adf080::SoundMessageRecord*>(apMsg)->object',
                            'apMsg->GetObject()')
    # This is the existing address-backed garbage-owner name, not an alias.
    source = source.replace('void __cdecl NiObjectGarbage_Add(NiAVObject* apObject);',
                            'void __cdecl NiObjectGarbage_Add(NiRefObject* apObject);')
    source = source.replace('void __cdecl NiObjectGarbage_Add(NiRefObject*);\n', '')
    # The manifest matches both methods in bsaudiomanager.cpp. The variant
    # used the same semaphore operations through /Ob1 inline copies.
    for method in ('ExitThread_00ae7ac0', 'Suspended'):
        start = source.index(f'inline void BSAudioManagerThread::{method}()\n')
        start = source.rfind('// src:', 0, start)
        end = source.index('\n}', start) + len('\n}')
        source = source[:start] + source[end:]
    return source
