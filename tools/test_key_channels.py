#!/usr/bin/env python3
"""Check the Win32 key-query ABI and provider names in an animation build report."""

import argparse
import json
from pathlib import Path

from x64_frontier import Object


# PC slots 55..61 are consecutive. All but the channel count pop one word-sized
# argument (a 16-bit channel in a 4-byte stack slot), even on one-channel types.
QUERIES = (
    ('GetKeyChannelCount', 'GXZ'),
    ('GetColorKeyCount', 'IG@Z'),
    ('GetKeyType', '?AW4KeyType@NiAnimationKey@@G@Z'),
    ('GetKeyContent', '?AW4KeyContent@NiAnimationKey@@G@Z'),
    ('GetChannelKeys', 'PAVNiAnimationKey@@G@Z'),
    ('GetColorKeySize', 'EG@Z'),
    ('GetChannelPosed', '_NG@Z'),
)
TRACKS = ('NiBool', 'NiBoolTimeline', 'NiFloat', 'NiColor', 'NiPoint3',
          'NiQuaternion', 'NiTransform', 'NiPath', 'BSTreadTransf')


def check(objects):
    definitions = set()
    tables = {}
    for source, obj in objects.items():
        for sym in obj.symbols:
            if not sym or sym.storage != 2 or sym.section <= 0:
                continue
            definitions.add(sym.name)
            if sym.name.startswith('??_7') and sym.name.endswith('Interpolator@@6B@'):
                slots = {(offset - sym.value) // 4: target.name
                         for offset, target in obj.references(sym.section)}
                tables.setdefault(sym.name[4:].split('@')[0], []).append((source, slots))

    checked = 0
    providers = set()
    for track in TRACKS:
        cls = track + 'Interpolator'
        owner = 'NiBoolInterpolator' if track == 'NiBoolTimeline' else cls
        expected = {slot: f'?{name}@{owner}@@UBE{signature}'
                    for slot, (name, signature) in enumerate(QUERIES, 55)}
        providers.update(expected.values())
        timer = cls if track in ('NiTransform', 'NiPath', 'NiQuaternion') else 'NiKeyBasedInterpolator'
        expected[48] = f'?GetInterpolatorTimeRange@{timer}@@UBEXAAM0@Z'
        providers.add(expected[48])
        if track in ('NiBool', 'NiBoolTimeline'):
            expected[41] = '?IsBoolValueSupported@NiBoolInterpolator@@UBE_NXZ'
            expected[54] = '?IsNiBoolInterpolator@NiBoolInterpolator@@UBEPAV1@XZ'
            providers.update((expected[41], expected[54]))
        if track == 'NiPath':
            path_methods = {
                2: '?GetRTTI@NiPathInterpolator@@UBEPBVNiRTTI@@XZ',
                18: '?MakeClone@NiPathInterpolator@@UAEPAVNiObject@@AAVCloningProcess@@@Z',
                19: '?LoadBinary@NiPathInterpolator@@UAEXAAUNiStream@@@Z',
                20: '?LinkObject@NiPathInterpolator@@UAEXAAUNiStream@@@Z',
                21: '?RegisterStreamables@NiPathInterpolator@@UAE_NAAUNiStream@@@Z',
                22: '?SaveBinary@NiPathInterpolator@@UAEXAAUNiStream@@@Z',
                23: '?IsEqual@NiPathInterpolator@@UBE_NPAVNiObject@@@Z',
                24: '?GetViewerStrings@NiPathInterpolator@@UAEXPAV?$NiTPrimitiveArray@PBD@@@Z',
                26: '?ProcessClone@NiPathInterpolator@@UAEXAAVCloningProcess@@@Z',
                35: '?UpdateTransform@NiPathInterpolator@@UAE_NMPAVNiObjectNET@@AAVNiQuatTransform@@@Z',
                46: '?IsTransformValueSupported@NiPathInterpolator@@UBE_NXZ',
                49: '?SetActiveTimeRange@NiPathInterpolator@@UAEXMM@Z',
                50: '?CloneForTimeRange@NiPathInterpolator@@UAEPAVNiInterpolator@@MM@Z',
            }
            expected.update(path_methods)
            providers.update(path_methods.values())
            providers.update((
                '?GenPathInterp@NiPathInterpolator@@QAE?AVNiPoint3@@IIM@Z',
                '?FindKeyPair@NiPathInterpolator@@QAEXMAAI0AAM@Z',
                '?CalcRefFrame@NiPathInterpolator@@QAEXIIMPAVNiMatrix3@@@Z',
            ))
        # The legacy quaternion factory does not yet emit its own method table.
        # Its definitions must still be present; check dispatch as soon as it does.
        if cls not in tables and track != 'NiQuaternion':
            raise ValueError(f'missing compiled {cls} table')
        for source, slots in tables.get(cls, []):
            for slot, name in expected.items():
                if slots.get(slot) != name:
                    raise ValueError(f'{source}: slot {slot}: {slots.get(slot)} instead of {name}')
            checked += 1
    if providers - definitions:
        raise ValueError(f'missing channel providers: {sorted(providers - definitions)}')
    kinds = sum(t + 'Interpolator' in tables for t in TRACKS)
    print(f'Win32: {len(providers)} typed methods, {checked} compiled tables across {kinds} classes passed.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report', type=Path, help='Win32 report.json with animation objects')
    args = parser.parse_args()
    results = json.loads(args.report.read_bytes())['results']
    check({row['source']: Object(Path(row['object'])) for row in results
           if not row['error'] and row['object']})
