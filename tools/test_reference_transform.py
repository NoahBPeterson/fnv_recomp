"""Exercise real Win32 position, rotation and wrapping bodies with observed scene callbacks."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section


def run():
    cl, env = find_msvc('x86')
    location = 'src/fallout/misc/saveload/bgssaveloadgame.cpp'
    bodies = [
        section('src/fallout/ai/playercharacter.cpp', 'PlayerCharacter* g_thePlayer =', end=';'),
        section('src/fallout_shared/tes.cpp', '__forceinline NiPoint3::NiPoint3(float px,', end='{}'),
        section('src/gamebryo2.2/corelibs/nimain/nipoint3.cpp', 'const NiPoint3 NiPoint3::ZERO', end=';'),
        section('src/fallout_shared/pathfinding/pathingrequestlos.cpp', 'float WrapAngle(float afAngle)'),
        section('src/fallout_shared/tesobjectrefr.cpp', 'void TESObjectREFR::SetAngleOnReference('),
        section('src/fallout/misc/main.cpp', 'void TESObjectREFR::SetAngleFromPoint('),
        section(location, 'struct PositionLoadedData', end='\n};'),
        section(location, 'void TESObjectREFR::SetLocationOnReference('),
    ]
    with TemporaryDirectory(prefix='reference-transform-') as folder:
        out = Path(folder)
        (out / 'reference_bodies.inl').write_text('\n'.join(bodies), encoding='latin1')
        exe = out / 'reference.exe'
        for optimize in ('/Od', '/O2'):
            subprocess.run([cl, '/nologo', '/MT', '/EHsc', '/std:c++17', optimize, '/I' + str(out),
                            '/I' + str(ROOT / 'include'), str(ROOT / 'tools/x64/reference_transform_smoke.cpp'),
                            '/Fe' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86'],
                           cwd=out, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 test image')
            subprocess.run([exe], cwd=out, env=env, timeout=15, check=True)
            print(f'Win32 {optimize}: angles, position, save thresholds and scene fallback passed')


if __name__ == '__main__':
    run()
