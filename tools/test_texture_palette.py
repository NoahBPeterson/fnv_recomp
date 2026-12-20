#!/usr/bin/env python3
"""Win32 Gamebryo texture palette: real lookup/removal, lock and allocator."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section
from x64_sources import prepare_selected_tree

NI = 'src/gamebryo2.2/corelibs/nimain/'
PALETTE = NI + 'bstexturepalette.cpp'
CACHE = 'src/staging/blk_00a60000_o2.cpp'
ARCHIVE = 'src/bssystem/archive.cpp'
SPIN = 'src/bscore/bsspinlock_h_unit.cpp'
LIMIT = 'src/staging/blk_00860000_od.cpp'
MANAGER = 'src/bsshader/bsshaderpplightingproperty.cpp'
TILE = 'src/bsmenu/tileimage.cpp'
CELL = 'src/fallout_shared/tesobjectcell.cpp'
SHADER = 'src/bsshader/bsshadermanager_nogf_variant.cpp'


def tile_bodies():
    return '\n'.join((
        section(TILE, 'inline NiFixedString& NiFixedString::operator=(const char* pc)'),
        section(SHADER, 'NiTexture::TextureFormatPreferences DAT_011a9598 =', end='\n};'),
        section(TILE, 'namespace L {', 'struct NiTexturePtr', end='\n};\n}'),
        section(TILE, 'void TileImage_ConvertToActualFilename('),
        section(TILE, 'void TileImage::AddToTesTextures('),
    ))


def map_bodies():
    return '\n'.join((
        section('src/fallout_shared/tesworldspace.cpp', 'bool TESObjectCELL::IsCellInterior() const'),
        section('tools/x64/fnv_native_tes_cell_offset.inl', 'bool TESObjectCELL::IsInterior()', end=' }'),
        section(CELL, 'void TESObjectCELL::GetExteriorLocalMapTexture('),
        section(CELL, 'void BSRenderedTexture::ClearRenderedTextures()'),
    ))


def bodies():
    loader = 'src/fallout_shared/modelloader.cpp'
    return '\n'.join((
        section(loader, 'int NiTexture::NiTexture_GetTextureQualityLevel('),
        section(loader, 'void __cdecl FindTextureByEntry('),
        section(loader, 'void BSFileEntryMap::BSEntryMap_GetAt('),
        section(loader, 'unsigned BSFileEntryMap::Index('),
        section(CACHE, 'bool BSFileEntryMap::GetByKey('),
        section(CACHE, 'void BSFileEntryMap::SetAt('),
        section(CACHE, 'void BSFileEntryMap::BSEntryMap_RemoveAll('),
        section(SPIN, 'void RecursiveSpinLock::Lock('),
        section(ARCHIVE, 'extern "C" const char kDataPrefix[] =', 'unsigned int __cdecl GetPathHash('),
        section(PALETTE, 'int BSTexturePalette_MaxTexturesToPurge =', end=';'),
        section(LIMIT, 'void BSTexturePalette_SetMaxTexturesToPurge('),
        section(LIMIT, 'int __cdecl BSTexturePalette_GetMaxTexturesToPurge('),
        section(MANAGER, 'inline void NiTexture::IncRefCount()', 'inline void NiTexture::DecRefCount()', end=' }'),
        section('tools/x64/fnv_native_nitexture.inl', 'const NiFixedString& NiTexture::GetPath()', end=' }'),
        section(CACHE, 'TextureCacheMap::TextureCacheMap()', end=' {}'),
        section(CACHE, 'void TextureCacheMap::BSTexMap_RemoveAll('),
        section(CACHE, 'void TextureCacheMap::BSTexMap_Remove('),
        section(CACHE, 'BSTexMapItem* __cdecl BSTexturePalette_GetItemFor('),
        section(CACHE, 'BSTexMapItem* BSFileEntryMap::BSEntryMap_Remove('),
        section(PALETTE, 'BSTexMapItem::BSTexMapItem('),
        section(PALETTE, 'BSTexMapItem::~BSTexMapItem('),
        section(PALETTE, 'BSTexMapItem* TextureCacheMap::FindOrInsertTexture('),
        section(PALETTE, 'bool BSTexturePalette_RemoveTexture('),
        section(CACHE, 'bool __cdecl BSTexturePalette_RemoveTexture_0('),
        section(NI + 'nistream.cpp', 'void NiStream::GetTexture('),
        section('src/fallout_shared/tes.cpp', 'bool TES::RemoveTextureImage('),
        section('src/staging/blk_00c20000_od.cpp', 'void __cdecl BuildDataPath(char* outPath,'),
        section('src/staging/blk_00c20000_od_ob1_variant.cpp', 'static const char* const kShaderTextureSuffixes[]', end=';'),
    ))


def run():
    compiler, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    with TemporaryDirectory(prefix='fnv-palette-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        prepare_selected_tree(ROOT, out, [PALETTE, CACHE, ARCHIVE, LIMIT, MANAGER, SPIN, TILE, SHADER,
                                          NI + 'nistream.cpp'], 'x86')
        (out / 'tile_texture_bodies.inl').write_text(tile_bodies(), encoding='latin1')
        (out / 'local_map_bodies.inl').write_text(map_bodies(), encoding='latin1')
        (out / 'palette_bodies.inl').write_text(bodies(), encoding='latin1')
        for opt in ('Od', 'O2'):
            exe = out / ('palette_' + opt + '.exe')
            subprocess.run([
                compiler, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17',
                '/FI' + str(out / 'include/fnv_x64.h'), '/I' + temp, '/I' + str(out / 'include'),
                '/I' + str(runtime), str(runtime / 'texture_palette_smoke.cpp'),
                str(runtime / 'fnv_native_allocator.cpp'), str(runtime / 'fnv_native_global_new.cpp'),
                '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
            ], cwd=out, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected Win32 palette test')
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=30)


if __name__ == '__main__':
    run()
