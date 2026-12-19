"""Route native startup's Bink playback through the actual AMD64 renderer."""

import re

from x64_startup_objects import drop_functions


MOVIE_HEADER = '#include "fnv_native_movie.h"\n'


def port_movies(source, path):
    if path == 'src/fallout_shared/renderer.cpp':
        return source + '\n#include "fnv_game_movie.inl"\n'
    if path == 'src/fallout/misc/main.cpp':
        source = MOVIE_HEADER + source
        source = source.replace('extern Receiver86* DAT_0126fac4;', '')
        source = source.replace('extern "C" BGSMoviePlayer_ML* DAT_0126fac4;', '')
        source = re.sub(r'(?m)^int __cdecl MoviePlayer_(?:StartSequence|WaitForSequenceToEnd)\(\.\.\.\);\n', '', source)
        source = source.replace('DAT_0126fac4->MoviePlayer_StartSequence(g_011de72c.FUN_00403df0(), 0, -1, 1, 1, 0.0f);',
                                'FnvStartup::StartIntroMovie();')
        begin = source.find('        if (MainLoopGlobals::DAT_0126fac4->MoviePlayer_GetPlayingSequence())')
        if begin >= 0:  # The renderer overlay already rewrites its native reset callback.
            end = source.index('        RenderManager_ML* renderer', begin)
            source = source[:begin] + '        FnvStartup::StopMoviesForDeviceReset();\n' + source[end:]
        return source.replace('DAT_0126fac4->MoviePlayer_WaitForSequenceToEnd();', 'FnvStartup::WaitForIntroMovie();')
    if path == 'src/staging/blk_00860000_od.cpp':
        source = source.replace('extern void* DAT_0126fac4;', 'void BGSMoviePlayer_Destroy();')
        source = drop_functions(source, r'(?m)^void __cdecl BGSMoviePlayer_(?:Create|Destroy)\(\)\s*\{')
        return source
    if path == 'src/generated/setting_eh_initializers.cpp':
        return re.sub(r'(?m)^Setting_01017720_011f96a0 g_0126fae0\([^;]*;\n', '', source)
    if path in {'src/fallout/interface/interface.cpp', 'src/fallout/interface/menus/loadingmenu.cpp'}:
        source = MOVIE_HEADER + source.replace('extern BGSMoviePlayer* DAT_0126fac4;\n', '')
        source = source.replace('fnv_007890e0::DAT_0126fac4->RequestInterruption()', 'FnvStartup::InterruptGameMovie()')
        source = source.replace('fnv_007890e0::DAT_0126fac4->IsPlaying()', 'FnvStartup::IsGameMoviePlaying()')
        source = source.replace('DAT_0126fac4->IsPlaying()', 'FnvStartup::IsGameMoviePlaying()')
        if path.endswith('/loadingmenu.cpp'):
            source = '#include "fnv_setting_globals.h"\n' + source.replace(
                'extern SettingT_GameSettingCollection_ g_011de740;\n', '')
            source = source.replace('((SettingT_GameSettingCollection_*)&g_011de740)->String()', 'g_011de740.String()')
            source = source.replace('DAT_0126fac4->StartPlayback(g_011de740.String(), 0, -1, 0, 0, 0.0f);\n'
                                    '            DAT_011da0c9 = true;',
                                    'DAT_011da0c9 = FnvStartup::StartLoadingMovie(g_011de740.String());')
    return source
