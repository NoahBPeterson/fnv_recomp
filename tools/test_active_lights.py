#!/usr/bin/env python3
"""Exercise Win32 light iteration, luminance and ordering with native layouts."""
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
import time

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, section
from x64_frontier import Object

SOURCE = 'src/bsshader/bsshaderlightingproperty.cpp'
SCENE = 'src/bsshader/shadowscenenode.cpp'
LIGHT = 'src/bsshader/shadowscenelight.cpp'


def light_queries():
    """Read-only light queries shared with the shader pass-list tests."""
    return '\n'.join((
        section(SOURCE, 'using LightingPropertyNode =',
                'unsigned short BSShaderLightingProperty::GetNumberofActiveNonShadowLights('),
        section(SOURCE, 'unsigned short BSShaderLightingProperty::GetNumberOfActiveLights('),
        section(SOURCE, 'ShadowSceneLight* BSShaderLightingProperty::GetFirstActiveLight(void*&'),
        section(SOURCE, 'ShadowSceneLight* BSShaderLightingProperty::GetNextActiveLight(void*&'),
        section(SOURCE, 'ShadowSceneLight* BSShaderLightingProperty::GetFirstActiveNonShadowLight(void*&'),
        section(SOURCE, 'ShadowSceneLight* BSShaderLightingProperty::GetNextActiveNonShadowLight(void*&'),
    ))


def fixture():
    bodies = '\n'.join((
        light_queries(),
        section('src/gamebryo2.2/corelibs/nimain/nibound.cpp', 'NiBound::NiBound() = default;', end=';'),
        section('src/bsshader/bsshadermanager.cpp', 'ShadowSceneNode* DAT_011f91c8[4]{};', end=';'),
        section(SCENE, 'float ShadowSceneLight::GetLuminanceToBound('),
        section(SCENE, 'int __cdecl CompareSceneLightLuminance('),
        section(SOURCE, 'void BSShaderLightingProperty::SortShadowSceneLights('),
        section(SOURCE, 'ShadowSceneLight* BSShaderLightingProperty::GetFirstAttachedLight(',
                'void ShadowSceneLightPointerList::RemoveAll('),
        section(SOURCE, 'void ShadowSceneLightPointerList::MoveBefore(',
                'bool BSShaderLightingProperty::FindAttachedLight('),
        section(SOURCE, 'void BSShaderLightingProperty::AttachLight('),
        section(SOURCE, 'void BSShaderLightingProperty::RemoveLight('),
        section(SOURCE, 'void BSShaderLightingProperty::RemoveFencedLights('),
        section('tools/x64/fnv_native_nirefobject.inl', 'void NiRefObject::IncRefCount()',
                'void NiRefObject::DecRefCount()'),
        section(LIGHT, 'template <class T> inline NiPointer<T>::NiPointer() :',
                'template <class T> inline NiPointer<T>::NiPointer(const NiPointer<T>&'),
        section(LIGHT, 'using GeometryList =', 'void ShadowSceneLight::RemoveUnusedGeom('),
        section(SCENE, 'template <class T> inline NiPointer<T>& NiPointer<T>::operator=(T* pkNew)',
                'template <class T> inline NiPointer<T>& NiPointer<T>::operator=(const NiPointer<T>& kSrc)'),
        section('src/bscore/bsspinlock_h_unit.cpp', 'void RecursiveSpinLock::Lock('),
        section(SCENE, 'RecursiveSpinLock g_shadowLightQueueLock;', end=';'),
        section(SCENE, 'RecursiveSpinLock g_shadowObjectQueueLock;', end=';'),
        section(SCENE, 'template <class T> void ShadowSceneList<T>::RemoveAll()'),
        section(SCENE, 'template <class TAlloc, class T> __declspec(noinline) void NiTPointerListBase<TAlloc, T>::AddTail('),
        section(SCENE, 'void ShadowSceneNode::QueueLightRemoval('),
        section(SCENE, 'void __fastcall RemoveLightObjects(ShadowSceneNode* self,'),
    ))
    if 'static_assert(offsetof(ShadowSceneLight, usFrustumCull)' not in bodies:
        raise RuntimeError('Win32 shadow-light layout checks missing')
    return bodies


def main():
    compiler, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    (ROOT / 'out').mkdir(exist_ok=True)
    with TemporaryDirectory(prefix='fnv-active-lights-', dir=ROOT / 'out') as folder:
        out = Path(folder)
        env.update(TEMP=folder, TMP=folder)
        pending = ['BSShaderLightingProperty.h', 'NiTListItem.h', 'NiLight.h', 'ShadowSceneLight.h']
        pending.extend(['ShadowSceneNode.h', 'ShadowSceneGlobals.h', 'NiTriBasedGeom.h', 'RecursiveSpinLock.h'])
        while pending:
            name = pending.pop()
            if (out / name).exists() or not (ROOT / 'include' / name).is_file():
                continue
            if Path(name).name != name:
                raise RuntimeError(f'Unexpected nested header path: {name}')
            source = native('include/' + name)
            (out / name).write_text(source, encoding='latin1')
            pending.extend(re.findall(r'(?m)^\s*#\s*include\s*"([^"]+)"', source))
        (out / 'active_lights.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'active_lights.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2',
            '/I' + folder, '/I' + str(runtime), str(runtime / 'active_lights_smoke.cpp'),
            '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected Win32 active light test')
        obj = Object(out / 'active_lights_smoke.obj')
        expected = {
            '?QueueLightRemoval@ShadowSceneNode@@QAEXABV?$NiPointer@VShadowSceneLight@@@@@Z',
            '?AttachLight@BSShaderLightingProperty@@QAEXPAVShadowSceneLight@@PAVNiBound@@@Z',
            '?RemoveFencedLights@BSShaderLightingProperty@@QAEXPAVNiTriBasedGeom@@@Z',
            '?RemoveTriGeom@ShadowSceneLight@@QAEXPAVNiTriBasedGeom@@PAX@Z',
            '?RemoveUnusedGeom@ShadowSceneLight@@QAEXXZ',
            '?GetLuminanceToBound@ShadowSceneLight@@QAEMABVNiBound@@@Z',
            '?SortShadowSceneLights@BSShaderLightingProperty@@QAEXABVNiBound@@@Z',
            '?CompareSceneLightLuminance@@YAHPBX0@Z',
            '?GetFirstActiveLight@BSShaderLightingProperty@@QAEPAVShadowSceneLight@@AAPAX@Z',
            '?GetNextActiveLight@BSShaderLightingProperty@@QAEPAVShadowSceneLight@@AAPAX@Z',
            '?GetFirstActiveNonShadowLight@BSShaderLightingProperty@@QAEPAVShadowSceneLight@@AAPAX@Z',
            '?GetNextActiveNonShadowLight@BSShaderLightingProperty@@QAEPAVShadowSceneLight@@AAPAX@Z',
            '?GetNumberOfActiveLights@BSShaderLightingProperty@@QAEGXZ',
            '?GetNumberofActiveNonShadowLights@BSShaderLightingProperty@@QAEGXZ',
        }
        definitions = {s.name for s in obj.symbols if s and s.storage == 2 and s.section > 0}
        if expected - definitions:
            found = sorted(name for name in definitions if 'Active' in name and 'Light' in name)
            raise RuntimeError(f'Unexpected Win32 light query ABI: {found}')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)
        finally:
            for attempt in range(21):
                try:
                    exe.unlink()
                    break
                except PermissionError as error:
                    if error.winerror != 32 or attempt == 20:
                        raise
                    time.sleep(0.1)


if __name__ == '__main__':
    main()
