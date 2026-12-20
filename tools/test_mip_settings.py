#!/usr/bin/env python3
"""Exercise renderer mip preferences, the StartMenu callback and DDS selection on Win32."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_native_modules import MODULE_BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section

RENDERER = 'src/fallout_shared/renderer.cpp'
MENU = 'src/fallout/interface/menus/startmenu.cpp'


def run():
    cl, env = find_msvc('x86')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=MODULE_BUILD, help='Win32 native build with current headers')
    headers = parser.parse_args().build.resolve() / 'sources/include'
    settings = MODULE_BUILD / 'BSMain.lib'
    if not settings.is_file() or not (headers / 'fnv_x64.h').is_file():
        raise RuntimeError('Build the Win32 Bethesda libraries before testing settings')
    blocks = (
        section(RENDERER, 'int NiD3DX::activeMipSkip =', end=';'),
        section(RENDERER, 'int NiD3DX::activeMipMinimum =', end=';'),
        'static void CaptureDisplaySettings()\n{\n' +
        section(RENDERER, '    NiD3DX::activeMipSkip =', '    NiD3DX::activeMipMinimum =', ';') + '\n}',
        section(MENU, 'bool StartMenu::IsFlagSet(Flag '),
        section(MENU, 'void StartMenu::SetFlag(Flag '),
        section(MENU, 'void __cdecl SettingsMenu_TextureSize('),
    )
    with TemporaryDirectory(prefix='fnv-mip-settings-') as tmp:
        out = Path(tmp)
        (out / 'mip_settings_bodies.inl').write_text('\n'.join(blocks), encoding='latin1')
        prefs = out / 'FalloutPrefs.ini'
        prefs.write_text('[Display]\niTexMipMapSkip=1\niTexMipMapMinimum=2\n', encoding='ascii')
        for opt in ('Od', 'O2'):
            image = out / ('mips-' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/UNDEBUG', '/' + opt,
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + str(headers), '/I' + str(out),
                str(ROOT / 'tools/x64/mip_settings_smoke.cpp'),
                str(ROOT / 'tools/x64/fnv_native_allocator.cpp'), str(settings),
                '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', 'advapi32.lib',
            ], cwd=out, env=env, check=True)
            if not is_native_image(image, 'x86'):
                raise RuntimeError('Expected a Win32 settings test')
            subprocess.run([image, prefs], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
