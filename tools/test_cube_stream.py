#!/usr/bin/env python3
"""Exercise the actual Win32 cube-map unit with the native scene/stream libraries."""
from pathlib import Path
import subprocess

from build_niobject import BUILD as NI_BUILD, PROVIDERS
from build_native_modules import MODULE_BUILD
from build_native_support import BUILD as SUPPORT
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, section
from test_shader_formats import legacy_formats
from x64_sources import prepare_selected_tree

OUT = ROOT / 'out' / 'cube-stream-x86'
MAIN = 'src/gamebryo2.2/corelibs/nimain/'
CUBE = MAIN + 'nisourcecubemap.cpp'
STREAM = MAIN + 'nistream.cpp'
IMAGE = MAIN + 'niimageconverter.cpp'
UNITS = [CUBE]
MANAGER = 'src/bsshader/bsshadermanager_nogf_variant.cpp'
UTIL = 'src/bsshader/bsshaderutil.cpp'
CLEANUP = 'src/staging/blk_00b60000_o2.cpp'
SAVE = 'src/fallout/misc/saveload/bgssaveloadheader.cpp'


def mesh_dispatch_bodies():
    # Keep the compiled scene library's NiGeometry base and controller chain.
    # Use test subclasses to avoid pulling the entire NIF factory into the test.
    visitor = section('src/fallout/ai/actor_o2_variant.cpp', 'void __cdecl bhkForceController_RemoveForce(')
    if 'apObject->GetController(' not in visitor or 'apObject->IsSceneNode()' not in visitor:
        raise RuntimeError('Expected the native scene controller visitor')
    resizable = MAIN + 'bsresizabletrishape.cpp'
    segmented = MAIN + 'bssegmentedtrishape.cpp'
    tri = MAIN + 'nitrishape.cpp'
    bodies = '\n'.join((
        visitor,
        section('src/fallout_shared/globalfunc.cpp', 'bool HasMorpherController(NiAVObject*'),
        section('src/fallout_shared/tesobjectcell.cpp', 'void __cdecl UpdateControllersRecursive('),
        section(resizable, 'static void PublishLocalBound('),
        section(resizable, 'void* BSResizableTriShape::GetBoundingVolume()'),
        section(resizable, 'void BSResizableTriShape::SetLocalBound('),
        section(segmented, 'void BSSegmentedTriShape::FinalizeEntries()'),
        *(section(path, 'void ' + owner + '::' + entry + '(')
          for entry in ('RenderImmediate', 'RenderWithRenderer')
          for path, owner in ((tri, 'NiTriShape'), (resizable, 'BSResizableTriShape'),
                              (segmented, 'BSSegmentedTriShape'))),
    ))
    return (bodies.replace('BSResizableTriShape', 'TestResizable')
            .replace('BSSegmentedTriShape', 'TestSegmented').replace('NiTriShape', 'TestTriangles'))


def segment_bodies():
    mesh = MAIN + 'bssegmentedtrishape'
    node = 'src/bgsterrainnode.cpp'
    block = 'src/fallout_shared/distant terrain system/bgsdistantobjectblock.cpp'
    cell = 'src/fallout_shared/tesobjectcell.cpp'
    fields = section('include/TESObjectCELL.h', '    enum class LODByte ', end='    void FadeToHighDetail();')
    if 'return loadedFade;' not in fields or 'return attachmentState[' not in fields:
        raise RuntimeError('Expected native LOD state and timer')
    (OUT / 'cell_lod_fields.inl').write_text(fields, encoding='latin1')
    cell_check = section('src/fallout_shared/tes.cpp', 'bool TES::IsCellBuffered(')
    if 'switch (pObj->cCellState)' not in cell_check:
        raise RuntimeError('Expected native cell-state reader')
    bodies = '\n'.join((
        cell_check,
        section(cell, 'void TESObjectCELL::FadeToHighDetail()'),
        section(cell, 'unsigned char TESObjectCELL::GetLODFadeState()'),
        section(node, 'NiAVObject* BGSDistantObjectBlock::GetMesh('),
        *(section(block, 'void BGSDistantObjectBlock::' + method + '(')
          for method in ('EnableStingerRenderAll', 'UpdateStingerVisibility', 'EnableAllStingerVisibility')),
        section('src/fallout_shared/distant terrain system/bgsterrainchunk.cpp',
                'unsigned int BSSegmentedTriShape::GetSegmentCount()'),
        section(mesh + '_od_variant.cpp', 'bool BGSTerrainNode::BGSTerrainNode_CheckIntersectsLoadedRange()'),
        section(node, 'bool BSSegmentedTriShape::IsSegmentEmpty('),
        *(section(mesh + '.cpp', 'void BSSegmentedTriShape::' + method + '(')
          for method in ('SetEntryActive', 'DisableEntry', 'FinalizeEntries', 'ResetRecordSelection')),
        section(node, 'static void UpdateLoadedSegments('),
        section(node, 'void BGSTerrainNode::UpdateWaterVisibility('),
    ))
    return (bodies.replace('BGSTerrainNode_CheckIntersectsLoadedRange', 'InRange')
            .replace('BGSTerrainNode', 'SegmentNode').replace('BSSegmentedTriShape', 'SegmentShape')
            .replace('TESWorldSpace', 'SegmentWorld').replace('g_TES->', 'segmentTES.')
            .replace('TES::', 'SegmentTES::').replace('TESObjectCELL', 'SegmentCell'))


def distant_scene_bodies():
    # Keep real list, scene, and smart-pointer operations. Observe the renderer
    # boundary instead of linking a device and opening a game world.
    block = 'src/fallout_shared/distant terrain system/bgsdistantobjectblock.cpp'
    attach = section(block, 'void BGSDistantObjectBlock::Attach()')
    if attach.count('    Prepare();') != 1:
        raise RuntimeError('Unexpected distant block preparation boundary')
    return '\n'.join((
        section('src/generated/global_object_initializers2.cpp',
                'BSSimpleList<BGSDistantObjectBlock*> g_011d8524;', end=';'),
        section(block, 'int DAT_011d8510 =', end=';'),
        section(block, 'int DAT_011d8514 =', end=';'),
        *(section(block, sig) for sig in (
            'bool BGSDistantObjectBlock::IsHighPriority() const', 'NiAVObject* BGSDistantObjectBlock::GetNode(',
            'void BGSDistantObjectBlock::AddSelfToGlobalList()', 'void BGSDistantObjectBlock::RemoveFromGlobalList()',
            'bool BGSDistantObjectBlock::IsInGlobalList()')),
        section(block, 'void BGSDistantObjectBlock::Detach()'),
        attach.replace('    Prepare();', '    ObserveDistantPreparation(*this);'),
    )).replace('owner->pManager->GetLODObjectRoot()', 'distantRoot.GetLODObjectRoot()')


def terrain_visibility_bodies():
    # Only replace receivers, never the method bodies or comparisons.
    # No world or renderer startup is required to test these decisions.
    chunk = 'src/fallout_shared/distant terrain system/bgsterrainchunk.cpp'
    scene = 'src/staging/blk_006e0000_od.cpp'
    water = 'src/fallout_shared/teswater.cpp'
    world = 'src/fallout_shared/tesworldspace.cpp'
    offsets = 'tools/x64/fnv_native_tes_world_offsets.inl'
    header = native('include/TESWorldSpace.h')
    record = header[header.index('    struct RecordReferences'):header.index('    RecordReferences& RecordState();')]
    constructor = section(world, 'TESWorldSpace::TESWorldSpace()')
    if constructor.index('InitializePersistentRefData();') > constructor.index('InitializeData_00583070();'):
        raise RuntimeError('World record initialized before its storage')
    if 'RecordState() = source->RecordState();' not in section(world, 'void WorldSpaceCopyMethods::TESWorldSpace_Copy('):
        raise RuntimeError('Missing world record copy')
    if 'RecordState() = {};' not in section(offsets, 'void TESWorldSpace::InitializeData_00583070()'):
        raise RuntimeError('Missing world record reset')
    lists = native('src/bscore/bssimplelist.cpp')
    begin = lists.index('// Default constructor for BSSimpleList')
    # Take the generic list and terrain specializations only. The reference-
    # counted image-space list between them has separate ownership tests.
    generic_end = lists.index('\n}', lists.index('template<class T> void RemoveSourceItem(', begin)) + 2
    chunks = lists.index('class BGSTerrainChunk;', generic_end)
    end = lists.index('#include <windows.h>', chunks)
    parts = [
        lists[begin:generic_end],
        lists[chunks:end],
        section('src/bsshader/bsshaderpplightingproperty_h_unit.cpp', 'unsigned int BGSTerrainManager::GetMinLevel()'),
        *(section(scene, decl) for decl in (
            'void BGSTerrainChunk::AddSelfToList()', 'void BGSTerrainChunk::RemoveFromTerrainChunksList()',
            'bool BGSTerrainNode::BGSTerrainNode_CheckMeshSolid(',
            'bool BGSTerrainNode::BGSTerrainNode_CheckMeshSolidUnderMe(')),
        *(section(chunk, decl) for decl in (
            'bool BGSTerrainNode::IsSplit()', 'bool BGSTerrainNode::IsPersistent()',
            'void BGSTerrainChunk::Hide()', 'void BGSTerrainChunk::Show()',
            'void BGSTerrainChunk::ShowNormalDetail()', 'void BGSTerrainChunk::ShowMinimumDetail()',
            'void BGSTerrainManager::ShowMinimumDetail()')),
        section(water, 'void BGSTerrainManager::ShowNormalDetail()'),
        *(section(world, sig) for sig in (
            'bool TESWorldSpace::GetParentUseFlag(', 'TESWorldSpace* TESWorldSpace::GetParentWorld(',
            'BGSTerrainManager* TESWorldSpace::GetWorldTerrainManager()')),
        'struct WaterRecordOwner {\n' + record + '''    NativeWorldReferenceIndex* persistentRefs = nullptr;
    RecordReferences& RecordState();
    void InitializePersistentRefData();
    void ClearPersistentRefData();
    void DestroyPersistentRefData();
};''',
        section(offsets, 'class NativeWorldReferenceIndex', end='\n};').replace('TESWorldSpace::', 'WaterRecordOwner::'),
        *(section(offsets, decl, end=end).replace('TESWorldSpace::', 'WaterRecordOwner::')
          for decl, end in (
              ('TESWorldSpace::RecordReferences& TESWorldSpace::RecordState()', '\n}'),
              ('void TESWorldSpace::InitializePersistentRefData()', ' }'),
              ('void TESWorldSpace::ClearPersistentRefData()', '\n}'),
              ('void TESWorldSpace::DestroyPersistentRefData()', '\n}'))),
        section(water, 'static float CurrentLODWaterHeight()'),
        section(water, 'bool BGSTerrainManager::GetCurrentWorldHasLOD()'),
        section(water, 'unsigned char DAT_011f5b3c =', end=';'),
        section(water, 'void BSSegmentedTriShape_SetSystemDisabled(unsigned char value)\n{'),
        section(water, 'void BGSTerrainManager::DisableBlockVisibility()'),
        section(water, 'void BGSTerrainManager::EnableBlockVisibility()'),
    ]
    return ('\n'.join(parts).replace('BGSTerrainNode::', 'VisibilityNode::')
            .replace('BGSTerrainManager::', 'VisibilityManager::')
            .replace('BGSTerrainManager*', 'VisibilityManager*').replace('TESWorldSpace', 'VisibilityWorld')
            .replace('g_TES->', 'visibilityTES.').replace('DAT_011f5b3c', 'visibilityDisabled')
            .replace('BGSTerrainChunk', 'VisibilityChunk').replace('g_011d8624', 'visibilityChunks'))


def terrain_bodies():
    # Compile the production bodies with fixture receivers. This isolates
    # the TESWorldSpace-specific filename/dispatch and renderer constructors.
    base = 'src/fallout_shared/distant terrain system/bgsterrainchunk'
    copies = 'src/staging/blk_006e0000_od.cpp'
    task = 'BGSTerrainChunkLoadTask'
    return '\n'.join((
        section('include/NiTArray.h', 'template <class T, class TAlloc> inline T& NiTArray<T, TAlloc>::GetAt(', end=' }'),
        section('src/bscore/bssimplearray.h', 'NiAVObject* NiNode::GetAt('),
        *(section('src/generated/global_object_initializers.cpp', 'NiPointer<NiNode> g_' + key + '(', end=';')
          for key in ('011d86bc', '011d86a8', '011d8690')),
        section('src/fallout/misc/main.cpp', 'void BGSTerrainManager::SetTreeNode('),
        section('src/fallout/misc/main.cpp', 'void BGSTerrainManager::DeallocateStaticNodes()'),
        section(copies, 'static void EnsureTerrainRoots('),
        *(section('src/staging/blk_004e0000_od.cpp', 'NiNode* BGSTerrainManager::' + name + '()')
          .replace('BGSTerrainManager::', 'TerrainRootReader::')
          for name in ('GetTreeNode', 'GetLODLandRoot', 'GetLODObjectRoot')),
        section(MAIN + 'niextradata.cpp', 'inline NiFixedString::operator const char*() const'),
        section(base + '.cpp', 'unsigned int BSSegmentedTriShape::GetSegmentCount()'),
        section(base + '_ctx_variant.cpp', 'static void RetainTerrainObjects(')
        .replace(task + '& task', 'TerrainRequest& task'),
        section(base + '.cpp', 'void BGSTerrainChunkLoadTask::Finish()')
        .replace(task + '::', 'TerrainRequest::'),
        *(section(copies, 'void ' + task + '::' + method + '(').replace(task + '::', 'TerrainRequest::')
          for method in ('CopyTerrain', 'CopyReflection', 'CopyRoot')),
        section(copies, 'void BGSTerrainChunk::OnLoadFinished()')
        .replace('BGSTerrainChunk::', 'TerrainResult::'),
    ))


def queue_bodies():
    loader = 'src/fallout_shared/modelloader.cpp'
    archive = 'src/bssystem/archive.cpp'
    palette = MAIN + 'bstexturepalette.cpp'
    entries = 'src/staging/blk_00a60000_o2.cpp'
    terrain = 'src/fallout_shared/distant terrain system/bgsterrainchunk.cpp'
    block = 'src/fallout_shared/distant terrain system/bgsdistantobjectblock.cpp'
    return '\n'.join((
        section(archive, 'extern "C" const char kDataPrefix[] =', 'unsigned int __cdecl GetPathHash('),
        section(archive, 'bool __cdecl CleanPath('),
        section(archive, 'void __cdecl FileNameHash::CreateDirectoryAndFileHashes('),
        section('src/bscore/bsspinlock_h_unit.cpp', 'void RecursiveSpinLock::Lock('),
        section(entries, 'TextureCacheMap::TextureCacheMap()', end=' {}'),
        section(entries, 'void TextureCacheMap::BSTexMap_RemoveAll('),
        section(entries, 'void TextureCacheMap::BSTexMap_Remove('),
        section(entries, 'BSTexMapItem* __cdecl BSTexturePalette_GetItemFor('),
        section(entries, 'unsigned int GetTextureSizeLevel('),
        section(palette, 'BSTexMapItem::BSTexMapItem('),
        section(palette, 'BSTexMapItem::~BSTexMapItem('),
        section(palette, 'BSTexMapItem* TextureCacheMap::FindOrInsertTexture('),
        section(palette, 'BSFileEntry* __cdecl TextureFileEntrySetter::FindEntryForTexture('),
        section(palette, 'void __cdecl TextureFileEntrySetter::SetTexture('),
        section(palette, 'bool BSTexturePalette_RemoveTexture('),
        section(entries, 'BSTexMapItem* BSFileEntryMap::BSEntryMap_Remove('),
        section(entries, 'bool BSFileEntryMap::GetByKey('),
        section(entries, 'void BSFileEntryMap::SetAt('),
        section(entries, 'void BSFileEntryMap::BSEntryMap_RemoveAll('),
        section(terrain, 'static void FinishLODChildren('),
        section(block, 'static void SetDistantAlpha('),
        section('src/staging/blk_00440000_od.cpp', 'void NiGeometryData::SetByteAtOffset38(unsigned char'),
        section(MAIN + 'nigeometrydata.cpp', 'void NiGeometryData::SetCompressFlags(unsigned char'),
        section(block, 'static void SetDistantGeometryFlags('),
        section(block, 'static void RetainDistantObjects('),
        'template <class Task>\n' + section(block, 'static void PublishDistantObjects('),
        section(loader, 'static unsigned char LODFileIndex('),
        section(loader, '// Independent slots in the PC TLS template:'),
        section(loader, 'QueuedTexture::~QueuedTexture() = default;', end=';'),
        section(loader, 'NiRenderer* NiXenonRenderer_GetRenderer()\n{'),
        *(section(loader, decl) for decl in (
            'bool ModelLoader::IsLoadTexturesDegraded()', 'bool ModelLoader::SetLoadTexturesDegraded(',
            'void __cdecl NiTexture_SetLoadMethod(', 'unsigned int __cdecl NiTexture_GetLoadMethod()',
            'unsigned int BSFileEntry::Size()', 'unsigned int BSFileEntry::Offset()',
            'int NiTexture::NiTexture_GetTextureQualityLevel()', 'void __cdecl FindTextureByEntry(',
            'void BSFileEntryMap::BSEntryMap_GetAt(', 'unsigned BSFileEntryMap::Index(',
            'QueuedTexture::QueuedTexture(NiTexture*', 'QueuedTexture::QueuedTexture(const char*',
            'QueuedTexture::QueuedTexture(BSFileEntry*', 'void QueuedTexture::UnlinkFromQueue()',
            'void QueuedTexture::DispatchToManager()', 'void QueuedTexture::Finish()',
            'void QueuedTexture::Cancel(', 'bool QueuedTexture::GetDescription(',
            'unsigned char QueuedTexture::GetFileIndex()', 'bool QueuedTexture::GetInQueuedTextureMap()',
            'void QueuedTexture::SetInQueuedTextureMap(', 'bool QueuedTexture::GetLoadDegraded()',
            'void QueuedTexture::SetLoadDegraded(', 'bool ModelLoader::ReuseQueuedTexture(',
            'static bool NeedsTextureLoad(', 'static bool NotifyTextureParent(',
            'bool ModelLoader::QueueTexture(BSFileEntry*', 'bool ModelLoader::QueueTexture(const char*')),
        section('src/fallout_shared/modelloader_ctx_variant.cpp', 'void QueuedTexture::Run()'),
    ))


def check_leaf_layout(cl, env, sources):
    # Exercise the generated assertions, not just the checked-in header.
    include = sources / 'include'
    text = (include / 'SpeedTreeLeafConstants.h').read_text(encoding='latin1')
    check = 'offsetof(Group, billboardRight) == 0x20'
    if text.count(check) != 1:
        raise RuntimeError('Missing generated leaf billboard layout assertion')
    probe = OUT / 'bad_leaf_offset.cpp'
    probe.write_text(text.replace(check, 'offsetof(Group, billboardRight) == 0x30'), encoding='latin1')
    result = subprocess.run([cl, '/nologo', '/std:c++17', '/Zs', '/I' + str(include), str(probe)],
                            cwd=OUT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, errors='replace')
    if not result.returncode or not any('C2338' in line and 'PC billboard constants' in line
                                        for line in result.stdout.splitlines()):
        raise RuntimeError(f'Expected rejection of swapped billboard rows: {result.stdout}')
    print('Win32: generated leaf row offset check rejected the wrong row', flush=True)


def run():
    cl, env = find_msvc('x86')
    sources = OUT / 'sources'
    OUT.mkdir(parents=True, exist_ok=True)
    param = 'src/bsshader/imagespaceshaderparam.cpp'
    prepare_selected_tree(ROOT, sources, UNITS + [MAIN + 'bstexturepalette_maps.h', param, 'include/ImageSpaceBlurTable.h'], 'x86')
    check_leaf_layout(cl, env, sources)
    # Isolate the actual lifetime unit from unrelated GPU constant-map creation.
    # Keep its real map policy separate from the clone collision fixture.
    start = native(param).split('// Releases and reallocates the vertex and pixel constant arrays,', 1)
    if len(start) != 2 or 'ImageSpaceShaderParam::~ImageSpaceShaderParam()' not in start[0]:
        raise RuntimeError('Expected shader parameter lifetime definitions')
    lifetime = sources / 'src/bsshader/shader_lifetime_test.cpp'
    lifetime.write_text('\n'.join((
        start[0],
        section(param, 'void ImageSpaceShaderParam::SetRenderState('),
        section(param, 'void ImageSpaceShaderParam::ClearConstantGroups('),
        '#include "imagespace_shader_lifetime_smoke.inl"',
    )), encoding='latin1')
    (OUT / 'texture_queue_bodies.inl').write_text(queue_bodies(), encoding='latin1')
    (OUT / 'terrain_queue_bodies.inl').write_text(terrain_bodies(), encoding='latin1')
    (OUT / 'terrain_segment_bodies.inl').write_text(segment_bodies(), encoding='latin1')
    (OUT / 'mesh_dispatch_bodies.inl').write_text(mesh_dispatch_bodies(), encoding='latin1')
    type_checks = '\n'.join((
        section('src/fallout_shared/animation.cpp', 'NiObject* __cdecl NiObject_DynamicCast('),
        section('src/fallout/interface/menus/specialbookmenu.cpp', 'static NiShadeProperty* BookLightingProperty('),
    ))
    (OUT / 'controller_type_checks.inl').write_text(type_checks, encoding='latin1')
    (OUT / 'terrain_visibility_bodies.inl').write_text(terrain_visibility_bodies(), encoding='latin1')
    (OUT / 'distant_scene_bodies.inl').write_text(distant_scene_bodies(), encoding='latin1')
    bodies = '\n'.join((
        section(STREAM, 'static __forceinline unsigned int& StreamPosition(', end=' }'),
        section(STREAM, 'static __forceinline NiBinaryStream::ReadFunction& StreamReadCallback(', end=' }'),
        section(STREAM, 'inline void NiBinaryStream::ReadComp('),
        section(STREAM, 'void NiStream::ReadCString('),
        section(IMAGE, 'char* NiImagePath::platformDirectory =', end=';'),
        section(IMAGE, 'char* NiImagePath::CreatePlatformPath('),
        section(MAIN + 'nitexture.cpp', 'void NiTexture::LoadBinary('),
        section('src/bsmenu/tileimage.cpp', 'inline void NiTexture::IncRefCount()'),
        section('src/bsmenu/tileimage.cpp', 'inline void NiTexture::DecRefCount()'),
        section('src/generated/global_object_initializers.cpp',
                'NiPointer<NiTexture> ScreenCustomSplatter::textures[3];', end=';'),
        section('src/generated/global_object_initializers.cpp',
                'NiPointer<NiCamera> ScreenCustomSplatter::camera;', end=';'),
        section('src/generated/global_object_initializers.cpp',
                'NiPointer<NiNode> ScreenCustomSplatter::root;', end=';'),
        section('src/fallout_shared/screencustomsplatter.cpp', 'unsigned char ScreenCustomSplatter::enabled;', end=';'),
        section('src/bsshader/imagespacemanager.cpp', 'unsigned char ImageSpaceBlur::enabled;',
                'NiPoint3 ImageSpaceBlur::location;', end=';'),
        section('src/bsshader/bsshadermanager.cpp', 'const NiCamera* BSShaderCamera::current =', end=';'),
        section(param, 'void ImageSpaceShaderParam::SetShaderConstantVector4(int index, float x,'),
        section(param, 'void ImageSpaceShaderParam::SetShaderConstantVector4(int index, const float*'),
        section(param, 'void ImageSpaceShaderParam::SetVertexConstantVector4('),
        section(param, 'void ImageSpaceShaderParam::CopyParamData('),
        section('src/bsshader/imagespaceeffectblur.cpp', 'ImageSpaceBlurTable g_imageSpaceBlurTable =', end='\n};'),
        section('src/bsshader/bsshaderproperty.cpp', 'bool BSPreviousCamera::frozen =',
                'void __cdecl BSPreviousCamera::ToggleFreeze()'),
        section('src/bsshader/tallgrassshader.cpp', 'namespace BSPreviousCamera',
                'void __cdecl BSPreviousCamera::Save('),
        section('src/bsshader/imagespacemanager.cpp', '__forceinline NiPoint3 NiPoint3::operator-('),
        section('src/bsshader/imagespacemanager.cpp', 'namespace fnv_00b8bb70 {',
                end='}  // namespace fnv_00b8bb70'),
        section('src/bsshader/speedtreeleafshader.cpp', 'namespace SpeedTreeLeafConstants',
                'const char BSShaderConstantNames::grouped[] =', end=';'),
        section('src/staging/blk_00ba0000_o2.cpp', 'void __cdecl Runtime_UpdateState_00bb1390('),
        section('src/staging/blk_00ba0000_o2.cpp', 'void __cdecl SpeedTreeLeafShader_UpdateScaleAdjustment()\n{'),
        section('src/fallout/misc/main.cpp', 'void __cdecl ImageSpaceEffectFullScreenBlur_CheckCamera('),
        section('src/staging/blk_00ba0000_o2.cpp', 'int ImageSpaceEffectFullScreenBlur_IsActive()'),
        section('src/fallout/misc/main.cpp', 'bool ScreenCustomSplatter::IsActiveSplatter()'),
        section('src/fallout/misc/main.cpp', 'NiCamera* ScreenCustomSplatter::GetCamera()'),
        section('src/fallout/misc/main.cpp', 'NiNode* ScreenCustomSplatter::GetCurrentRoot()'),
        section('src/staging/blk_004c0000_od.cpp', 'void ScreenCustomSplatter::Shutdown()'),
        section(MANAGER, 'NiTexture::TextureFormatPreferences DAT_011a9598 =', end=';'),
        section(MANAGER, 'extern const NiPixelFormat DAT_011aa2e8(', end=';'),
        section(MANAGER, 'extern const NiPixelFormat DAT_011aaac8(', end=';'),
        # gNiPoint3StartupSrc is already owned by NiMeshNormals.lib.
        legacy_formats(),
        section(UTIL, 'class BSShaderUtil // src:', end='\n};'),
        section(UTIL, 'NiFixedString* DAT_011fa050 =', end=';'),
        section(UTIL, 'NiFixedString* DAT_011fa054 =', end=';'),
        section(UTIL, 'void BSShaderUtil::InitSDM()'),
        section(CLEANUP, 'static inline void DeleteHolder('),
        section(CLEANUP, 'void __cdecl ReleaseStringHolders()'),
        section(SAVE, 'NiTexture* __cdecl BGSSaveLoadHeader_LoadHeaderScreenshot('),
    ))
    (OUT / 'cube_stream_bodies.inl').write_text(bodies, encoding='latin1')
    # BSShader owns the PC NiAVObject::AttachProperty entry point at 00439410.
    libs = [SUPPORT / 'Scene.lib', SUPPORT / 'IO.lib', MODULE_BUILD / 'BSCore.lib', MODULE_BUILD / 'BSShader.lib']
    libs.append(MODULE_BUILD / 'BSMain.lib')
    libs.extend(NI_BUILD / (name + '.lib') for name in PROVIDERS)
    if not all(path.is_file() for path in libs):
        raise RuntimeError('Build the Win32 Gamebryo and native support libraries first')
    for opt in ('Od', 'O2'):
        image = OUT / ('cube-' + opt + '.exe')
        subprocess.run([
            cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/UNDEBUG', '/' + opt, '/MP2',
            '/Zc:sizedDealloc-', '/FIintrin.h', '/FI' + str(sources / 'include/fnv_x64.h'),
            '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(sources / 'include'),
            '/I' + str(ROOT / 'tools/x64'), '/I' + str(OUT), *(str(sources / unit) for unit in UNITS),
            str(lifetime),
            str(ROOT / 'tools/x64/fnv_native_global_new.cpp'),
            str(ROOT / 'tools/x64/texture_viewers_smoke.cpp'),
str(ROOT / 'tools/x64/cube_stream_smoke.cpp'), *map(str, libs), 'advapi32.lib',
            '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=OUT, env=env, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 cube stream executable')
        subprocess.run([image, OUT / 'cube_stream_bodies.inl'], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
