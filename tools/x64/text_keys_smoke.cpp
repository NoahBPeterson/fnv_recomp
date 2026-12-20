// Isolated Win32 text-key payload and object-stream round trip.
#if !defined(_M_IX86) || defined(NDEBUG)
#error The text key test requires Win32 with assertions enabled
#endif
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <initializer_list>
#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include "NiRTTI.h"
#include "NiObjectNET.h"
#include "NiViewerStrings.h"
#include "NiTextKeyExtraData.h"
#include "NiStringExtraData.h"
#include "fnv_native_extradata.h"
#include "nitextkey_decls.h"
#include "fnv_native_nistream.h"
#include "fnv_native_binary_stream.inl"
#include "archive_nif_test_stream.inl"
#include "ni_clone_maps_smoke.inl"

// Only memory streams should be used by this test.
NiFile* NiFile::GetFile(const char*, OpenMode, unsigned) { std::abort(); }

static_assert(sizeof(NiTextKeyExtraData) == 0x14 && sizeof(TimedTextEntry) == 8);
static_assert(offsetof(NiTextKeyExtraData, m_uiNumKeys) == 0xc && offsetof(NiTextKeyExtraData, m_pKeys) == 0x10);
static_assert(offsetof(TimedTextEntry, m_fTime) == 0 && offsetof(TimedTextEntry, m_kText) == 4);

namespace {
// Name, count, then four (time, text) pairs: two identical strings and a null.
constexpr unsigned char inlineKeys[] = {
    4,0,0,0, 'K','e','y','s', 4,0,0,0,
    0,0,0x80,0xbe, 5,0,0,0, 's','t','a','r','t',
    0,0,0xc0,0x3f, 4,0,0,0, 's','t','o','p',
    0,0,0x20,0x40, 5,0,0,0, 's','t','a','r','t',
    0,0,0x80,0x40, 0,0,0,0
};
constexpr unsigned indexedKeys[] = {
    0, 4, 0xbe800000, 1, 0x3fc00000, 2, 0x40200000, 1, 0x40800000, 0xffffffff
};

struct Payload final : NiBinaryStream
{
    const unsigned char* data;
    unsigned size;

    Payload(const void* bytes, unsigned n) : data(static_cast<const unsigned char*>(bytes)), size(n)
    {
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            auto& input = *static_cast<Payload*>(io);
            assert(count == 1 && (*width == 1 || *width == 4) && input.GetPosition() + n <= input.size);
            std::memcpy(dst, input.data + input.GetPosition(), n);
            return n;
        };
        m_pfnWrite = [](NiBinaryStream* io, const void* src, unsigned n, unsigned* width, unsigned count) {
            auto& output = *static_cast<Payload*>(io);
            assert(count == 1 && *width == 4 && n == 4 && output.GetPosition() + n <= output.size);
            assert(!std::memcmp(src, output.data + output.GetPosition(), n));
            return n;
        };
    }
};

void readKeys(NiObject& object, NiStream& stream, unsigned version, const void* bytes, unsigned length)
{
    Payload input(bytes, length);
    stream.m_uiNifFileVersion = version;
    stream.m_pkIstr = &input;
    object.LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(input.GetPosition() == length);
}

unsigned refs(const NiFixedString& value)
{
    unsigned count;
    std::memcpy(&count, NiGlobalStringTable::GetRealBufferStart(value.m_kHandle), sizeof(count));
    return count;
}

void checkPayload(NiObject& object)
{
    auto& data = static_cast<NiTextKeyExtraData&>(object);
    NiStream stream;
    readKeys(object, stream, 0x14010000, inlineKeys, sizeof(inlineKeys));
    auto* keys = data.m_pKeys;
    assert(data.m_uiNumKeys == 4 && keys && !std::strcmp(data.m_kName.m_kHandle, "Keys"));
    unsigned cookie;
    std::memcpy(&cookie, reinterpret_cast<const char*>(keys) - sizeof(cookie), sizeof(cookie));
    assert(cookie == data.m_uiNumKeys);
    assert(keys[0].m_fTime == -.25f && keys[1].m_fTime == 1.5f && keys[2].m_fTime == 2.5f && keys[3].m_fTime == 4.f);
    assert(!std::strcmp(keys[0].m_kText.m_kHandle, "start") && !std::strcmp(keys[1].m_kText.m_kHandle, "stop"));
    assert(keys[0].m_kText.m_kHandle == keys[2].m_kText.m_kHandle && !keys[3].m_kText.m_kHandle);
    assert(object.RegisterStreamables(stream) && !object.RegisterStreamables(stream));
    auto& table = stream.m_kFixedStrings;
    assert(table.m_uiSize == 3 && table.m_pBase[0].m_kHandle == data.m_kName.m_kHandle);
    assert(table.m_pBase[1].m_kHandle == keys[0].m_kText.m_kHandle);
    assert(table.m_pBase[2].m_kHandle == keys[1].m_kText.m_kHandle);
    stream.m_uiNifFileVersion = 0x14010001;
    Payload output(indexedKeys, sizeof(indexedKeys));
    stream.m_pkOstr = &output;
    object.SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == sizeof(indexedKeys));
    NiPointer<NiObject> other(NiTextKeyExtraData::CreateObject());
    readKeys(*other, stream, 0x14010001, indexedKeys, sizeof(indexedKeys));
    assert(other->IsEqual(&object) && object.IsEqual(other.m_pObject));
    const unsigned empty[] = {0, 0};
    readKeys(object, stream, 0x14010001, empty, sizeof(empty));
    assert(data.m_pKeys == keys && data.m_uiNumKeys == 4 && other->IsEqual(&object));
}

void checkClone(NiObject& object)
{
    auto& data = static_cast<NiTextKeyExtraData&>(object);
    TestContext context;
    NiPointer<NiObject> clone(object.MakeClone(context));
    NiObject* mapped = nullptr;
    assert(clone && clone.m_pObject != &object && object.FindClone(context, mapped) && mapped == clone.m_pObject);
    assert(clone->GetRTTI() == object.GetRTTI() && clone->IsEqual(&object));
    auto& copy = *static_cast<NiTextKeyExtraData*>(clone.m_pObject);
    assert(copy.m_kName.m_kHandle == data.m_kName.m_kHandle && copy.m_uiNumKeys == data.m_uiNumKeys);
    if (!data.m_uiNumKeys) {
        assert(!copy.m_pKeys);
        return;
    }
    assert(copy.m_pKeys && copy.m_pKeys != data.m_pKeys);
    auto& key = copy.m_pKeys[0];
    assert(key.m_kText.m_kHandle == data.m_pKeys[0].m_kText.m_kHandle && refs(key.m_kText) == 5);
    copy.SetName(NiFixedString("Renamed"));
    assert(object.IsEqual(&copy) && std::strcmp(data.m_kName.m_kHandle, "Renamed"));
    key.m_fTime = 9.f;
    assert(!object.IsEqual(&copy) && data.m_pKeys[0].m_fTime == -.25f);
    key.m_fTime = std::numeric_limits<float>::quiet_NaN();
    assert(!copy.IsEqual(&copy));
    key.m_fTime = data.m_pKeys[0].m_fTime;
    FnvNif::AssignFixedString(key.m_kText, data.m_pKeys[1].m_kText);
    assert(!copy.IsEqual(&object));
}

void checkStream(NiObject& object)
{
    char* bytes = nullptr;
    int size = 0;
    {
        NiStream writer;
        writer.InsertObject(&object);
        assert(writer.Save(bytes, size) && bytes && size > 0);
    }
    NiStream reader;
    assert(reader.Load(bytes, size));
    FnvMemory::Free(bytes);
    assert(reader.GetObjectCount() == 1 && reader.GetRootObject(0) != &object);
    assert(object.IsEqual(reader.GetRootObject(0)));
}

void checkViewer(NiObject& object)
{
    NiViewerStringsArray lines(0, 2);
    object.GetViewerStrings(&lines);
    const char* expected[] = {
        "--- NiExtraData ---", "m_pcName = Keys", "--- NiTextKeyExtraData ---", "m_uiNumKeys = 4",
        "TextKey = Time = -0.25 : Text = start", "TextKey = Time = 1.5 : Text = stop",
        "TextKey = Time = 2.5 : Text = start", "TextKey = Time = 4 : Text = NULL"
    };
    assert(lines.m_usSize == sizeof(expected) / sizeof(*expected) && lines.m_usESize == lines.m_usSize);
    for (unsigned i = 0; i < lines.m_usSize; ++i) {
        assert(!std::strcmp(lines.m_pBase[i], expected[i]));
        _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
}

template<unsigned N, unsigned M>
void checkExtraViewer(NiObject* (*factory)(), const unsigned (&bytes)[N], const char* const (&expected)[M])
{
    NiPointer<NiObject> object(factory());
    NiStream stream;
    readKeys(*object, stream, 0x14010001, bytes, sizeof(bytes));
    NiViewerStringsArray lines(0, 1);
    object->GetViewerStrings(&lines);
    assert(lines.m_usSize == M && lines.m_usESize == M);
    for (unsigned i = 0; i < M; ++i)
    {
        assert(!std::strcmp(lines.m_pBase[i], expected[i]));
        _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
}

void checkExtraViewers()
{
    const unsigned scalar[] = {0xffffffff, 0x3fc00000};
    const unsigned array[] = {0xffffffff, 2, 0x3fc00000, 0xc0000000};
    const unsigned vector[] = {0xffffffff, 0x3fc00000, 0xc0000000, 0, 0x3f000000};
    const char* scalarLines[] = {"--- NiExtraData ---", "m_pcName = NULL",
        "--- NiFloatExtraData ---", "m_fValue = 1.5"};
    const char* arrayLines[] = {"--- NiExtraData ---", "m_pcName = NULL",
        "--- NiFloatsExtraData ---", "m_uiSize = 2", "m_pfValue[i] = 1.5", "m_pfValue[i] = -2"};
    const char* vectorLines[] = {"--- NiExtraData ---", "m_pcName = NULL",
        "--- NiVectorExtraData ---", "Vector = (1.500,-2.000,0.000,0.500)"};
    checkExtraViewer(NiFloatExtraData_CreateObject, scalar, scalarLines);
    checkExtraViewer(NiFloatsExtraData_CreateObject, array, arrayLines);
    checkExtraViewer(NiVectorExtraData_CreateObject, vector, vectorLines);
}

void checkStringExtra()
{
    NiPointer<NiObject> owner(NiStringExtraData_CreateObject());
    NiExtraData parent;
    auto& data = *static_cast<NiStringExtraData*>(owner.m_pObject);
    assert(owner->GetRTTI() == &NiStringExtraData::ms_RTTI);
    assert(owner->GetRTTI()->m_pkBaseRTTI == parent.GetRTTI());
    NiStream stream;
    const unsigned char bytes[] = {3,0,0,0, 'P','r','n', 4,0,0,0, 'H','e','a','d'};
    readKeys(*owner, stream, 0x14010000, bytes, sizeof(bytes));
    assert(!std::strcmp(data.m_kName.m_kHandle, "Prn") && !std::strcmp(data.GetString().m_kHandle, "Head"));
    assert(owner->RegisterStreamables(stream) && !owner->RegisterStreamables(stream));
    assert(stream.m_kFixedStrings.m_uiSize == 2);
    const unsigned indices[] = {0, 1};
    stream.m_uiNifFileVersion = 0x14010001;
    Payload output(indices, sizeof(indices));
    stream.m_pkOstr = &output;
    owner->SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == sizeof(indices));
    NiStringExtraData copy;
    readKeys(copy, stream, 0x14010001, indices, sizeof(indices));
    copy.SetName(NiFixedString("Different key"));
    assert(owner->IsEqual(&copy) && !owner->IsEqual(nullptr));
    FnvNif::AssignFixedString(copy.m_kString, NiFixedString("Arm"));
    assert(!owner->IsEqual(&copy));
    TestContext clones;
    const auto before = refs(data.GetString());
    NiPointer<NiObject> clone(owner->CreateSharedClone(clones));
    assert(clone && clone.m_pObject != owner.m_pObject && owner->IsEqual(clone.m_pObject));
    assert(owner->CreateSharedClone(clones) == clone.m_pObject && refs(data.GetString()) == before + 1);
    assert(static_cast<NiStringExtraData*>(clone.m_pObject)->m_kName.m_kHandle == data.m_kName.m_kHandle);
    clone = nullptr;
    assert(refs(data.GetString()) == before);
    NiViewerStringsArray lines(0, 1);
    owner->GetViewerStrings(&lines);
    const char* expected[] = {"--- NiExtraData ---", "m_pcName = Prn", "--- NiStringExtraData ---", "m_kString = Head"};
    assert(lines.m_usSize == 4 && lines.m_usESize == 4);
    for (unsigned i = 0; i < 4; ++i) {
        assert(!std::strcmp(lines.m_pBase[i], expected[i]));
        _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
}

// The PC calls DeleteThis before shifting slots. Re-enter the accessor
// while the owner's lock is held, as a tile does during teardown.
struct TrackedExtra final : NiExtraData
{
    NiObjectNET& owner;
    unsigned& trace;
    unsigned tag;
    unsigned expectedSize;
    TrackedExtra(NiObjectNET& node, unsigned& order, unsigned id, unsigned count)
        : owner(node), trace(order), tag(id), expectedSize(count) {}
    ~TrackedExtra() override
    {
        assert(owner.m_usExtraDataSize == expectedSize && !GetRefCount());
        assert(owner.m_ppkExtra[expectedSize - 1] == this);
        if (expectedSize > 1) {
            auto* first = owner.m_ppkExtra[0];
            assert(owner.GetExtraData(first->m_kName) == first);
        }
        trace = trace * 10 + tag;
    }
};

void checkExtraRemoval()
{
    NiObjectNET parent;
    unsigned trace = 0;
    NiFixedString key("Parent");
    NiPointer<NiExtraData> existing(new NiExtraData);
    assert(!parent.SetExtraDataSize(0) && !parent.AddExtraData(nullptr));
    assert(!parent.AddExtraData(NiFixedString(), existing.m_pObject) && !parent.m_ppkExtra);
    assert(parent.AddExtraData(key, existing.m_pObject) && parent.m_usMaxSize == 1);
    assert(!parent.AddExtraData(NiFixedString("Other"), existing.m_pObject));
    auto* rejected = new TrackedExtra(parent, trace, 9, 2);
    assert(!parent.AddExtraData(key, rejected) && trace == 9);
    assert(!parent.AddExtraData(existing.m_pObject) && existing->GetRefCount() == 2);
    assert(parent.m_usMaxSize == 3 && parent.m_usExtraDataSize == 1);
    assert(!parent.m_ppkExtra[1] && !parent.m_ppkExtra[2]);
    assert(!parent.RemoveExtraDataAt(1) && !parent.RemoveExtraData(NiFixedString("Absent")));
    assert(parent.RemoveExtraData(key) && existing->GetRefCount() == 1 && !parent.m_usExtraDataSize);
    auto* unnamed = new NiStringExtraData;
    assert(parent.AddExtraData(unnamed) && !std::strcmp(unnamed->m_kName.m_kHandle, "NiStringED000"));
    parent.RemoveAllExtraData();
    assert(!parent.m_ppkExtra && !parent.m_usMaxSize && !parent.m_usExtraDataSize);
    // Record the actual slot order after handle sorting and check that
    // RemoveAllExtraData releases the last remaining slot each time.
    for (const char* name : {"A", "B", "C"})
        assert(parent.AddExtraData(NiFixedString(name), new TrackedExtra(parent, trace, 0, 0)));
    for (unsigned i = 0; i < 3; ++i) {
        auto* entry = static_cast<TrackedExtra*>(parent.m_ppkExtra[i]);
        entry->tag = entry->expectedSize = i + 1;
    }
    parent.RemoveAllExtraData();
    assert(trace == 9321 && !parent.m_ppkExtra && !parent.m_usMaxSize && !parent.m_usExtraDataSize);
    assert(parent.SetExtraDataSize(1));
    parent.m_ppkExtra[0] = nullptr;
    parent.m_usExtraDataSize = 1;
    assert(parent.RemoveExtraDataAt(0) && !parent.m_usExtraDataSize);
    parent.RemoveAllExtraData();
}

void checkTextKeys()
{
    NiFixedString start("start"), stop("stop"), name("Keys");
    NiPointer<NiObject> owner(NiTextKeyExtraData::CreateObject());
    assert(owner && owner->GetRefCount() == 1 && owner->GetRTTI() == &NiTextKeyExtraData::ms_RTTI);
    NiExtraData other;
    assert(NiTextKeyExtraData::ms_RTTI.m_pkBaseRTTI == other.GetRTTI());
    assert(!owner->IsEqual(nullptr) && !owner->IsEqual(&other));
    auto& data = *static_cast<NiTextKeyExtraData*>(owner.m_pObject);
    assert(!data.m_uiNumKeys && !data.m_pKeys && !data.m_kName.m_kHandle);
    checkClone(*owner);
    checkStream(*owner);
    checkPayload(*owner);
    NiPointer<NiObject> empty(NiTextKeyExtraData::CreateObject());
    assert(!owner->IsEqual(empty.m_pObject));
    assert(refs(start) == 3 && refs(stop) == 2 && refs(name) == 2);
    checkClone(*owner);
    checkViewer(*owner);
    checkStream(*owner);
    assert(refs(start) == 3 && refs(stop) == 2 && refs(name) == 2 && owner->GetRefCount() == 1);
    owner = nullptr;
    assert(refs(start) == 1 && refs(stop) == 1 && refs(name) == 1);
}
}

int main()
{
    assert(FnvMemory::Initialize());
    const auto before = NiRefObject::ms_lObjectCount;
    assert(NiStream::RegisterObjectLoader("NiTextKeyExtraData", &NiTextKeyExtraData::CreateObject) == 0);
    checkTextKeys();
    checkExtraViewers();
    checkStringExtra();
    checkExtraRemoval();
    std::puts("Win32 string extras: registration, streams, clone map, reentrant release and duplicate ownership passed");
    NiStream::UnregisterObjectLoader("NiTextKeyExtraData");
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 text keys: factory, streams, registration, equality, clone, viewer and ownership passed");
}
