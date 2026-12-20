#!/usr/bin/env python3
"""Run the game's numeric CRT objects and check animation registration relocations."""

import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import find_msvc, is_native_coff
from x64_animation_keys import ANIM, FLOAT, OWNER, STAGING, STEP, bindings
from x64_frontier import Object
from x64_startup_crt import NUMERIC, STATUS, records


def expected(expr, known):
    # Results of the PC operations with the final store rounded to binary32.
    # These are independent of the literals emitted by the native port.
    if 'sqrt_004019b0' in expr:
        return 0xbf0852f1 if 'fnvDouble_' in expr else 0x3f82be63
    if expr.startswith('kRuntimeInitializerUnit /'):
        return 0x3e124dd2 if expr.split()[-1] in known else 0x3d800000
    if expr.startswith('runtimeInitializationDouble3 /'):
        return 0x40dff8d6
    if expr.startswith('runtimeInitializationFloat1615 * runtimeInitializationDouble1'):
        return 0x41000000
    return {1: 0x3fc90fdb, 2: 0x40c90fdb, 4: 0xc2c43334, 5: 0x43700000,
            6: 0x43600000, 7: 0x3f490fdb}[int(expr.split('Double')[-1])]


def test_source():
    values = {}
    for _, _, dest, expr in sorted(r for path in NUMERIC for r in records(path)):
        values[dest] = expected(expr, values)
    if len(values) != 4001:
        raise ValueError('Unexpected number of CRT outputs')
    table = ''.join(f'    {{ &{k}, 0x{v:08x}u, "{k}" }},\n' for k, v in values.items())
    return '''#include <cstdio>
#include <cstring>
#include "original_callback_initializers.h"
#include "original_float_call_initializers.h"
struct Result { const float* value; unsigned bits; const char* name; };
static const Result checks[] = {
''' + table + r'''};
int main() {
    for (const auto& result : checks) {
        unsigned bits;
        std::memcpy(&bits, result.value, sizeof(bits));
        if (bits != result.bits) {
            std::fprintf(stderr, "%s: %08x expected %08x\n", result.name, bits, result.bits);
            return 1;
        }
    }
    std::printf("%zu-bit: all %zu CRT outputs initialized before main.\n",
                sizeof(void*) * 8, sizeof(checks)/sizeof(*checks));
}
'''


def check_track_callbacks(arch, handlers, owners, positions, rotations, tcb_rotations, bool_loader,
                          linear_curves, cubic_curves):
    """Check numeric key storage, stream and insertion callback ABIs in the MSVC objects."""
    def definition(obj, name):
        matches = [s for s in obj.symbols if s and s.storage == 2 and s.section > 0 and s.name == name]
        if len(matches) != 1:
            raise ValueError(f'Expected one {arch} definition of {name} in {obj.path}')
        return matches[0].section

    def targets(obj, name):
        return [s.name for _, s in obj.references(definition(obj, name)) if s.storage == 2]

    ptr, const_ptr = ('PA', 'PB') if arch == 'x86' else ('PEA', 'PEB')
    providers = (positions, rotations, tcb_rotations)
    release = f'?NiStepPosKey_DeleteArray@@YAX{ptr}X@Z'

    def streams(registrar, handler, slot, kind, provider, save_kind=None):
        stream = ('AA' if arch == 'x86' else 'AEA') + 'UNiStream@@'
        load = f'?Load{kind}@NiTrackSampling@@YA{ptr}X{stream}I@Z'
        save = f'?Save{save_kind or kind}@NiTrackSampling@@YAX{stream}{ptr}XI@Z'
        definition(provider, load)
        definition(positions, save)
        # MSVC encodes template integers 1..10 as digits, then as hexadecimal
        # nibbles A..P terminated by @. Verify the slot, not just the pair:
        # linear and step position/rotation share the same stream callbacks.
        value = str(slot - 1) if slot <= 10 else ''.join(
            chr(ord('A') + int(n, 16)) for n in f'{slot:x}') + '@'
        refs = targets(registrar, handler)
        stores = [r for r in refs if r.startswith('??$SetStreams@')]
        if len(stores) != 1 or not stores[0].startswith(f'??$SetStreams@$0{value}@FnvKeys@@'):
            raise ValueError(f'{arch} {handler} expected stream slot {slot}, got {stores}')
        definition(registrar, stores[0])
        calls = [r for r in refs
                 if r.startswith(('?Load', '?Save')) and '@NiTrackSampling@@' in r]
        if sorted(calls) != [load, save]:
            raise ValueError(f'{arch} {handler} expected {load} and {save}, got {calls}')

    def storage(registrar, handler, kind, allocator, copy_kind=None):
        if handler not in handlers:
            raise ValueError(f'Missing {kind} key loader in CRT callbacks')
        allocate = f'?Allocate{kind}@NiTrackSampling@@YA{ptr}XI@Z'
        copy = f'?Copy{copy_kind or kind}@NiTrackSampling@@YAX{ptr}X{const_ptr}X@Z'
        refs = targets(registrar, handler)
        if not any(r.startswith('?registry@FnvKeys@@') for r in refs):
            raise ValueError(f'{arch} {handler} does not reference the key registry')
        for name, provider in ((allocate, allocator), (copy, positions), (release, positions)):
            definition(provider, name)
            if any(s and s.name == name and s.storage == 2 and s.section > 0
                   for obj in providers if obj is not provider for s in obj.symbols):
                raise ValueError(f'Duplicate {arch} definition of {name}')
        actual = [r for r in refs if r.startswith('?NiStepPosKey_DeleteArray@@') or
                  (r.startswith(('?Allocate', '?Copy')) and '@NiTrackSampling@@' in r)]
        if sorted(actual) != sorted((allocate, copy, release)):
            raise ValueError(f'{arch} {handler} expected {allocate}, {copy}, {release}; got {actual}')

    # NOINTERP rows are wired by the actual CRT loaders, not RegisterTrack.
    # Inspect the /Od objects in addition to exercising the bodies at runtime.
    def check_row(unit, symbol, expected):
        refs = targets(unit, symbol)
        actual = [n.split('@@')[0][1:] for n in refs if n.startswith('?') and
                  not n.startswith(('??', '?registry@FnvKeys@@'))]
        if sorted(actual) != sorted(expected):
            raise ValueError(f'{arch} unexpected NOINTERP targets in {symbol}: {actual}')

    storage_name = 'RegisterStorage@NiNoInterp'
    for unit in (owners[FLOAT], owners[OWNER]):
        check_row(unit, f'?{storage_name}@@YA_NIE@Z',
                  [op + '@NiNoInterp' for op in ('Create', 'Save', 'Copy', 'Allocate', 'Delete')])
    for loader, kind, setter in (
            ('RegisterFloatKeyOps', 'Float', None),
            ('NiPosKey_RegisterLoader', 'Position', 'Object_SetKeyFunctionTable'),
            ('CrtCallbackStatus_UpdateState_00a28cb0', 'Rotation', None),
            ('CrtCallbackStatus_FillMemory_00a299f0', 'Color', None),
            ('NiBoolKey_RegisterLoader', 'Boolean', 'RegisterCurveOps')):
        name = f'?{loader}@@YAHXZ'
        if name not in handlers:
            raise ValueError(f'Missing {kind} NOINTERP loader')
        sample = kind + '@NiNoInterp'
        compare = 'Equal' + ('Bool' if kind == 'Boolean' else kind) + '@NiNoInterp'
        if setter:
            check_row(owners[OWNER], name, [storage_name, setter])
            check_row(positions, f'?{setter}@@YAXHH@Z',
                      ['Curvature@NiNoInterp', sample, sample, sample, compare, 'Fill@NiNoInterp'])
        else:
            expected = [storage_name, sample, compare]
            if kind == 'Float':
                expected.append('Fill@NiNoInterp')
            elif kind == 'Rotation':
                expected.append('FillRotations@NiTrackSampling')
            check_row(owners[FLOAT if kind == 'Float' else OWNER], name, expected)

    # Position loaders delegate to row setters (A2AA50, A28620, A2BAA0, A2D5B0).
    # Rotation loaders store Insert directly (A2AD80, A29110, A2C4C0, A2D810).
    modes = (
        ('Linear', 'NiLinPosKey_RegisterLoader', 'NiLinPosKey_Interpolate_RegisterKeyTableHandlers@fnv_00a2aa50',
         'Object_ComputeValue_00a2ad80'),
        ('Bezier', 'NiBezPosKey_RegisterLoader', 'NiBezPosKey_RegisterSupportedFunctions',
         'NiBezRotKey_RegisterLoader'),
        ('TCB', 'NiTCBPosKey_RegisterLoader@fnv_00a2bb90', 'Object_SetKeyFunctionTables',
         'Object_ComputeValue_00a2c4c0'),
        ('Step', 'NiStepPosKey_RegisterLoader', 'NiStepPosKey_InterpolateD1_RegisterSevenKeyHandlers@fnv_00a2d5b0',
         'NiStepPosKey_DeleteArray_UpdateState_00a2d810'),
    )
    for mode, loader, setter, rot in modes:
        pos_handler, rot_handler = f'?{loader}@@YAHXZ', f'?{rot}@@YAHXZ'
        # Storage is installed by the loaders themselves, not by the position
        # row setters. Linear and step keys share a layout in both tracks.
        pos_owner = owners[STEP if mode == 'Step' else OWNER]
        layout = 'Basic' if mode in ('Linear', 'Step') else mode
        storage(pos_owner, pos_handler, layout + 'Position', positions)
        mode_index = {'Linear': 1, 'Bezier': 2, 'TCB': 3, 'Step': 5}[mode]
        streams(pos_owner, pos_handler, 6 + mode_index, layout + 'Position', positions)
        streams(owners[OWNER], rot_handler, 12 + mode_index, layout + 'Rotation', rotations)
        storage(owners[OWNER], rot_handler, layout + 'Rotation',
                tcb_rotations if mode == 'TCB' else rotations,
                'FourComponentKey' if layout == 'Basic' else None)
        helper = f'?{setter}@@YAXHH@Z'
        if targets(pos_owner, pos_handler).count(helper) != 1:
            raise ValueError(f'Incorrect {mode} position registration via {helper}')
        # Each curve writes both derivative slots. Linear and STEP have
        # opposite first derivatives and the same zero second derivative.
        prefix = {'Linear': 'Lin', 'Bezier': 'Bez', 'TCB': 'TCB', 'Step': 'Step'}[mode]
        rot_sample = f'?Ni{prefix}RotKey_Interpolate@@YAXM{const_ptr}VTimedRotationKey@@0{ptr}VNiQuaternion@@@Z'
        definition(positions, rot_sample)
        if targets(owners[OWNER], rot_handler).count(rot_sample) != 1:
            raise ValueError(f'{arch} {rot_handler} expected rotation sample {rot_sample}')
        signature = f'@@YAXM{const_ptr}VNiAnimationKey@@0{ptr}X@Z'
        d1 = f'?Ni{prefix}PosKey_InterpolateD1' + signature
        d2 = ('?Position@NiNoInterp' if layout == 'Basic' else f'?Ni{prefix}PosKey_InterpolateD2') + signature
        references = targets(positions, helper)
        sample = f'?Ni{prefix}PosKey_Interpolate' + signature
        curve = ('?Curvature@NiNoInterp' if layout == 'Basic' else f'?Ni{prefix}PosKey_ComputeMaxCurvature')
        curve += f'@@YAM{const_ptr}XI@Z'
        definition(positions, sample)
        definition(linear_curves if layout == 'Basic' else cubic_curves, curve)
        if references.count(sample) != 1 or references.count(curve) != 1:
            raise ValueError(f'{arch} {helper} expected {sample} and {curve}')
        for derivative in (d1, d2):
            definition(positions, derivative)
            if references.count(derivative) != 1:
                raise ValueError(f'{arch} {helper} expected derivative {derivative}')
        for kind, provider, registrar, name in (
                ('Position', positions, positions, helper), ('Rotation', rotations, owners[OWNER], rot_handler)):
            callback = f'?Insert{mode}{kind}@NiTrackSampling@@YA_NM{ptr}{ptr}X{ptr}I@Z'
            definition(provider, callback)
            refs = targets(registrar, name)
            inserts = [ref for ref in refs if ref.startswith('?Insert') and '@NiTrackSampling@@' in ref]
            if inserts != [callback] or not any(r.startswith('?registry@FnvKeys@@') for r in refs):
                raise ValueError(f'{arch} {name} expected {callback} registration, got {inserts}')
            if mode in ('Bezier', 'TCB'):
                equal = f'?Equal{mode}{kind}@NiTrackSampling@@YA_N{const_ptr}X0@Z'
                definition(positions, equal)
                comparisons = [r for r in refs if r.startswith('?Equal') and '@NiTrackSampling@@' in r]
                if comparisons != [equal]:
                    raise ValueError(f'{arch} {name} expected {equal}, got {comparisons}')

    # Slots 19, 23 and 35. Only the first two share the rotation copy callback.
    for name, kind, provider in (
            ('NiStepPosKey_DeleteArray_FillMemory_00a2a4d0', 'LinearColor', tcb_rotations),
            ('Object_ComputeValue_00a2d140', 'StepColor', rotations),
            ('Object_ComputeValue_00a2ce20', 'StepBool', bool_loader)):
        handler = f'?{name}@@YAHXZ'
        color = kind.endswith('Color')
        storage(owners[OWNER], handler, kind, positions, 'FourComponentKey' if color else None)
        slot = {'LinearColor': 19, 'StepColor': 23, 'StepBool': 35}[kind]
        streams(owners[OWNER], handler, slot, kind, provider, 'Color' if color else None)
        if color:
            prefix = 'Lin' if slot == 19 else 'Step'
            sample = f'?Ni{prefix}ColorKey_Interpolate@@YAXM{const_ptr}D0{ptr}X@Z'
            definition(positions, sample)
            insert = f'?Insert{kind}@NiTrackSampling@@YA_NM{ptr}{ptr}X{ptr}I@Z'
            definition(rotations, insert)
            refs = targets(owners[OWNER], handler)
            if refs.count(sample) != 1 or refs.count(insert) != 1:
                raise ValueError(f'{arch} {handler} expected {sample} and {insert}')
        if slot == 35:
            refs = targets(owners[OWNER], handler)
            for obj, callback in (
                    (positions, f'?InterpolateStepBool@NiTrackSampling@@YAXM{const_ptr}VNiAnimationKey@@0{ptr}X@Z'),
                    (rotations, f'?InsertStepBool@NiTrackSampling@@YA_NM{ptr}{ptr}X{ptr}I@Z')):
                definition(obj, callback)
                if refs.count(callback) != 1:
                    raise ValueError(f'{arch} {handler} expected one reference to {callback}')


def check_registrations(arch, objects):
    """Verify actual MSVC relocations; this does not run the other 16 key modes."""
    def read(path):
        if path not in objects or not is_native_coff(objects[path], arch):
            raise ValueError(f'Missing {arch} object for {path}')
        return Object(objects[path])

    status = read(STATUS)
    callbacks = sorted(records(STATUS))
    groups, _ = bindings()
    stride = 4 if arch == 'x86' else 8
    tables = [s.section for s in status.symbols if s and s.name.startswith('?AnimationKeysCallbacks@')]
    if len(callbacks) != 6925 or len(tables) != 1:
        raise ValueError('Missing animation status table')
    entries = sorted(status.references(tables[0]), key=lambda pair: pair[0])
    if len(entries) != len(callbacks):
        raise ValueError('Incomplete animation initialization table')
    if not any(target.name.startswith('??__EinitializeAnimationKeys@')
               for i, section in enumerate(status.sections) if section and section[0] == b'.CRT$XCU'
               for _, target in status.references(i)):
        raise ValueError('Animation table has no CRT initializer')

    owners = {path: read(path) for path in (OWNER, FLOAT, STEP)}
    definitions = {s.name for obj in owners.values() for s in obj.symbols if s and s.storage == 2 and s.section > 0}
    required = set()
    for index, ((pos, stub), (_, name, output, expression)) in enumerate(zip(entries, callbacks)):
        if pos != index * stride or stub.name != f'?{name}@@YAXXZ' or stub.section <= 0:
            raise ValueError(f'Bad {arch} callback or pointer stride at {name}')
        fn, scope = groups[expression.removesuffix('()')]
        handler = '?' + fn + ('@' + scope if scope else '') + '@@YAHXZ'
        required.add(handler)
        targets = {s.name for _, s in status.references(stub.section) if s.storage == 2}
        if targets != {handler, f'?{output}@@3HA'}:
            raise ValueError(f'Bad references in {name}: {targets}')
    if len(required) != 21 or required - definitions:
        raise ValueError(f'Invalid animation registrations: {required - definitions}')
    check_track_callbacks(arch, required, owners, read(STAGING),
                          read('src/staging/blk_00a20000_o2_noehsc_variant.cpp'),
                          read('src/staging/blk_00a20000_o2_ehsc_noehsc_variant.cpp'),
                          read('src/gamebryo2.2/corelibs/niconsolerenderer/niconsolepersistentsrctexturerendererdata.cpp'),
                          read('src/staging/blk_00a20000_o2_decl_variant.cpp'),
                          read('src/staging/blk_00a20000_od_o2_nood_variant.cpp'))

    sdm = read(ANIM + 'nianimationsdm.cpp')
    init = next(s for s in sdm.symbols if s and s.name == '?NiAnimationSDM_Init@@YAXXZ' and s.section > 0)
    shutdown = next(s for s in sdm.symbols if s and s.name == '?ShutdownAnimationClasses@@YAXXZ' and s.section > 0)
    def refs(fn):
        return [s.name for _, s in sorted(sdm.references(fn.section), key=lambda item: item[0])]

    start, stop = refs(init), refs(shutdown)
    expected_slots = [f'?s_sz{i:02d}@@3QBDB' for i in range(71)]
    for calls in (start, stop):
        if [n for n in calls if n.startswith('?s_sz')] != expected_slots:
            raise ValueError('NiAnimationSDM registration and shutdown must share all 71 names in PC order')
    ptr = 'PA' if arch == 'x86' else 'PEA'
    # NiFloatData is supplied by the native track library, outside this object set.
    bool_unit = ANIM + 'nibooltimelineinterpolator.cpp'
    bool_data_unit = 'src/staging/blk_00a40000_o2.cpp'
    typed = {
        8: ('NiBoneLODController', ANIM + 'nibonelodcontroller.cpp'),
        9: ('NiBoolData', bool_data_unit),
        10: ('NiBoolInterpolator', bool_unit),
        11: ('NiBoolTimelineInterpolator', bool_unit),
        12: ('NiBSplineBasisData', ANIM + 'nibsplinebasisdata.cpp'),
        13: ('NiBSplineData', bool_data_unit),
        14: ('NiBSplineColorInterpolator', ANIM + 'nibsplinecolorinterpolator.cpp'),
        15: ('NiBSplineCompColorInterpolator', ANIM + 'nibsplinecompcolorinterpolator.cpp'),
        16: ('NiBSplineCompFloatInterpolator', ANIM + 'nibsplinecompfloatinterpolator.cpp'),
        17: ('NiBSplineCompPoint3Interpolator', ANIM + 'nibsplinecomppoint3interpolator.cpp'),
        18: ('NiBSplineCompTransformInterpolator', ANIM + 'nibsplinecomptransforminterpolator.cpp'),
        19: ('NiBSplineFloatInterpolator', bool_data_unit),
        20: ('NiBSplinePoint3Interpolator', ANIM + 'nibsplinepoint3interpolator.cpp'),
        21: ('NiBSplineTransformInterpolator', ANIM + 'nibsplinetransforminterpolator.cpp'),
        22: ('NiColorData', ANIM + 'nicolordata.cpp'),
        24: ('NiColorInterpolator', ANIM + 'nicolorinterpolator.cpp'),
        28: ('NiFloatData', None),
        30: ('NiFloatInterpolator', STAGING),
        33: ('NiGeomMorpherController', ANIM + 'nigeommorphercontroller.cpp'),
        34: ('NiTransformController', ANIM + 'nitransformcontroller_o2_nood_variant.cpp'),  # NiKeyframeController
        35: ('NiTransformData', ANIM + 'nitransformdata.cpp'),  # NiKeyframeData
        40: ('NiLookAtInterpolator', ANIM + 'nilookatinterpolator.cpp'),
        42: ('NiMorphData', bool_data_unit),
        43: ('NiMultiTargetTransformController', ANIM + 'nimultitargettransformcontroller.cpp'),
        45: ('NiPathInterpolator', ANIM + 'nipathinterpolator.cpp'),
        47: ('NiPosData', ANIM + 'niposdata.cpp'),
        50: ('NiRotData', 'src/gamebryo2.2/corelibs/nimain/nistream.cpp'),
        51: ('NiSequence', ANIM + 'nisequence.cpp'),
        52: ('NiSequenceStreamHelper', 'src/gamebryo2.2/corelibs/nimain/nitexture.cpp'),
        54: ('NiTextKeyExtraData', ANIM + 'nitextkeyextradata.cpp'),
        56: ('NiTransformController', ANIM + 'nitransformcontroller_o2_nood_variant.cpp'),
        57: ('NiTransformData', ANIM + 'nitransformdata.cpp'),
        58: ('NiTransformInterpolator', ANIM + 'nitransforminterpolator.cpp'),
        59: ('NiUVController', ANIM + 'niuvcontroller.cpp'),
        60: ('NiUVData', bool_data_unit),
        67: ('BSBlendTreadTransfInterpolator', bool_data_unit),
        68: ('BSMultiTargetTreadTransfController', 'src/staging/blk_00a20000_o2.cpp'),
        70: ('NiBoolData', bool_data_unit),  # NiVisData is the legacy name for this loader.
    }
    for index, (cls, unit) in typed.items():
        factory = f'?CreateObject@{cls}@@SA{ptr}VNiObject@@XZ'
        if start.count(factory) != sum(name == cls for name, _ in typed.values()):
            raise ValueError(f'NiAnimationSDM missing typed {cls} factory')
        if unit and not any(s and s.storage == 2 and s.section > 0 and s.name == factory
                            for s in read(unit).symbols):
            raise ValueError(f'Missing {cls} factory definition in {unit}')
        if arch == 'x86':
            # MSVC pushes the factory, then the class string, and calls the loader.
            pos = start.index(expected_slots[index])
            if start[pos - 1] != factory or start[pos + 1] != '?RegisterObjectLoader@NiStream@@SAHPBDP6APAVNiObject@@XZ@Z':
                raise ValueError(f'Wrong NiAnimationSDM registration for {cls}')
    print(f'{arch}: checked {len(entries)} callback relocations, {len(required)} handlers, '
          f'5 NOINTERP rows, 4 position sampling/derivative/curvature rows, '
          f'4 curve comparisons, 11 typed stream pairs and slots, '
          f'11 typed Insert, STEP Boolean interpolation and 33 Allocate/Copy/Delete registrations, '
          f'71 class slots and {len(typed)} typed registrations.')


def run(arch, root, directory):
    cl, env = find_msvc(arch)
    build = root.resolve()
    report = json.loads((build / 'report.json').read_bytes())
    compiled = {row['source']: Path(row['object']) for row in report['results']
                if row['object'] and not row['error']}
    check_registrations(arch, compiled)
    objects = {path: compiled[path] for path in NUMERIC if path in compiled}
    if set(objects) != set(NUMERIC) or not all(is_native_coff(o, arch) for o in objects.values()):
        raise ValueError(f'{build} needs all native {arch} numeric objects')
    test = directory / (arch + '.cpp')
    test.write_text(test_source(), encoding='ascii')
    image = test.with_suffix('.exe')
    subprocess.run([cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/W4', '/WX',
                    '/I' + str(build / 'sources/include'), str(test), *map(str, objects.values()),
                    '/Fe' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:' + arch],
                   cwd=directory, env=env, check=True)
    subprocess.run([str(image)], cwd=directory, env=env, check=True, timeout=30)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for a in ('x86', 'x64'):
        parser.add_argument('--' + a, type=Path, default=Path('out') / a)
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-crt-') as scratch:
        for a in ('x86', 'x64'):
            run(a, getattr(args, a), Path(scratch))
