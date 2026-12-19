#include <cstddef>
#include <cstring>
#include "bsbatchrenderer_render_state.h"
#include "fnv_dx9_render_state_bridge.h"
#include "MemoryManager.h"
#include "../../include/NiDX9Renderer.h"
#include "../../include/NiTStringPointerMap.h"

class ShaderBufferRecord;


class ShaderBufferCollection
{
  public:
    ~ShaderBufferCollection();
    ShaderBufferRecord* Get(const char* name);
    char* pFileName;
    char* m_pBufferName;
    NiTStringPointerMap<ShaderBufferRecord*> m_kBufferMap;
};

extern MemoryManager g_memoryManager;

// Looks up the entry for name in the string-pointer map and returns it, or null if not found.
// @fnv 0x00b7fac0
// pdb: ShaderBuffer::Get | ShaderBuffer.obj | retail, object-file run extension, low
// pdb params: apName
// pdb locals: pentry
ShaderBufferRecord* ShaderBufferCollection::Get(const char* name)
{
    ShaderBufferRecord* entry = 0;
    m_kBufferMap.GetAt(name, entry);
    return entry;
}

// @fnv 0x00b7fd50
// pdb: ShaderBuffer::~ShaderBuffer | ShaderBuffer.obj | retail, object-file run extension, low
ShaderBufferCollection::~ShaderBufferCollection()
{
    if (pFileName)
    {
        g_memoryManager.Deallocate(pFileName);
        pFileName = 0;
    }
    if (m_pBufferName)
    {
        g_memoryManager.Deallocate(m_pBufferName);
        m_pBufferName = 0;
    }
}

extern NiRenderer* DAT_011f9508;
int DAT_011ff9d8[21] = {};
int DAT_011ffa30[255] = {};

static_assert(sizeof(DAT_011ff9d8) == 0x54, "PC render state lock counts");
static_assert(sizeof(DAT_011ffa30) == 0x3fc, "PC render state lock indices");
#if !defined(_WIN64)
static_assert(offsetof(NiDX9Renderer, pRenderState) == 0x8b8, "PC renderer state");
#endif

// @fnv 0x00b97c10
void InitializeShaderBufferTables()
{
    std::memset(DAT_011ffa30, -1, sizeof(DAT_011ffa30));
    std::memset(DAT_011ff9d8, 0, sizeof(DAT_011ff9d8));
    // The PC initializes these by address within the D3D render-state table.
    auto& slot = DAT_011ffa30;
    slot[7] = 0;
    slot[14] = 1;
    slot[23] = 2;
    slot[195] = 3;
    slot[15] = 4;
    slot[24] = slot[25] = 5;
    slot[27] = 6;
    slot[20] = slot[19] = 7;
    slot[171] = 8;
    slot[52] = 9;
    slot[55] = slot[54] = slot[53] = 10;
    slot[58] = slot[57] = slot[56] = 11;
    slot[59] = 12;
    slot[174] = 13;
    slot[152] = 15;
    slot[168] = 16;
    slot[192] = slot[191] = slot[190] = 17;
    slot[8] = 18;
    slot[22] = 19;
}

// @fnv 0x00b97d90
void __cdecl BSRenderState_SetRenderState(unsigned int state, unsigned int value, unsigned int lock)
{
    // The sole generic PC caller (0x00be0ec9) always passes lock=0.
    // Unmapped states are unlocked, not an access to the word before the counts.
    const int slot = state < 255 ? DAT_011ffa30[state] : -1;
    int* count = slot >= 0 && slot < 21 ? &DAT_011ff9d8[slot] : nullptr;
    if (!count || *count == 0)
    {
        auto* device = static_cast<NiDX9Renderer*>(DAT_011f9508)->pRenderState;
        FnvStartup::SetRenderState(device, state, value);
    }
    if (count)
        *count += lock;
}

// @fnv 0x00b97de0
void __cdecl BSRenderState_SetZEnable(bool enabled, int lock)
{
    BSRenderState_SetRenderState(7, enabled, lock);
}

// @fnv 0x00b97e30
void __cdecl BSRenderState_SetZWriteEnable(unsigned char enabled, unsigned int lock)
{
    BSRenderState_SetRenderState(14, enabled, lock);
}

// @fnv 0x00b98320
void __cdecl BSRenderState_SetDepthBias(float bias, int lock)
{
    unsigned int bits;
    static_assert(sizeof(bits) == sizeof(bias), "D3D depth bias payload");
    std::memcpy(&bits, &bias, sizeof(bits));
    BSRenderState_SetRenderState(195, bits, lock);
}

struct FUN_00aa4060_Manager
{
    void* MemoryManager_Deallocate(void* apMem);
};

extern FUN_00aa4060_Manager DAT_011f6238;
extern void* DAT_010ef53c;

extern void FUN_0045cec0(void* object);
extern void __stdcall FUN_00ec5fce(void* base, unsigned int elementSize, unsigned int count, void (*destructor)(void*));

struct FUN_00b7e2b0_Class
{
    void* unk00;
    void* unk04;

    void* Destroy(unsigned char flags);
};

// Releases the owned buffer at unk04 via FUN_00ec5fce and the manager, optionally frees this, and returns this.
// @fnv 0x00b7e2b0
void* FUN_00b7e2b0_Class::Destroy(unsigned char flags)
{
    void* base = unk04;
    *reinterpret_cast<void**>(this) = &DAT_010ef53c;

    if (base != 0)
    {
        void* allocation = static_cast<char*>(base) - 4;
        unsigned int count = *reinterpret_cast<unsigned int*>(allocation);

        FUN_00ec5fce(base, 4, count, FUN_0045cec0);
        DAT_011f6238.MemoryManager_Deallocate(allocation);
    }

    if ((flags & 1) != 0)
    {
        DAT_011f6238.MemoryManager_Deallocate(this);
    }

    return this;
}

namespace fnv_00b7fa40 {
class ShaderLookupTable
{
  public:
    void* Find(unsigned int key);
};
extern ShaderLookupTable DAT_011f6238;

void FNVRegisterEntry(void* found, void* name, unsigned int flags);
void FNVClearRange(void* object, unsigned int value, unsigned int size);
void FNVSetOwner(void* object, unsigned int size, void* owner);

class SpawnedObject
{
  public:
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0C;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1C;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2C;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3C;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4C;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5C;
    unsigned int unk60;
    unsigned int unk64;
    unsigned int unk68;
    unsigned int unk6C;
    unsigned int unk70;
    unsigned int unk74;
    unsigned int unk78;
    unsigned int unk7C;
    unsigned int unk80;
    unsigned int unk84;
    unsigned int unk88;
    unsigned int unk8C;
    unsigned int unk90;
    unsigned int unk94;
    unsigned int unk98;
    unsigned int unk9C;
    unsigned int unkA0;
    unsigned int unkA4;
    unsigned int unkA8;
    unsigned int unkAC;
    unsigned int unkB0;
    unsigned int unkB4;
    unsigned int unkB8;
    unsigned int unkBC;
    unsigned int unkC0;
    unsigned int unkC4;
    unsigned int unkC8;
    unsigned int unkCC;
    unsigned int unkD0;
    unsigned int unkD4;
    unsigned int unkD8;
    unsigned int unkDC;
    unsigned int unkE0;
    unsigned int unkE4;
    unsigned int unkE8;
    unsigned int unkEC;
    unsigned int unkF0;
    unsigned int unkF4;
    unsigned int unkF8;
    unsigned int unkFC;
    unsigned int m_100;
    void* m_104;
    SpawnedObject* ShaderBufferData_ShaderBufferData(void* arg1, void* apData, unsigned int aiSize);
};

// Stores arg3 in m_100, looks up arg3 in DAT_011f6238 and registers arg2 when both are non-zero, clears the first 0x100 bytes, and sets arg1 as owner if non-null.
// @fnv 0x00b7fa40
// src: COMMUNITY 0x00b7fa40
// pdb: ShaderBufferData::ShaderBufferData | ShaderBuffer.obj | retail, upstream name already matches, high
// pdb params: apName, apData, aiSize
SpawnedObject* SpawnedObject::ShaderBufferData_ShaderBufferData(void* apOwner, void* apData, unsigned int aiSize)
{
    m_100 = aiSize;
    if (aiSize != 0)
    {
        if (apData != 0)
        {
            void* found = DAT_011f6238.Find(aiSize);
            m_104 = found;
            FNVRegisterEntry(found, apData, m_100);
            goto done;
        }
    }
    m_104 = 0;
done:
    FNVClearRange(this, 0, 0x100);
    if (apOwner != 0)
    {
        FNVSetOwner(this, 0x100, apOwner);
    }
    return this;
}
}  // namespace fnv_00b7fa40
