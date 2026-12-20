#include "../../../../include/NiFloatKey.h"
#include "fnv_animation_keys.h"
#include <cfloat>
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiStream.h"

// src/gamebryo2.2/corelibs/nianimation/nifloatkey.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nifloatkey.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

// Exe 0x00a26f30: this prefix is eight bytes; time/value accesses use the derived record.
struct FloatKeyPrefixView
{ // distinct from AnimationKey: 0x00a26f30 uses an 8-byte float-key prefix before tangent floats at +8/+12.
    int _00;
    int _04;
};
struct TimedAnimationKey : FloatKeyPrefixView
{
    float _08;
    float _0c;
};
bool __cdecl AreRecordsEqual(const FloatKeyPrefixView&, const FloatKeyPrefixView&);
// Returns false if AreRecordsEqual rejects the keys, otherwise compares the two float fields of the keys for equality.
// @fnv 0x00a26f30
// src: GAMEBRYO_LIB 0x00a26f30
// pdb: NiBezFloatKey::Equal | NiBezFloatKey.obj | retail, upstream name already matches, high
// pdb params: key0, key1
// pdb locals: bez0, bez1
bool NiBezFloatKey_Equal(const FloatKeyPrefixView& key0, const FloatKeyPrefixView& key1)
{
    const TimedAnimationKey* pKey1Floats = (const TimedAnimationKey*)&key1;
    const TimedAnimationKey* pKey0Floats = (const TimedAnimationKey*)&key0;
    if (!AreRecordsEqual(key0, key1))
        return false;
    return pKey0Floats->_08 == pKey1Floats->_08 && pKey0Floats->_0c == pKey1Floats->_0c;
}

// The shared header declares these helpers but does not yet expose the stream state.
inline void NiBinaryStream::Read(void* data)
{
    NiBinaryStream* __restrict input = this;
    unsigned int size = 4;
    reinterpret_cast<unsigned int*>(input)[1] +=
        (*reinterpret_cast<NIBINARYSTREAM_READFN*>(reinterpret_cast<char*>(input) + 8))(
            input, data, 4, &size, 1);
}

inline void NiBinaryStream::Write(void* buffer)
{
    NiBinaryStream* __restrict output = this;
    unsigned int size = 4;
    reinterpret_cast<unsigned int*>(output)[1] +=
        (*reinterpret_cast<NIBINARYSTREAM_WRITEFN*>(reinterpret_cast<char*>(output) + 12))(
            output, buffer, 4, &size, 1);
}
// NiStream keeps its binary stream pointers in the opaque shared state.
inline NiBinaryStream* NiStream::GetBinaryStream()
{
    return *reinterpret_cast<NiBinaryStream**>(reinterpret_cast<char*>(this) + 0x24C);
}
// Reads 4 bytes from the stream's input into pValue and advances the input position by the bytes read.
// @fnv 0x00a26df0
// src: XBOX_PDB 0x00a26df0
// pdb: NiStreamLoadBinary<unsigned int> | NiXenonPersistentSrcTextureRendererData.obj | retail, call graph, medium
// pdb params: binstream, value
void NiStreamLoadBinary_float(NiStream* pkStream, void* pValue)
{
    pkStream->GetBinaryStream()->Read(pValue);
}

struct Base_00a26eb0
{
    int _0;
    void NiAnimationKey_LoadBinary(NiStream&);
};
struct Holder_00a26eb0 : Base_00a26eb0
{
    float m;
    void LoadBaseAndMemberValue(NiStream&);
};
// Calls the base stream reader, then reads 4 bytes from the input stream into m and advances the stream position by the bytes read.
// @fnv 0x00a26eb0
// src: GUESS 0x00a26eb0 (confidence: medium)
// pdb: NiFloatKey::LoadBinary | NiFloatKey.obj | retail, call graph (shared callers), low
// pdb note: debug build links it to NiFloatKey::CreateFromStream
// pdb params: stream
void Holder_00a26eb0::LoadBaseAndMemberValue(NiStream& stream)
{
    Base_00a26eb0::NiAnimationKey_LoadBinary(stream);
    stream.GetBinaryStream()->Read(static_cast<void*>(&m));
}

struct SObj
{
    char pad[4];
    float v;
};
void __cdecl CallAnimCallback(NiStream*, SObj*);
// Calls CallAnimCallback, then writes the float at a2->v and advances the output stream position by the bytes written.
// @fnv 0x00a26ef0
// pdb: NiFloatKey::SaveBinary | NiFloatKey.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiFloatKey::LoadBinary
// pdb params: stream, pkKey
// pdb locals: pkFloatKey
void WriteFloatToStream(NiStream* pStream, SObj* pObj)
{
    CallAnimCallback(pStream, pObj);
    NiBinaryStream* output =
        *reinterpret_cast<NiBinaryStream**>(reinterpret_cast<char*>(pStream) + 0x250);
    output->Write(static_cast<void*>(&pObj->v));
}

typedef void(__cdecl* BA26E20Func)(void*);

void __cdecl CreateFloatKeys(void* pvKeys);
void __cdecl DeleteFloatKeys(void* pvKeys);
void __cdecl EqualFloatKeys(void* pvKeys);
void __cdecl SaveFloatKeys(void* pvKeys);
void __cdecl CopyFloatKeys(void* pvKeys);
void __cdecl InsertFloatKey(void* pvKeys);
void __cdecl InterpFloatKey(void* pvKeys);
void __cdecl IsPosedFloatKey(void* pvKeys);

extern bool g_bA26E20Registered;
extern BA26E20Func g_apfnA26E20CurvesCopy[];
extern BA26E20Func g_apfnA26E20Interp1[];
extern BA26E20Func g_apfnA26E20Interp2[];
extern BA26E20Func g_apfnA26E20Cubic[];
extern BA26E20Func g_apfnA26E20Create[];
extern BA26E20Func g_apfnA26E20Delete[];
extern BA26E20Func g_apfnA26E20Equal[];
extern BA26E20Func g_apfnA26E20Save[];
extern BA26E20Func g_apfnA26E20Copy[];
extern unsigned char g_aucA26E20KeySize[];
extern BA26E20Func g_apfnA26E20Insert[];
extern BA26E20Func g_apfnA26E20Interp[];
extern BA26E20Func g_apfnA26E20IsPosed[];

// Registers the float-key operations in the global function tables and key-size table, returning 1 on first registration and 0 if already registered.
// @fnv 0x00a26e20
// pdb: NiFloatKey::RegisterLoader | NiFloatKey.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiFloatKey::GenInterpDefault
int __cdecl RegisterFloatKeyOps()
{
    if (g_bA26E20Registered)
        return 0;

    g_bA26E20Registered = true;
    g_apfnA26E20CurvesCopy[0] = 0;
    g_apfnA26E20Interp1[0] = 0;
    g_apfnA26E20Interp2[0] = 0;
    g_apfnA26E20Cubic[0] = 0;
    g_apfnA26E20Create[0] = CreateFloatKeys;
    g_apfnA26E20Delete[0] = DeleteFloatKeys;
    g_apfnA26E20Equal[0] = EqualFloatKeys;
    g_apfnA26E20Save[0] = SaveFloatKeys;
    g_apfnA26E20Copy[0] = CopyFloatKeys;
    g_aucA26E20KeySize[0] = 8;
    g_apfnA26E20Insert[0] = InsertFloatKey;
    g_apfnA26E20Interp[0] = InterpFloatKey;
    g_apfnA26E20IsPosed[0] = IsPosedFloatKey;
    return 1;
}

// Returns the key value at fTime, clamping to the first/last key outside the range and otherwise delegating to the interpolating lookup.
// @fnv 0x00a26d70
// pdb: NiFloatKey::GenInterpDefault | NiFloatKey.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiFloatKey::Equal
// pdb params: fTime, pkKeys, eType, uiNumKeys, ucSize
// pdb locals: uiLastIdx
float NiFloatKey::GetValueAtTime(float time, const void* keys, KeyType type, unsigned int count,
                                   unsigned char keySize)
{
    if (!count)
        return 0.0f; // PC 011F3650, zero-initialized default.
    const auto first = Prefix(keys);
    if (time < first.m_fTime)
        return first.m_fValue;
    const auto last = Prefix(static_cast<const unsigned char*>(keys) + (count - 1) * keySize);
    if (time > last.m_fTime)
        return last.m_fValue;
    unsigned int index = 0;
    return InterpolatePosition(time, keys, type, count, index, keySize);
}

// Selects a key interval for time, interpolates when a next key exists, and updates lastIndex on the multi-key path.
// @fnv 0x00a26b40
// pdb: NiFloatKey::GenInterp | NiFloatKey.obj | retail, call graph, low
// pdb params: fTime, pkKeys, eType, uiNumKeys, uiLastIdx, ucSize
// pdb locals: fLastTime, uiNextIdx, uiNumKeysM1, fNextTime, uiLastIdxCopy, fReturn, fNormTime, interp
float NiFloatKey::InterpolatePosition(float time, const void* keys, KeyType type, unsigned int count,
                                      unsigned int& lastIndex, unsigned char keySize)
{
    if (count == 1 || time == -FLT_MAX)
        return Prefix(keys).m_fValue;

    const auto* bytes = static_cast<const unsigned char*>(keys);
    unsigned int last = lastIndex;
    if (time < Prefix(bytes + last * keySize).m_fTime)
        last = 0;

    // A live track may extrapolate before the first key. At the other end,
    // the cursor can already point to the final record on entry.
    const auto* left = bytes + last * keySize;
    float result;
    for (; last + 1 < count; ++last, left += keySize)
    {
        const auto* right = left + keySize;
        const float end = Prefix(right).m_fTime;
        if (time <= end)
        {
            const float start = Prefix(left).m_fTime;
            const float t = (time - start) / (end - start);
            using Sample = void (__cdecl*)(float, const void*, const void*, float*);
            constexpr FnvKeys::View<Sample> interpolate{FnvKeys::Interpolate, FLOATKEY * FnvKeys::Modes};
            interpolate[type](t, left, right, &result);
            lastIndex = last;
            return result;
        }
    }
    lastIndex = last;
    return Prefix(left).m_fValue;
}
