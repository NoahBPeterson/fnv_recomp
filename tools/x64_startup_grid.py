"""Bind the PC world grid and its users to native CELL pointer slots."""

import re

from x64_startup_tasks import replace_region
from x64_startup_cell_physics import port_cell_physics
from x64_startup_cell_world import port_cell_world


def port_grid(source, path):
    source = port_cell_physics(source, path)
    source = port_cell_world(source, path)
    # PC 011ca0d8 is a single owning NiPointer<bhkWorld>, read by 00451010.
    if path == 'src/generated/global_object_initializers.cpp':
        return source.replace('GlobalObject_00633c90 g_011ca0d8(0);', '')
    if path == 'include/original_global_object_initializers.h':
        return source.replace('extern GlobalObject_00633c90 g_011ca0d8;', '')
    if path == 'src/staging/blk_00540000_od.cpp':
        return replace_region(source, 'namespace fnv_00554780 {', '}  // namespace fnv_00554780', '''#include "bhkWorld.h"
bhkWorld* __cdecl TESObjectCELL_ExteriorWorld();
namespace fnv_00554780 {
void __cdecl CallIfPresent()
{
    if (auto* world = TESObjectCELL_ExteriorWorld())
        world->vf49();
}
''')
    if path == 'src/fallout_shared/tes_ob1_variant.cpp':
        # 00452ff0 is also present in TES.obj. Build the typed implementation once.
        return replace_region(source, 'namespace GridRefresh {', 'struct S_004537c0_Mgr')
    if path == 'include/TES.h':
        return source.replace('    GridCell* GetGridCell(int, int);',
                              '    GridCell* GetGridCell(int, int);\n    void LoadGridCell(unsigned, unsigned, int, int);')
    if path == 'include/LandscapeColorData.h':
        return '''#pragma once
#include "fnv_land_surface.h"
class LandscapeColorData : public FnvTES::LandSurface::Location {};
static_assert(sizeof(LandscapeColorData) == 0x50);
'''
    if path == 'include/TESObjectLAND.h':
        source = source.replace('class LandscapeColorData;', '''class LandscapeColorData;
class NiNode;
namespace FnvTES { struct LandHeights; struct LandSurface; }''')
        return replace_region(source, '    unsigned char Data[0x10];', '    bool LoadVertices(bool);', '''    TESObjectLAND();
    ~TESObjectLAND() override;
    void ClearData() override;
    bool LoadForm(TESFile*) override;
    TESObjectCELL* GetSaveParentCell() override;
private:
    unsigned landFlags = 0;
    TESObjectCELL* parentCell = nullptr;
    FnvTES::LandHeights* heights = nullptr;
    FnvTES::LandSurface* surface = nullptr;
    TESFile* sourceFile = nullptr; // borrowed; reopen using its per-thread view
    unsigned sourceOffset = 0, sourceID = 0;
    NiNode* GetQuadLandNode(unsigned block);
    void Attach3D();
    void UpdateLandBounds();
    void ReleaseSurface();
    const FnvTES::LandHeights* HeightField();
    TESObjectLAND(const TESObjectLAND&) = delete;
    TESObjectLAND& operator=(const TESObjectLAND&) = delete;
public:
''').replace('    void InitializeForCell(TESObjectCELL* cell);', '')
    if path == 'src/fallout_shared/tesland_od_variant_rtti_variant.cpp':
        # Only 00535d00 lives in this variant. The native reader is compiled
        # with the other TESObjectLAND members in tesobjectcell.cpp.
        return source[:source.index('struct LandFile535d')]
    if path == 'src/fallout_shared/tesland_od_variant_ctx_variant.cpp':
        # Keep 00533420. Replace 00539500's fixed-width arrays with LandSurface.
        return source[:source.index('struct GeometryOwner {')]
    if path == 'src/fallout_shared/tesland_od_variant.cpp':
        source = replace_region(source, 'bool IsLandLoadBlocked();', 'struct FUN_0045cec0 {')
        # InitLandscape uses the same landscape allocator scope as GetLandscape.
        source = replace_region(source, 'struct Mem960 {', 'struct Texture960 {')
        source = source.replace(' Mem960 f(27,true,', ' AutoMemContext f(static_cast<MEM_CONTEXT>(27),true,')
        source = source.replace('#include "../../include/TESObjectLAND.h"',
                                '#include "../../include/TESObjectLAND.h"\n#include "../../include/TESObjectCELL.h"\n#include "NiNode.h"')
        source = replace_region(source, 'void TESObjectLAND::SetCell(TESObjectCELL* apCell)', 'struct FUN_00534140_Class')
        source = replace_region(source, 'struct xPoint2 {', '#pragma function(memcpy)\n\nstruct Grass;')
        source = source.replace(' LandscapeColorData cdata;\n cdata.FUN_0053a510();', ' LandscapeColorData cdata{};')
        source = replace_region(source, '    if ((*(NiNode****)((char*)this + 0x28))', 'struct FUN_00541540_Class {', '''    auto* node = a ? GetQuadLandNode(static_cast<unsigned>(a->block)) : nullptr;
    return node ? (NiGeometry*)node->GetChildAt(0) : nullptr;
}

''')
        return source.replace('*(TESObjectREFR**)((char*)this + 0x20)', 'parentCell')
    if path == 'src/fallout_shared/tesobjectcell_ctx3_variant.cpp':
        return source.replace('*(TESObjectLAND**)((char*)this + 0x4c)', 'land').replace(
            '((CellX*)pdupcell)->SetLand(pdupland);', 'pdupcell->SetLand(pdupland);').replace(
            'pdupland->InitializeForCell(pdupcell);', 'pdupland->SetCell(pdupcell);')
    if path == 'src/fallout_shared/tesdatahandler.cpp':
        source = source.replace('land->InitializeForCell(DAT_011c3f30);', 'land->SetCell(DAT_011c3f30);')
        return source.replace('            LoadForm(land, file);', '            return LoadForm(land, file);')
    if path == 'include/GridArray.h':
        source = source.replace('    GridArray();', '    GridArray() : iHorizontalPixelCenterObj(-10000), iCenterPixelY(-10000), iDimension(0) {}')
        # PC vtable 01020634: slot 3 is KillAll, slots 6..9 are pure.
        source = source.replace('virtual void AttachAllCells();', 'virtual void KillAll();')
        source = re.sub(r'(virtual void (?:Detach|ClearTileExtraPair|MoveItem|SwapTileExtraPair)\([^\n]*\));',
                        r'\1 = 0;', source)
        source = source.replace('unsigned int GetGridDimension() const;', 'unsigned int GetGridDimension() const { return iDimension; }')
        source = source.replace('unsigned int GetGridDimension();', 'unsigned int GetGridDimension() { return iDimension; }')
        # The matching header overloaded this type as a Havok vertex array.
        return source[:source.index('    void SetDimension(')] + '''
    int iHorizontalPixelCenterObj;
    int iCenterPixelY;
    unsigned int iDimension;
};
'''
    if path == 'src/staging/blk_00da0000_o2_gs_nogs_variant.cpp':
        return source.replace('    GridArray vertices;', '''    struct VertexArray
    {
        GridVector* data;
        int count, capacity;
        int size() const { return count; }
        GridVector& operator[](int i) const { return data[i]; }
    } vertices;''')
    if path == 'include/GridCellArray.h':
        source = source.replace('class GridCell;', '''#include "fnv_world_grid.h"
#include "NiPointer.h"
#include "NiPoint3.h"
class BSRenderedTexture;''')
        source = source.replace('    virtual ~GridCellArray();', '''    explicit GridCellArray(unsigned requested);
    ~GridCellArray() override;''')
        source = source.replace('    virtual void AttachAllCells();', '    void KillAll() override;')
        source = source.replace('    void KillAll();\n', '')
        source = re.sub(r'(?m)^    (?:void (?:SetFrom|SwapCells)|bool SetGridCellPosition)\([^\n]*\);\n', '', source)
        return source[:source.index('    GridCell* pGridCellA;')] + '''
    FnvStartup::WorldGridSlots cells;
    NiPoint3 worldCenter;
    bool bLandAttached = false;
    NiPointer<BSRenderedTexture> spTexRendered;
};
'''
    if path == 'src/fallout_shared/gridarray.cpp':
        source = source.replace('GridArray::AttachAllCells()', 'GridArray::KillAll()')
        # Subtract in a wider type: jumping across coordinate extremes must
        # not wrap into a one-cell shift and retain an unrelated neighbor.
        source = replace_region(source, '    int ioffX = aiX -', '    Shift(ioffX, ioffY);', '''    const auto dx = static_cast<long long>(aiX) - iHorizontalPixelCenterObj;
    const auto dy = static_cast<long long>(aiY) - iCenterPixelY;
    if (dx > INT_MAX || dx < INT_MIN || dy > INT_MAX || dy < INT_MIN)
    {
        iHorizontalPixelCenterObj = aiX;
        iCenterPixelY = aiY;
        DetachAllCells();
        return true;
    }
    const int ioffX = static_cast<int>(dx);
    const int ioffY = static_cast<int>(dy);
''')
        source = '#include <climits>\n' + source
        source = source.replace('int FUN_00ec7d40(int);', '''static unsigned GridDistance(int offset)
{
    return offset < 0 ? 0u - static_cast<unsigned>(offset) : static_cast<unsigned>(offset);
}''')
        return source.replace('(unsigned int)FUN_00ec7d40(', 'GridDistance(')
    if path == 'src/staging/blk_004a0000_od.cpp':
        source = replace_region(source, 'extern "C" void* DAT_01020634;', 'extern double g_d100;')
        source = replace_region(source, 'void GridCellArray_FixGridsToLoadINISetting()\n{', 'struct FUN_004a46b0_class')
        return replace_region(source, 'struct NodePtr_4ba280\n{', 'extern const NiPoint3 NiPoint3_ZERO_v;')
    if path == 'src/staging/blk_00440000_od.cpp':
        source = replace_region(source, 'extern Flt g_011ca0d8;', '// @fnv 0x00452530', '''
extern NiPointer<bhkWorld> g_011ca0d8;
bhkWorld* __cdecl TESObjectCELL_ExteriorWorld() { return g_011ca0d8.m_pObject; }

''')
        # Grid storage includes the native STL. Use its logic_error rather
        # than redefining std types and overwriting the compiler's vptr.
        source = replace_region(source, 'namespace std {\ntemplate <class _E> struct char_traits;',
                                'struct FUN_0044a2e0 : public std::logic_error', '#include <stdexcept>\n')
        source = source.replace('    *(int*)this = (int)&DAT_010173dc;', '')
        source = replace_region(source, 'struct GridCell\n{\n    Target_00458440*', 'struct Target_00458440\n{')
        source = source.replace('    return pGridCellA->Get(aix, aiy);',
                                '    return GetGridCell(aix, aiy);')
        return source.replace('            p = this->m_08->Get((unsigned int)*g_011c63cc.Int() >> 1, (unsigned int)*g_011c63cc.Int() >> 1)->pCell;',
                              '            p = m_08 ? reinterpret_cast<Target_00458440*>(m_08->cells.Center()) : nullptr;')
    if path == 'src/fallout_shared/gridcell.cpp':
        return grid_cell(source)
    if path == 'src/fallout_shared/bgstextureusemap.cpp':
        return texture_grid(source)
    if path == 'src/fallout_shared/teswater.cpp':
        # MSVC's Win32 CRT inlines ceilf. Drop the reconstructed CRT wrapper.
        source = replace_region(source, 'double __cdecl FUN_00ec9e10(double);', '// Wraps *aVal into')
        return '#include <cmath>\n' + source.replace('namespace std {\nfloat abs(float);\n}', '')
    if path in ('src/fallout_shared/aiformulas.cpp', 'src/fallout_shared/pathfinding/navmeshsearchslpoint.cpp'):
        # The only two consumers of TESWater's reconstructed ceilf wrapper.
        return '#include <cmath>\n' + re.sub(r'(?m)^float (?:__cdecl )?(?:floorf|ceilf)\(float\);\n', '', source)
    if path == 'src/fallout_shared/tes.cpp':
        return world_grid(source)
    if path == 'src/fallout_shared/teleportdata_types_DoorTeleportData.h':
        # Door data is a native object. XTEL is serialized field by field.
        source = source.replace('#include "layout_support.h"', '#include <cstddef>\nclass DoorCell;\nclass TESWorldSpace;')
        source = source.replace('#pragma pack(push, 4)', '')
        return source[:source.index('#pragma pack(pop)')] + '''static_assert(sizeof(TeleportableReference) == (sizeof(void*) == 8 ? 40 : 32), "teleport object");
static_assert(offsetof(TeleportableReference, m_pLinkedDoorReference) == 0, "linked door");
static_assert(offsetof(TeleportableReference, position) == sizeof(void*), "arrival point");
static_assert(offsetof(TeleportableReference, rotation) == sizeof(void*) + 12, "arrival rotation");
static_assert(offsetof(TeleportableReference, cFlags) == sizeof(void*) + 24, "teleport flags");
#endif
'''
    if path == 'src/fallout_shared/tesobjectcell.cpp':
        source = source.replace('extern NiPointer<NiNode> g_011ca0d8;', 'NiPointer<bhkWorld> g_011ca0d8;')
        source = '#define FNV64_NIPOINTER_INLINE_BODIES\n' + source
        # 00546fb0 is provided by the typed TESObjectCELL::GetLandscape.
        source = replace_region(source, 'struct Mem960\n{', 'namespace fnv_00547ad0 {')
        source = replace_region(source, 'struct MarkerBase\n{', 'class Form54D\n{')
        source = replace_region(source, 'namespace fnv_0054cfd0 {', 'class FormStub;\nFormStub* TESForm_GetFormByNumericID')
        # Keep the unit-local dependency visible to selected builds as well.
        return source + ('\n#include "teleportdata_types_DoorTeleportData.h"\n'
                         '#include "fnv_native_tes_placement.inl"\n#include "fnv_native_tes_land.inl"\n'
                         '#include "fnv_native_tes_cell_scene.inl"\n')
    if path == 'src/staging/blk_00840000_od.cpp':
        source = replace_region(source, 'struct CellX\n{', 'struct Entry\n{')
        return source.replace('((CellX*)cell)->TESObjectCELL_GetCOCPlacementInfo', 'cell->TESObjectCELL_GetCOCPlacementInfo')
    if path == 'src/fallout_shared/tesobjectrefr.cpp':
        source = source.replace('        NiPoint3 tmp;\n        TESObjectCELL_DetermineCOCPlacement(&pos, &tmp);',
                                '        NiPoint3 tmp = NiPoint3::ZERO;\n        pos = NiPoint3::ZERO;\n        TESObjectCELL_DetermineCOCPlacement(&pos, &tmp);')
        return source
    if path == 'src/fallout/misc/main.cpp':
        source = replace_region(source, 'struct CP_008c48d0\n{', 'struct FUN_00456520_Class\n{')
        source = source.replace('((FUN_0054cfd0_S*)pcell)->TESObjectCELL_GetCOCPlacementInfo', 'pcell->TESObjectCELL_GetCOCPlacementInfo')
        source = source.replace('((FUN_00548230_S*)pcell)->FUN_00548230((TESObjectREFR*)_g_thePlayer, false);',
                                'pcell->AddReference(reinterpret_cast<::TESObjectREFR*>(_g_thePlayer), false);')
        source = replace_region(source, '    TESObjectCELL* pcell = (TESObjectCELL*)((CP_008c48d0*)g_TES)->GetPrevPath();',
                                '    if (pcell)\n    {', '''    auto* world = ::g_TES;
    auto* pcell = world ? FnvStartup::PlayerStartCell(world->pInteriorCell,
        world->pGridCellA ? &world->pGridCellA->cells : nullptr) : nullptr;
    ::NiPoint3 rot = ::NiPoint3::ZERO;
''')
        return '#include "GridCellArray.h"\n#include "TESObjectCELL.h"\nclass TES;\nextern TES* g_TES;\n' + source
    return source


def texture_grid(source):
    source = '#include "GridCellArray.h"\n#include "TESObjectCELL.h"\n' + source
    source = replace_region(source, 'struct LLD_Cell\n{', 'struct FUN_004aabb0_shell', 'extern TES* g_TES;\n')
    source = replace_region(source, '    LLD_Cell* inner5;', 'NiAVObject* __cdecl NiDynamicCast', '''    if (!g_TES)
        return;
    auto collect = [&](TESObjectCELL* cell) {
        if (cell)
            CollectTexUseData(cell->Get3D_00545cb0(), cell, abCheckActors);
    };
    if (g_TES->pInteriorCell)
        return collect(g_TES->pInteriorCell);
    if (auto* grid = g_TES->pGridCellA)
    {
        const unsigned center = grid->cells.Side() / 2;
        for (unsigned x = center - 2; x <= center + 2; ++x)
            for (unsigned y = center - 2; y <= center + 2; ++y)
                collect(grid->cells.Get(x, y)->pCell);
    }
}

''')
    return source.replace('int apNode, int apDefaultUser', 'NiNode* apNode, TESObjectCELL* apDefaultUser').replace(
        'int a, char b', 'NiNode* a, char b').replace('    *(int*)this = apDefaultUser;', '    defaultUser = apDefaultUser;').replace(
        '    void CollectTexUseData(', '    TESObjectCELL* defaultUser = nullptr;\n    void CollectTexUseData(')


def grid_cell(source):
    source = '#define FNV64_NIPOINTER_INLINE_BODIES\n' + source
    source = replace_region(source, '// pdb: structure GridCell,', '// @fnv 0x004ba8d0',
                            '#include "fnv_native_world_grid.inl"\n')
    source = replace_region(source, 'class RenderedTextureString', 'struct FUN_004bc1f0_S')
    source = replace_region(source, '// Clears the grid cell at', 'struct FUN_00552970_Call')
    source = replace_region(source, '// Calls FUN_004ba600', 'struct FUN_00552840_cell')
    source = source.replace('if (pgridcell->pCell)\n        return pgridcell->pCell->IsOutdoorCell();',
                            'if (pgridcell && pgridcell->pCell)\n        return pgridcell->pCell->cCellState == 6;')
    source = source.replace('if (pgridcell->pCell)', 'if (pgridcell && pgridcell->pCell)')
    source = source.replace('*reinterpret_cast<bool*>(&bLandAttached)', 'bLandAttached')
    source = source.replace('Pt2(WorldCenter + fHalf5, fY + fHalf5)', 'Pt2(worldCenter.x + fHalf5, worldCenter.y + fHalf5)')
    source = replace_region(source, '    if (spTexRendered.Check(0))', '    GetRenderer()->GetBackground', '''    if (!spTexRendered.m_pObject)
    {
        auto* manager = BSShaderManager_GetTextureManager();
        if (!manager || !NiRenderer::ms_pRenderer)
            return;
        spTexRendered = manager->CreateRenderTargetTexture(NiRenderer::ms_pRenderer, 0x17, 0, nullptr, 0);
        if (!spTexRendered.m_pObject)
            return;
    }
''')
    source = replace_region(source, 'struct Arr\n{', 'struct FUN_004bc480_shell', '''#include "NiTexturingProperty.h"
// 0x004bc240: read the base map through the native array, not a PC offset.
static NiTexture* GridBaseTexture(const NiTexturingProperty* property)
{
    if (!property || !property->m_kMaps.m_usSize || !property->m_kMaps.m_pBase)
        return nullptr;
    auto* base = property->m_kMaps.m_pBase[0];
    return base ? base->m_spTexture.m_pObject : nullptr;
}

''')
    source = replace_region(source, 'struct Holder\n{', 'void* AllocShort(',
                            'NiTexturingProperty* TESRegionDataLandscape_GetDefaultFullMaskTextureProp();\n')
    source = source.replace('TESRegionDataLandscape_GetDefaultFullMaskTextureProp()->GetObj()',
                            'GridBaseTexture(TESRegionDataLandscape_GetDefaultFullMaskTextureProp())')
    source = source.replace('void SetTexture(unsigned int);', '')
    source = source.replace('SetTexture(', 'BSShaderManager_SetProjectedShadowMaskTexture(')
    source = source.replace('void RenderA(int, unsigned int);', 'bool BSRenderedTexture_StartOffscreen(int, NiRenderTargetGroup*);')
    source = source.replace('RenderA(7,', 'BSRenderedTexture_StartOffscreen(7,')
    source = source.replace('void RenderD();', '').replace('RenderD();', 'BSRenderedTexture::EndAllAndResetRendererState();')
    return source.replace('spTexRendered->GetRT()', 'spTexRendered->GetGroup()').replace(
        'spTexRendered->GetTexIdx(0)', 'spTexRendered->GetTexture(0)')


def world_grid(source):
    source = replace_region(source, 'namespace GridRefresh {', 'struct S_004537c0_Sky',
                            '#include "fnv_native_grid_refresh.inl"\n\n')
    source = source.replace('        TES_GridArrayLoad();', '        reinterpret_cast<TES*>(this)->GridArrayLoad();')
    source = replace_region(source, 'namespace fnv_00454bd0 {', '// @fnv 0x00458ef0',
                            '#include "fnv_native_cell_buffers.inl"\n\n')
    source = replace_region(source, 'struct FUN_00453490_shell', 'struct SkyModeAccess : Sky')
    source = replace_region(source, 'struct FUN_00453500_shell', 'BSAudio* DAT_011f6d98;')
    source = replace_region(source, 'struct ExteriorBufferPromoter : TES', 'struct WorldSpaceQuery : TES')
    source = replace_region(source, 'namespace fnv_00452ed0 {', 'struct TemporarySceneGraph : SceneGraph')
    source = replace_region(source, 'namespace fnv_00454c20 {', 'namespace fnv_0062f460 {')
    source = replace_region(source, 'extern NP DAT_011f95e8;', 'extern unsigned char DAT_011ad86c;', '''void BSShaderManager_SetProjectedShadowMaskTexture(void*);
bool WorldDataClearing()
{
    extern TESDataHandler* g_dataHandler;
    return g_dataHandler && g_dataHandler->bClearingData;
}

GridCell* TES::GetGridCell(int x, int y)
{
    return pGridCellA ? pGridCellA->Get(static_cast<unsigned>(x), static_cast<unsigned>(y)) : nullptr;
}

''')
    source = source.replace('(*(GridCellArray**)((char*)this + 8))->DetachAllCells();',
                            'if (pGridCellA) pGridCellA->DetachAllCells();')
    source = source.replace('if (!((WorldSpaceQuery*)this)->GetHitSound())', 'if (!pWorldSpace || !pGridCellA)')
    source = source.replace('((WorldSpaceQuery*)this)->GetHitSound()', 'pWorldSpace')
    source = replace_region(source, 'struct WorldGridCellQuery : TESWorldSpace', 'struct GlobalObject_0045cf30')
    source = source.replace('TESObjectCELL_GetWaterHeight(apCell)',
                            'reinterpret_cast<TESObjectCELL*>(apCell)->GetWaterHeight()')
    source = replace_region(source, 'extern GlobalObject_0045cf30 g_011c7adc;', '// @fnv 0x00451a50',
                            '''extern Setting g_011c7adc;
void __cdecl BGSAutoWater_GeneratePlaceableWaterForCell(TESObjectCELL*);

''')
    source = replace_region(source, 'void ExteriorGridLoader::TES_LoadGridCell(', '    _sprintf(pmessage,', '''
void TES::LoadGridCell(unsigned aiGridX, unsigned aiGridY, int aiCellX, int aiCellY)
{
    if (!pWorldSpace || !pGridCellA || !g_dataHandler)
        return;
    auto* pcell = pWorldSpace->LoadExteriorCell(aiCellX, aiCellY);
    if (!pcell)
    {
        pcell = g_dataHandler->GetCellAtGridPosition(aiCellX, aiCellY, pWorldSpace, true);
        if (!pcell)
            return;
        pWorldSpace->AddCellReferences(pcell);
        pcell->TESObjectCELL_SetHasTempData(true);
    }
    if (!pcell->GetHasTempData())
        return;
    if (pGridCellA->IsOutdoorCell(aiGridX, aiGridY))
    {
        AddToBuffer(pcell);
        return;
    }
    char pmessage[260];
''')
    source = source.replace('_sprintf(pmessage,', 'std::snprintf(pmessage, sizeof pmessage,').replace(
        '((CellDisplayNameQuery*)pcell)->TESObjectCELL_GetCellName()', 'pcell->TESObjectCELL_GetCellName()')
    start = source.index('    pLand = ((TESObjectCELL*)pcell)->GetLandscape();')
    end = source.index('\n}', start)
    source = source[:start] + '''    auto* land = pcell->GetLandscape();
    if (!land)
        return;
    if (!land->LoadVertices(true))
        return; // Do not build water or scene data for a failed LAND read.
    if (pcell->GetWaterHeight() > land->GetMinMaxLandHeight().x)
        pcell->cCellFlags |= 2u;
    else
        pcell->cCellFlags &= static_cast<unsigned char>(~2u);
    if (g_011c7adc.GetBoolValue() && pcell->HasWater() && !pcell->cWaterState)
        BGSAutoWater_GeneratePlaceableWaterForCell(pcell);
    land->DrawLandBorder(bShowLANDborders);''' + source[end:]
    source = '#include <cstdio>\n' + source
    source = source.replace('    void LoadAllTempData();\n', '').replace(
        'cellB->LoadAllTempData();', 'reinterpret_cast<TESObjectCELL*>(cellB)->LoadAllTempData();')
    for kind in ('Occupancy', 'Assignment', 'Attachment'):
        source = source.replace('((ExteriorGrid' + kind + '*)(*(void**)((char*)this + 0x8)))->', 'pGridCellA->')
    return source.replace('pGridCellA->AttachToWorld((*(NiNode**)((char*)this + 0xc)),', 'pGridCellA->AttachToWorld(pObjRoot,')
