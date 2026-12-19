// Native CPU landscape state for 00533120 / 00534ad0 / 0053f180.
// Heights belong to the LAND record, not to an optional rendered mesh.
#include "fnv_land_surface.h"
#include "LandscapeColorData.h"
#include "TESLandTexture.h"
#include "fnv_cell_groups.h"
#include "Menu.h"
#include "NiColorA.h"
#include "NiPoint2.h"
#include "NiNode.h"
#include <cfloat>

TESObjectLAND::TESObjectLAND()
{
    SetFormType(static_cast<ENUM_FORM_ID>(0x42));
}

TESObjectLAND::~TESObjectLAND() { ClearData(); }

void TESObjectLAND::ReleaseSurface()
{
    delete surface;
    surface = nullptr;
    landFlags &= ~8u;
}

void TESObjectLAND::ClearData()
{
    ReleaseSurface();
    delete heights;
    heights = nullptr;
    landFlags = 0;
    parentCell = nullptr;
    sourceFile = nullptr;
    sourceOffset = sourceID = 0;
}

TESObjectCELL* TESObjectLAND::GetSaveParentCell() { return parentCell; }

void TESObjectLAND::SetCell(TESObjectCELL* cell)
{
    if (parentCell != cell)
        ReleaseSurface();
    parentCell = cell;
    auto* world = cell ? cell->GetParentWorldSpace() : nullptr;
    TESObjectLAND_SetLandRemapped(world && world->GetParentWorld(TESWorldSpace::PU_LAND));
}

void TESObjectLAND::TESObjectLAND_SetLandRemapped(int remap)
{
    if (bool(landFlags & 0x400u) != bool(remap))
        ReleaseSurface();
    if (remap)
        landFlags |= 0x400u;
    else
        landFlags &= ~0x400u;
}

namespace {
bool ReadLandChunks(TESFile& file, FnvTES::LandReader& reader, int x, int y, float defaultHeight)
{
    if (file.GetTESForm() != 0x42 || (file.GetFlags() & 0x20u) ||
        (file.IsCurrentFormCompressed() && !file.GetDecompressedBuffer()))
        return false;
    const unsigned size = file.IsCurrentFormCompressed() ? file.GetDecompressedBufferSize()
                                                         : file.m_currentform.length;
    std::vector<unsigned char> bytes;
    for (unsigned tag = file.GetChunkID(); tag; tag = file.GetChunkID())
    {
        // ReadChunkHeader bounds each chunk against the containing record.
        if (FnvTES::LandReader::Known(tag))
        {
            const unsigned length = file.GetChunkSize();
            if (length > 3 * FnvTES::LandHeights::Count && tag != FnvTES::Tag('M','P','C','D'))
                return false;
            bytes.resize(length);
            if ((length && !file.GetChunkData(bytes.data(), 0)) ||
                !reader.Add(tag, bytes.data(), length, file.IsEndianConversionRequired()))
                return false;
        }
        if (!file.NextChunk())
            break;
    }
    // NextChunk returns false for both EOF and a truncated following chunk.
    return file.m_formoffset == size && reader.Finish(x, y, defaultHeight);
}
}

bool TESObjectLAND::LoadForm(TESFile* file)
{
    if (!file || file->GetTESForm() != 0x42)
        return false;
    AutoMemContext context(static_cast<MEM_CONTEXT>(0x1b), true, __FILE__, __LINE__);
    const bool deleted = (file->GetFlags() & 0x20u) != 0;
    FnvTES::LandReader reader(nullptr);
    if (!deleted && !ReadLandChunks(*file, reader, 0, 0, 0))
        return false;

    // Do not replace a live record until the entire override is valid.
    LoadRecordHeader(file);
    ReleaseSurface();
    landFlags = (landFlags & 0x400u) | reader.flags;
    // A loader thread's view can disappear before the cell streams again.
    auto* root = file->GetThreadSafeRootFile();
    sourceFile = deleted ? nullptr : (root ? root : file);
    sourceOffset = file->GetOffset();
    sourceID = file->GetFormID();
    delete heights;
    heights = reader.heights.release();
    return true;
}

// PC 00535b90. Only expand the visible grid, and never borrow a parent
// world's geometry. A deferred attachment can follow an earlier CPU load.
bool TESObjectLAND::LoadVertices(bool load3D)
{
    if (!parentCell)
        return false;
    AutoMemContext context(static_cast<MEM_CONTEXT>(0x1b), true, __FILE__, __LINE__);
    if (!surface)
    {
        const int x = parentCell->GetCellGridX(), y = parentCell->GetCellGridY();
        const auto fallback = TESObjectLAND_GetDefaultWorldHeight();
        auto pending = std::make_unique<FnvTES::LandSurface>();
        FnvTES::LandReader reader(pending.get());
        const std::lock_guard<std::recursive_mutex> lock(FnvTES::CellReadLock());
        TESFile* file = nullptr;
        if (landFlags & 0x400u)
        {
            auto* world = parentCell->GetParentWorldSpace();
            unsigned offset = 0;
            if (!world || !world->FindLandDataInFile(x, y, &file, &offset))
                file = nullptr;
            else if (!file || file->GetOffset() != offset)
                return false;
        }
        else if (sourceFile && (landFlags & 7u))
        {
            file = sourceFile->GetParentTESFile();
            if (!file || !file->SetOffset(sourceOffset) || file->GetFormID() != sourceID)
                return false;
        }

        if (file)
        {
            if (!ReadLandChunks(*file, reader, x, y, fallback))
                return false;
            for (auto& block : pending->blocks)
            {
                if (block.base.id)
                    TESForm::RemapFormIDForFile(block.base.id, file);
                for (auto& layer : block.paint)
                    if (layer.id)
                        TESForm::RemapFormIDForFile(layer.id, file);
            }
        }
        else
            pending->Build(nullptr, x, y, fallback, nullptr, nullptr);

        if (landFlags & 0x400u)
            pending->inherited = std::move(reader.heights);
        surface = pending.release();
        landFlags = (landFlags & ~7u) | (reader.flags & 7u) | 8u;
    }
    if (load3D && !Menu::IsMenuVisible(static_cast<Interface::enumMenus>(0x3ef)))
    {
        auto* first = GetQuadLandNode(0);
        if (!first || !first->GetChildAt(0))
        {
            UpdateLandBounds();
            Attach3D();
        }
    }
    return true;
}

NiNode* TESObjectLAND::GetQuadLandNode(unsigned block)
{
    if (!parentCell || block >= 4)
        return nullptr;
    auto* branch = parentCell->GetCellChildAt(2);
    auto* root = branch ? branch->IsSceneNode() : nullptr;
    auto* child = root ? root->GetChildAt(block) : nullptr;
    return child ? child->IsSceneNode() : nullptr;
}

bool TESObjectLAND::TESObjectLAND_GetCoordData(LandscapeColorData* out, const NiPoint3* p, int snap)
{
    return surface && out && p && surface->Locate(p->x, p->y, *out, snap != 0);
}

unsigned int TESObjectLAND::GetContactMaterial(const NiPoint3& pos)
{
    LandscapeColorData at{};
    if (!TESObjectLAND_GetCoordData(&at, &pos, 1))
        return 2;
    const unsigned id = surface->MainTexture(at.block, at.nearest);
    auto* texture = id ? dynamic_cast<TESLandTexture*>(TESForm::GetFormByID(id)) : nullptr;
    return texture ? texture->HavokData.m_ucParameter1 : 2u;
}

bool TESObjectLAND::GetLandColor_0(const LandscapeColorData* data, NiColorA* out)
{
    if (!data || !out || !surface || unsigned(data->block) >= 4 ||
        unsigned(data->nearest) >= FnvTES::LandSurface::Count)
        return false;
    TESObjectLAND_GetColorA(data->block, data->nearest, out);
    return true;
}

void TESObjectLAND::TESObjectLAND_GetColorA(int block, int vertex, NiColorA* out)
{
    if (!out || !surface || unsigned(block) >= 4 || unsigned(vertex) >= FnvTES::LandSurface::Count)
        return;
    const auto& color = surface->blocks[block].colors[vertex];
    out->r = color.r;
    out->g = color.g;
    out->b = color.b;
    out->a = color.a;
}

float TESObjectLAND::TESObjectLAND_GetDefaultWorldHeight()
{
    auto* world = parentCell ? parentCell->GetParentWorldSpace() : nullptr;
    return world ? world->fDefaultLandHeight : -2048.0f;
}

const FnvTES::LandHeights* TESObjectLAND::HeightField()
{
    if (!(landFlags & 0x400u) || !parentCell)
        return heights;
    if (surface)
        return surface->inherited.get();
    auto* world = parentCell->GetParentWorldSpace();
    const int x = parentCell->GetCellGridX(), y = parentCell->GetCellGridY();
    // The source cell in a parent world may not yet be resident. Do not
    // instantiate or take ownership of another world's cell while sampling.
    auto* parent = world ? world->GetParentWorld(TESWorldSpace::PU_LAND) : nullptr;
    auto* other = parent && parent != world ? parent->GetCellAtGridPosition(x, y) : nullptr;
    return other && other->land && other->land->heights ? other->land->heights : heights;
}

bool TESObjectLAND::GetLandHeightAtPosition(const NiPoint3& coord, float& height)
{
    const auto* field = HeightField();
    if (field && parentCell &&
        field->Sample(coord.x - static_cast<float>(parentCell->GetCellGridX()) * 4096.0f,
                      coord.y - static_cast<float>(parentCell->GetCellGridY()) * 4096.0f, height))
        return true;
    height = TESObjectLAND_GetDefaultWorldHeight();
    return false;
}

NiPoint2 TESObjectLAND::GetMinMaxLandHeight()
{
    if (const auto* field = HeightField())
        return NiPoint2(field->low, field->high);
    // 0053f440: no loaded data uses the empty-range sentinel.
    if (!landFlags)
        return NiPoint2(FLT_MAX, -FLT_MAX);
    const float height = TESObjectLAND_GetDefaultWorldHeight();
    return NiPoint2(height, height);
}
