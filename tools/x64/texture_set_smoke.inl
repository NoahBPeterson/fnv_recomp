// Only the disk/renderer boundary and the unneeded form state are fixtures.
// The filename dispatch enters the production method through secondary slot 35.
namespace {
using TextureSlot = BSShaderProperty::TextureTypeEnum;
const char* expectedFilename;
NiTexture* foundTexture;
unsigned lookupCount, pathCount;

const char* __fastcall LookupName(BSTextureSet* self, void*, TextureSlot row)
{
    ++lookupCount;
    return static_cast<BGSTextureSet*>(self)->BGSTextureSet::GetTexture(row);
}
}

void BSShaderManager::GetTexture(const char* path, bool checkDisk, NiPointer<NiTexture>& out,
                                 bool load, bool last)
{
    assert(expectedFilename && !std::strcmp(expectedFilename, path));
    assert(checkDisk && load && !last && !out.m_pObject);
    ++pathCount;
    out = foundTexture;
}

static void CheckTextureSet(NiTexture* previous)
{
    Storage<BGSTextureSet> form;
    BGSTextureSet* set = form.get();
    BSTextureSet* base = set;
    void* table[38]{};
    table[35] = reinterpret_cast<void*>(LookupName);
    *reinterpret_cast<void***>(base) = table;
    assert(reinterpret_cast<unsigned char*>(base) == form.bytes + 0x30);
    assert(reinterpret_cast<unsigned char*>(set->pTextures) == form.bytes + 0x38);
    static_assert(sizeof(TESTexture) == 12);
    const int physical[] = {0, 1, 3, 4, 5, 2};
    const char* names[] = {"d", "n", "glow", "height", "env", "mask"};
    for (int i = 0; i < 6; ++i)
    {
        const auto slot = static_cast<TextureSlot>(i);
        assert(!set->BGSTextureSet::GetTexture(slot));
        assert(!std::strcmp(set->pTextures[i].GetTextureResourceName(), ""));
    }
    for (int i = 0; i < 6; ++i)
        set->BGSTextureSet::SetTexture(static_cast<TextureSlot>(i), names[i]);
    set->BGSTextureSet::SetTexture(BSShaderProperty::TEXTYPE_SPECULAR, "bad");
    for (int i = 0; i < 6; ++i)
    {
        assert(!std::strcmp(set->pTextures[physical[i]].GetTextureResourceName(), names[i]));
        assert(!std::strcmp(set->BGSTextureSet::GetTexture(static_cast<TextureSlot>(i)), names[i]));
    }

    Storage<NiTexture> result;
    foundTexture = result.get();
    foundTexture->IncRefCount();
    NiPointer<NiTexture> out = previous;
    const auto row = BSShaderProperty::TEXTYPE_HEIGHT;
    char input[] = "Data\\Textures\\stone.dds";
    set->BGSTextureSet::SetTexture(row, input);
    input[0] = 'X'; // the set owns its copy
    expectedFilename = "Data\\Textures\\Data\\Textures\\stone.dds";
    set->BGSTextureSet::GetTexture(row, out);
    assert(out.m_pObject == foundTexture && pathCount == 1);
    assert(previous->GetRefCount() == 1 && foundTexture->GetRefCount() == 2);
    foundTexture = nullptr;
    set->BGSTextureSet::GetTexture(row, out);
    assert(!out.m_pObject && result.get()->GetRefCount() == 1 && pathCount == 2);

    expectedFilename = nullptr;
    out = previous;
    set->BGSTextureSet::GetTexture(BSShaderProperty::TEXTYPE_SPECULAR, out);
    assert(!out.m_pObject && previous->GetRefCount() == 1);
    out = previous;
    set->BGSTextureSet::SetTexture(row, "");
    set->BGSTextureSet::GetTexture(row, out);
    assert(!out.m_pObject && previous->GetRefCount() == 1 && pathCount == 2 && lookupCount == 4);
    for (auto& entry : set->pTextures)
        entry.SetTexture(nullptr);
    std::puts("Win32 TXST: six physical slots, secondary dispatch, copied paths, invalid/empty/miss and output ownership passed");
}
