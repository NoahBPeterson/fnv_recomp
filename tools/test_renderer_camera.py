#!/usr/bin/env python3
"""Exercise Win32 camera dispatch and the two DX9 implementations without a GPU."""
import re
import subprocess
import time
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, section

WATER = 'src/fallout_shared/teswater.cpp'
TEXTURE = 'src/bsshader/bstexturemanager.cpp'
CONSOLE = 'src/gamebryo2.2/corelibs/niconsolerenderer/niconsolerenderer.cpp'
DX9 = 'tools/x64/fnv_native_dx9_renderer.inl'


def fixture():
    return '\n'.join((
        section(WATER, 'static NiPoint3 CameraWorldAxis(', 'NiPoint3 NiCamera::NiCamera_GetWorldRightVector() const'),
        section(WATER, '#ifndef _WIN64\nconstexpr bool rendererCameraLayout =', 'void NiRenderer::SetCameraData('),
        section(WATER, 'void NiRenderer::SetCurrentCamera('),
        section(TEXTURE, 'void NiRenderer::SetScreenSpaceCameraData('),
        section('src/gamebryo2.2/corelibs/nimain/nipoint3.cpp', 'const NiPoint3 NiPoint3::ZERO{};', end=';'),
        section('include/NiCameraMatrix.inl', 'NiPoint3 DAT_011f474c;', end=';'),
        section(CONSOLE, '#ifndef _WIN64\nconstexpr bool dx9CameraLayout =', 'void NiDX9Renderer::SetupScreenSpaceCamera('),
        section(CONSOLE, 'bool DAT_011a9604 = true;', 'void NiDX9Renderer::SetupCamera('),
        section(DX9, 'bool NiDX9Renderer::GetLeftRightSwap() const', 'void NiDX9Renderer::ApplyCameraViewport('),
    ))


def run():
    compiler, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    with TemporaryDirectory(prefix='fnv-render-camera-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        # Apply the same header substitutions as the native game build.
        pending = ['NiCamera.h', 'NiDX9Renderer.h', 'NiRenderTargetGroup.h']
        while pending:
            name = pending.pop()
            if (out / name).exists() or not (ROOT / 'include' / name).is_file():
                continue
            if Path(name).name != name:
                raise RuntimeError(f'Unexpected include path {name}')
            source = native('include/' + name)
            (out / name).write_text(source, encoding='latin1')
            pending.extend(re.findall(r'(?m)^\s*#\s*include\s*"([^"]+)"', source))
        (out / 'renderer_camera_bodies.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'renderer_camera.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/Od', '/EHsc', '/std:c++17',
            '/I' + temp, '/I' + str(runtime), str(runtime / 'renderer_camera_smoke.cpp'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected a Win32 renderer camera test')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)
        finally:
            # Windows can briefly retain the image mapping after process exit.
            for attempt in range(21):
                try:
                    exe.unlink()
                    break
                except PermissionError as error:
                    if error.winerror != 32 or attempt == 20:
                        raise
                    time.sleep(0.1)


if __name__ == '__main__':
    run()
