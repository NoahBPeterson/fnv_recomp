#!/usr/bin/env python3
"""Measure the Gamebryo base object providers against the eight Win32 BS libraries."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import subprocess

from build_native_modules import MODULES, MODULE_BUILD, archive, probe
from build_x64 import ROOT, compile_unit, find_msvc, is_native_coff
from link_x64 import compile_allocator
from x64_link_symbols import describe
from x64_sources import prepare_selected_tree


BUILD = MODULE_BUILD.parent / 'niobject-x86'
SOURCE = 'src/gamebryo2.2/corelibs/nimain/niloddata.cpp'
REFERENCE = 'src/gamebryo2.2/corelibs/nimain/nirefobject.cpp'
RANGE = 'src/gamebryo2.2/corelibs/nimain/nirangeloddata.cpp'
# Require the full scene stream. Test these objects with Scene, not with
# the independently linkable Gamebryo foundation.
SCENE_CONSUMERS = {
    'NiControllerChain': 'include/NiControllerChain.inl',
    'NiParticleRTTI': 'include/NiParticleRTTI.inl',
    'NiStringExtraData': 'src/gamebryo2.2/corelibs/nimain/nistringextradata.cpp',
    # Lookup uses BSSystem path normalization and the BSCore recursive lock.
    'BSTexturePaletteLookup': ['include/BSTexturePaletteLookup.inl', 'include/BSTexturePaletteMap.inl'],
    'NiLODNode': 'src/gamebryo2.2/corelibs/nimain/nilodnode.cpp',
    'NiRangeLODData': RANGE,
    'NiScreenLODData': 'src/gamebryo2.2/corelibs/nimain/niscreenloddata.cpp',
    'NiSortAdjustNode': 'src/gamebryo2.2/corelibs/nimain/nisortadjustnode.cpp',
    'NiSwitchNode': ['include/NiUpdatePacket.inl', 'src/gamebryo2.2/corelibs/nimain/niswitchnode.cpp'],
    'NiShadeProperty': 'src/gamebryo2.2/corelibs/nimain/nishadeproperty.cpp',
    'NiPropertyState': 'src/gamebryo2.2/corelibs/nimain/nipropertystate.cpp',
    'NiTextureTransform': ['src/gamebryo2.2/corelibs/nimain/nimath.cpp',
                           'src/gamebryo2.2/corelibs/nimain/nipoint2.cpp',
                           'src/gamebryo2.2/corelibs/nimain/nitexturetransform.cpp'],
    'NiTexturingProperty': ['include/NiTexturingProperty.inl', 'include/NiTextureMapCopy.inl',
                            'include/NiTextureMapModes.inl',
                            'src/gamebryo2.2/corelibs/nimain/nitexturingproperty_od_variant.cpp'],
    'NiVertexColorProperty': 'src/gamebryo2.2/corelibs/nimain/nivertexcolorproperty.cpp',
    'NiZBufferProperty': 'src/gamebryo2.2/corelibs/nimain/nizbufferproperty.cpp',
    'NiSpecularProperty': 'src/gamebryo2.2/corelibs/nimain/nispecularproperty.cpp',
    'NiDynamicEffect': 'src/gamebryo2.2/corelibs/nimain/nidynamiceffect.cpp',
    'NiLight': 'src/gamebryo2.2/corelibs/nimain/nilight.cpp',
    'NiAmbientLight': 'src/gamebryo2.2/corelibs/nimain/niambientlight.cpp',
    'NiDirectionalLight': 'src/gamebryo2.2/corelibs/nimain/nidirectionallight.cpp',
    'NiPointLight': 'src/gamebryo2.2/corelibs/nimain/nipointlight.cpp',
    'NiFrustum': 'src/gamebryo2.2/corelibs/nimain/nifrustum.cpp',
    'NiCamera': 'src/gamebryo2.2/corelibs/nimain/nicamera.cpp',
    'NiCollisionObject': 'src/gamebryo2.2/corelibs/nimain/nicollisionobject.cpp',
    'NiCollisionData': 'src/gamebryo2.2/corelibs/nicollision/nicollisiondata.cpp',
    'NiPickTraversal': ['include/NiPickQuery.inl', 'include/NiPickTraversal.inl'],
    'NiOBBTree': ['src/gamebryo2.2/corelibs/nicollision/' + file for file in (
        'niobbroot.cpp', 'niobbnode.cpp', 'niobbleaf.cpp', 'nicollisionutils.cpp')],
    'NiTransform': 'src/gamebryo2.2/corelibs/nimain/nitransform.cpp',
    'NiSkinMatrices': 'include/NiSkinMatrices.inl',
    'NiMeshStorage': 'include/NiMeshStorage.inl',
    'NiMeshData': ['include/NiMeshData.inl', 'include/NiMeshStream.inl', 'include/NiMeshEquality.inl'],
    'NiTriBasedGeomData': 'include/NiTriBasedData.inl',
    'NiTriShapeData': 'include/NiShapeData.inl',
    'NiTriStripsData': 'include/NiStripData.inl',
    'NiDynamicMeshData': ['include/NiDynamicShapeData.inl', 'include/NiDynamicStripData.inl'],
    'NiGeometryPrecache': 'include/NiGeometryPrecache.inl',
    # The game unit owns the stream, transform, world and geometry RTTI definitions.
    'NiGeometry': ['src/gamebryo2.2/corelibs/nimain/nigeometry.cpp',
                   'src/gamebryo2.2/corelibs/nimain/nibound_h_unit.cpp'],
    'NiSkinInstance': ['src/gamebryo2.2/corelibs/nimain/bsdismemberskininstance.cpp',
                       'src/gamebryo2.2/corelibs/nimain/niskininstance.cpp'],
    'NiSkinData': ['include/NiSkinData.inl', 'src/unmapped/sprintf_o2_variant.cpp'],
}
PROVIDERS = {
    'NiObject': [SOURCE, 'include/NiObjectExactType.inl', 'include/NiObjectExactCheck.inl'],
    'NiRefObject': REFERENCE,
    'NiMemObject': 'tools/x64/fnv_native_allocator.cpp',
    'NiViewerStrings': 'src/gamebryo2.2/corelibs/nimain/niviewerstrings.cpp',
    'NiRTTI': 'tools/x64/fnv_native_nirtti.inl',
    'NiStreamGroup': 'tools/x64/fnv_native_nistream_group.inl',
    'NiStrings': 'tools/x64/fnv_native_string_table.inl',
    'NiBound': 'src/gamebryo2.2/corelibs/nimain/nibound.cpp',
    'NiHandles': 'tools/x64/fnv_native_scene_handles.inl',
    'NiPickResults': 'include/NiPickResults.inl',
    'NiTriangleList': 'include/NiTriangleList.inl',
    'NiWorldBounds': 'include/NiWorldBounds.inl',
    'NiVisibility': 'include/NiVisibility.inl',
    'NiTriangleAccess': 'include/NiTriangleAccess.inl',
    'NiGeometryIterators': 'include/NiGeometryIterators.inl',
    'NiMeshRTTI': ['include/NiMeshRTTI.inl',
                   'src/gamebryo2.2/corelibs/nimain/nitristripsdata_o2_nood_variant.cpp'],
    'NiPropertyFlags': 'src/gamebryo2.2/corelibs/nimain/niproperty.cpp',
    'NiPoint3': 'src/gamebryo2.2/corelibs/nimain/nipoint3.cpp',
    'NiPoint3Length': 'src/gamebryo2.2/corelibs/nimain/console/nipoint3_h_unit.cpp',
    'NiPlane': 'src/gamebryo2.2/corelibs/nimain/niplane.cpp',
    'NiMatrix3': 'src/gamebryo2.2/corelibs/nimain/console/nimatrix3.cpp',
    'NiUIntMap': 'include/NiUIntMap.inl',
    'NiShaderRTTI': 'include/NiShaderRTTI.inl',
    'NiPropertyLookup': 'include/NiPropertyLookup.inl',
    'NiObjectNETEquality': 'tools/x64/NiObjectNETEquality.inl',
    'NiTextureRTTI': 'include/NiTextureRTTI.inl',
    'NiProcessorSpecificCode': ['src/staging/blk_00a60000_od.cpp',
                                'src/staging/blk_00a60000_od_o2_nood_variant.cpp'],
    'NiBoundingVolume': 'src/gamebryo2.2/corelibs/nicollision/niboundingvolume.cpp',
    'NiSphereBV': 'include/NiSphereBVStream.inl',
    'NiBox': 'src/gamebryo2.2/corelibs/nicollision/nibox.cpp',
    'NiBoxBV': 'include/NiBoxBVStream.inl',
    'NiOBBox': 'src/gamebryo2.2/corelibs/nicollision/niobbox.cpp',
    'NiBoxFit': 'include/NiBoxFit.inl',
    'NiHalfSpaceBV': 'include/NiHalfSpaceBVStream.inl',
    'NiCapsuleBV': 'include/NiCapsuleBVStream.inl',
    'NiSegment': 'src/gamebryo2.2/corelibs/nicollision/nisegment.cpp',
    'NiTrigon': 'src/gamebryo2.2/corelibs/nicollision/nitrigon.cpp',
    'NiSphereTriTest': 'include/NiSphereTriTest.inl',
    'NiCapsuleTriTest': 'include/NiCapsuleTriTest.inl',
    'NiSphereTriFind': 'include/NiSphereTriFind.inl',
    'NiCapsuleTriFind': 'include/NiCapsuleTriFind.inl',
    'NiBoxTriFind': 'include/NiBoxTriFind.inl',
    'NiHalfSpaceTriFind': 'include/NiHalfSpaceTriFind.inl',
    'NiIntersector': 'src/gamebryo2.2/corelibs/nicollision/niintersector.cpp',
    'NiBoxCapsuleIntersector': 'src/gamebryo2.2/corelibs/nicollision/niboxcapsuleintersector.cpp',
    'NiBoxSphereIntersector': 'src/gamebryo2.2/corelibs/nicollision/niboxsphereintersector.cpp',
    'NiBoxContacts': 'include/NiBoxContacts.inl',
    'NiSphereTest': 'include/NiSphereTest.inl',
    'NiBoxBoxTest': 'include/NiBoxBoxTest.inl',
    'NiCapsuleTests': 'include/NiCapsuleTests.inl',
    'NiHalfSpaceTests': 'include/NiHalfSpaceTests.inl',
    'NiCapsuleSphereIntersector': 'src/gamebryo2.2/corelibs/nicollision/nicapsulesphereintersector.cpp',
    'NiCapsuleCapsuleIntersector': 'src/gamebryo2.2/corelibs/nicollision/nicapsulecapsuleintersector.cpp',
    'NiCapsuleContacts': 'include/NiCapsuleContacts.inl',
    'NiHalfSpaceFind': 'include/NiHalfSpaceFind.inl',
    'NiSphereFind': 'include/NiSphereFind.inl',
    'NiBoxBoxFind': 'include/NiBoxBoxFind.inl',
    'NiCapsuleTriIntersector': 'src/gamebryo2.2/corelibs/nicollision/nicapsuletriintersector.cpp',
    'NiSphereTriIntersector': 'src/gamebryo2.2/corelibs/nicollision/nispheretriintersector.cpp',
    'NiBoxTriTest': 'include/NiBoxTriTest.inl',
    'NiHalfSpaceTriTest': 'include/NiHalfSpaceTriTest.inl',
    'NiCollisionConvert': 'include/NiCollisionConvert.inl',
    'NiSprintf': 'src/gamebryo2.2/corelibs/nisystem/console/nisystem_h_unit.cpp',
    'NiMeshNormals': ['src/gamebryo2.2/corelibs/nimain/' + file for file in (
        'console/nipoint3_console.cpp', 'nigeometrydata_od_variant.cpp',
        'console/nitrishapedata_console.cpp', 'console/nitristripsdata_console.cpp')],
    'NiGeometryBufferData': 'src/gamebryo2.2/corelibs/niconsolerenderer/nigeometrybufferdata.cpp',
    'NiMeshViewers': 'include/NiMeshViewers.inl',
    'NiSkinWeights': 'include/NiSkinWeights.inl',
    'NiCameraMatrix': 'include/NiCameraMatrix.inl',
    'NiUnionBV': ['src/gamebryo2.2/corelibs/nicollision/' + file for file in (
        'niunionbv.cpp', 'niunionbv_o2_noo1_nooy_noehsc_variant.cpp',
        'niunionbv_o2_noo1_nooy_variant.cpp', 'niunionbv_o2_noo1_variant.cpp',
        'niunionbv_o2_ob1_noo1_variant.cpp')],
    'NiShaderBase': 'include/NiShaderBase.inl',
    'NiD3DShaderState': 'include/NiD3DShaderState.inl',
    'NiShaderConstantMapBase': 'include/NiShaderConstantMapBase.inl',
    'NiShaderFactoryState': 'include/NiShaderFactoryState.inl',
    'NiGlobalConstantMap': 'include/NiGlobalConstantMap.inl',
    'NiGlobalConstantEntry': 'include/NiGlobalConstantEntry.inl',
    'NiShaderFactoryBase': 'include/NiShaderFactoryBase.inl',
    'NiShaderLibraryDesc': 'src/gamebryo2.2/corelibs/nimain/nishaderlibrarydesc.cpp',
    'NiShaderLibrary': 'src/gamebryo2.2/corelibs/nimain/nishaderlibrary.cpp',
    'NiD3DXShader': 'include/NiD3DXShader.inl',
    'NiFilename': 'include/NiFilename.inl',
    'NiPath': 'include/NiPath.inl',
    'NiSearchPath': 'src/gamebryo2.2/corelibs/nisystem/nisearchpath.cpp',
}


def build_providers(cl, env):
    units = json.loads((ROOT / 'build/units.json').read_bytes())['units']
    for folder in ('obj', 'logs'):
        (BUILD / folder).mkdir(parents=True, exist_ok=True)
    sources = BUILD / 'sources'
    # menu_storage.h includes headers relative to its tree. Keep its closure
    # alongside the new ABI for test_menu --niobject, without archiving Menu.
    # The processor selector and optimized callbacks have separate manifest
    # units. Keep both sets of compile flags in a single dispatch library.
    def members(source):
        return source if isinstance(source, list) else [source]

    selected = [src for value in PROVIDERS.values() for src in members(value) if src.startswith('src/')]
    selected.extend(src for value in SCENE_CONSUMERS.values() for src in members(value))
    prepare_selected_tree(ROOT, sources, [*selected, 'src/bsmenu/menu_storage.h', 'include/FnvLimbBones.h'], 'x86')
    for source in selected:
        if (sources / source).read_bytes() != (ROOT / source).read_bytes():
            raise ValueError(f'Unexpected native rewrite of {source}; check layout assertions')

    def compile_object(source):
        if source.endswith('.inl'):
            # Compile the same definitions that the game includes in larger
            # units, without pulling in unrelated classes from those units.
            implementation = sources / 'include' / Path(source).name
            if implementation.read_bytes() != (ROOT / source).read_bytes():
                raise ValueError(f'Stale native implementation: {source}')
            obj = BUILD / 'obj' / (implementation.stem + '.obj')
            subprocess.run([cl, '/c', '/nologo', '/MT', '/EHsc', '/Gy', '/O2', '/std:c++17',
                            '/W4', '/WX', '/wd4099', '/wd4201', '/Zc:sizedDealloc-',
                            '/FI' + str(sources / 'include/fnv_x64.h'), '/Fo' + str(obj),
                            '/Tp' + str(implementation)], cwd=BUILD, env=env, check=True)
            if not is_native_coff(obj, 'x86'):
                raise RuntimeError(f'Not a Win32 object: {obj}')
            return obj
        (index, unit), = [(i, u) for i, u in enumerate(units, 1) if u['source'] == source]
        result = compile_unit(index, unit, cl, env, BUILD, sources, False, 'x86')
        if result['error']:
            raise RuntimeError(f"{result['error']}: {result['log']}")
        return Path(result['object'])

    def compile_archive(source, name):
        return archive(cl, env, BUILD, name, [compile_object(src) for src in members(source)])

    for name, source in SCENE_CONSUMERS.items():
        compile_archive(source, name)
    definitions = {}
    for name, source in PROVIDERS.items():
        if name == 'NiMemObject':
            # The game owns these operators in allocator support, not NiSystem.
            allocator = compile_allocator(cl, env, BUILD, sources)
            definitions[name] = archive(cl, env, BUILD, name, [allocator])
        else:
            definitions[name] = compile_archive(source, name)
    return definitions


def compare_providers(cl, env, definitions):
    # Re-link both sides against the same libraries. Do not borrow the counts
    # of an earlier report, or add the rest of NiMain to the diagnostic.
    roots = {name: MODULE_BUILD for name in MODULES}
    groups = [(m,) for m in MODULES] + [MODULES]
    previous = MODULES
    for name in definitions:
        groups.append((name,))
        groups.extend((m, name) for m in previous)
        previous += (name,)
        groups.append(previous)
        # Singles and pairs are already probed above. Also test the entire
        # Gamebryo subset without any incidental definitions from BS modules.
        if len(previous) > len(MODULES) + 2:
            groups.append(previous[len(MODULES):])
    with ThreadPoolExecutor(3) as pool:
        results = pool.map(lambda group: probe(cl, env, BUILD, group, library_dirs=roots), groups)
        links = dict(zip(groups, results))

    previous = MODULES
    for name, symbols in definitions.items():
        result = write_report(links, previous, name, symbols)
        previous += (name,)
    return result


def write_report(links, previous, name, definitions):
    def delta(group):
        before, after = links[group], links[group + (name,)]
        old, new = set(before['unresolved']), set(after['unresolved'])
        conflicts = set(after['duplicate_definitions'])
        resolved = ((old - new) & definitions) - conflicts
        return dict(before=len(old), after=len(new), supplied=sorted(resolved),
                    other_removed=sorted(old - new - resolved), added=sorted(new - old),
                    duplicates_before=sorted(before['duplicate_definitions']),
                    duplicates_after=sorted(conflicts), linked=after['exit_code'] == 0)

    combined = delta(previous)
    report = dict(target='Win32', source=PROVIDERS[name], baseline=previous, combined=combined,
                  individual={m: delta((m,)) for m in previous},
                  provider=links[name,],
                  symbols={s: describe(s) for s in combined['supplied'] + combined['added']})
    if len(previous) > len(MODULES):
        report['gamebryo'] = delta(previous[len(MODULES):])
    path = BUILD / (name.lower() + '-link.json')
    path.write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(f"{name}: {len(combined['supplied'])} supplied, {len(combined['other_removed'])} other removed, "
          f"{len(combined['added'])} new; "
          f"{combined['before']} -> {combined['after']} missing. Report: {path}")
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--strict', action='store_true', help='Require the combined image to link')
    parser.add_argument('--strict-base', action='store_true',
                        help='Require the Gamebryo base to link without any BS libraries')
    args = parser.parse_args()
    if any(not (MODULE_BUILD / (name + '.lib')).is_file() for name in MODULES):
        parser.error('Run tools/build_native_modules.py first')
    cl, env = find_msvc('x86')
    result = compare_providers(cl, env, build_providers(cl, env))
    base = result['gamebryo']
    print(f"Gamebryo base alone: {base['after']} missing, {len(base['duplicates_after'])} duplicates, "
          f"linked={base['linked']}")
    if not result['combined']['linked']:
        print('Diagnostic only: the combined image did NOT link.')
        if args.strict:
            raise SystemExit(1)
    if args.strict_base and not base['linked']:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
