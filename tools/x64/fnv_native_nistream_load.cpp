// The engine's typed stream lifecycle, not a view of the 32-bit object.
#include "NiStream.h"
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiObject.h"
#include "NiPointer.h"
#include "NiNode.h"
#include "NiSceneTypes.h"
#include "NiBinaryStream.h"
#include "NiFile.h"
#include "NiFixedString.h"
#include "NiObjectGroup.h"
#include "NiRTTI.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nistream.h"
#if !defined(FNV_TEST_COMPILED_NIOBJECT) && !defined(FNV_SEPARATE_SCENE_PROVIDERS)
#include "fnv_native_nistream_group.inl"
#endif
#include "fnv_native_stream_bytes.h"
#include "fnv_native_stream_lock.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <new>
#include <stdexcept>
#include <limits>
#include <type_traits>
#include <unordered_map>

struct NiStreamSaveLinks {
    std::unordered_map<const NiObject*, unsigned> ids;
    // ChangeObject can replace a BSReference with an already linked object.
    // Only objects that read their own payload should consume pending links.
    std::vector<bool> substituted;
};

namespace {
constexpr unsigned kCurrentVersion = 0x14020007;
constexpr unsigned kCurrentUserVersion = 11;
constexpr unsigned kSizedBlocks = 0x14020005;
constexpr unsigned kFixedStrings = 0x14010001;
constexpr unsigned kHasRTTI = 0x05000001;
constexpr unsigned kHasGroups = 0x05000006;
constexpr unsigned kMaxObjects = 0x100000;
constexpr unsigned kNullLink = 0xffffffffU;
using Links = NiStream::NiTPrimitiveSetStorage<unsigned>;
using Objects = NiStream::NiTLargeArrayStorage<NiPointer<NiObject>>;

template <class T>
void ReplaceArray(NiStream::NiTLargeArrayStorage<T>& array, unsigned capacity)
{
    if (capacity == array.m_uiMaxSize)
        return;
    auto slots = capacity ? std::make_unique<T[]>(capacity) : nullptr;
    const auto size = (std::min)(array.m_uiSize, capacity);
    unsigned live = 0;
    for (unsigned i = 0; i < size; ++i) {
        slots[i] = array.m_pBase[i];
        if constexpr (std::is_same_v<T, NiPointer<NiObject>>)
            live += slots[i].m_pObject != nullptr;
        else
            ++live;
    }
    delete[] array.m_pBase;
    array.m_pBase = slots.release();
    array.m_uiMaxSize = capacity;
    array.m_uiSize = size;
    array.m_uiESize = live;
}

void PutObject(Objects& array, unsigned index, NiObject* object)
{
    if (index >= kMaxObjects)
        throw std::length_error("NIF object table is too large");
    if (index >= array.m_uiMaxSize) {
        const auto growth = (std::max)(1U, (std::max)(array.m_uiGrowBy, array.m_uiMaxSize / 2));
        ReplaceArray(array, (std::min)(kMaxObjects, (std::max)(index + 1, array.m_uiMaxSize + growth)));
    }
    const bool wasSet = array.m_pBase[index].m_pObject != nullptr;
    array.m_pBase[index] = object;
    array.m_uiESize += object != nullptr;
    array.m_uiESize -= wasSet;
    array.m_uiSize = (std::max)(array.m_uiSize, index + 1);
}

bool Error(NiStream& stream, unsigned code, const char* message)
{
    stream.m_uiLastError = code;
    const auto size = (std::min)(std::strlen(message), sizeof(stream.m_acLastErrorMessage) - 1);
    std::memcpy(stream.m_acLastErrorMessage, message, size);
    stream.m_acLastErrorMessage[size] = '\0';
    return false;
}

void AppendLink(Links& table, unsigned value)
{
    if (table.m_uiUsed == table.m_uiAlloced) {
        if (table.m_uiAlloced >= 0x1000000U)
            throw std::length_error("NIF link table overflow");
        const auto capacity = table.m_uiAlloced ? 2 * table.m_uiAlloced : 16;
        auto* next = static_cast<unsigned*>(FnvMemory::Reallocate(table.m_pBase, sizeof(unsigned) * capacity));
        if (!next)
            throw std::bad_alloc();
        table.m_pBase = next;
        table.m_uiAlloced = capacity;
    }
    table.m_pBase[table.m_uiUsed++] = value;
}

unsigned ReadUnsigned(NiStream& stream)
{
    unsigned value = 0;
    FnvStartup::ReadStreamValue(stream, value);
    return value;
}

void ClearGroups(NiStream& stream)
{
    auto& groups = stream.m_kGroups;
    for (unsigned i = 1; i < groups.m_usSize; ++i)
        if (groups.m_pBase[i])
            groups.m_pBase[i]->DecRefCount();
    delete[] groups.m_pBase;
    groups.m_pBase = nullptr;
    groups.m_usSize = groups.m_usMaxSize = groups.m_usESize = 0;
}

bool CheckLoading(const NiStream& stream)
{
    if (stream.m_eBackgroundLoadStatus == NiStream::CANCELLING)
        return false;
    if (stream.m_eBackgroundLoadStatus == NiStream::PAUSING ||
        stream.m_eBackgroundLoadStatus == NiStream::PAUSED)
        throw std::runtime_error("Background NIF pause is not ported");
    return true;
}

void SkipPayload(NiStream& stream, unsigned count)
{
    unsigned char bytes[4096];
    while (count) {
        const auto chunk = (std::min)(count, static_cast<unsigned>(sizeof(bytes)));
        FnvStartup::ReadStreamBytes(stream, bytes, chunk, 1);
        count -= chunk;
    }
}

class BufferInput final : public NiBinaryStream {
public:
    BufferInput(const char* data, unsigned length) : m_data(data), m_size(length) { m_pfnRead = Read; }
    void SetEndianSwap(bool swap) override { m_swap = swap; }

private:
    const char* m_data;
    unsigned m_size;
    bool m_swap = false;
    static unsigned Read(NiBinaryStream* input, void* out, unsigned count, unsigned* components, unsigned steps)
    {
        auto& self = *static_cast<BufferInput*>(input);
        if (self.m_uiAbsoluteCurrentPos >= self.m_size)
            return 0;
        const auto got = (std::min)(count, self.m_size - self.m_uiAbsoluteCurrentPos);
        if (!got)
            return 0;
        auto* bytes = static_cast<unsigned char*>(out);
        std::memcpy(bytes, self.m_data + self.m_uiAbsoluteCurrentPos, got);
        if (self.m_swap && steps)
            for (unsigned pos = 0, step = 0; pos < got;) {
                const auto width = components[step++ % steps];
                if (!width || width > got - pos)
                    break;
                std::reverse(bytes + pos, bytes + pos + width);
                pos += width;
            }
        return got;
    }
};

void SwapComponents(void* buffer, unsigned bytes, const unsigned* components, unsigned count)
{
    if (!count)
        return;
    auto* data = static_cast<unsigned char*>(buffer);
    for (unsigned pos = 0, i = 0; pos < bytes;) {
        const auto width = components[i++ % count];
        if (!width || width > bytes - pos)
            break;
        std::reverse(data + pos, data + pos + width);
        pos += width;
    }
}

class BufferOutput final : public NiBinaryStream {
public:
    BufferOutput() { m_pfnWrite = Write; }
    void SetEndianSwap(bool swap) override { m_swap = swap; }
    void Seek(int delta) override
    {
        const auto next = static_cast<long long>(m_uiAbsoluteCurrentPos) + delta;
        if (next < 0 || static_cast<size_t>(next) > bytes.size())
            throw std::runtime_error("NIF output seek escapes the buffer");
        m_uiAbsoluteCurrentPos = static_cast<unsigned>(next);
    }
    std::vector<unsigned char> bytes;

private:
    bool m_swap = false;
    static unsigned Write(NiBinaryStream* output, const void* data, unsigned count, unsigned* components, unsigned steps)
    {
        auto& self = *static_cast<BufferOutput*>(output);
        const auto pos = self.m_uiAbsoluteCurrentPos;
        if (count > (std::numeric_limits<int>::max)() - pos)
            throw std::length_error("NIF output exceeds the 32-bit stream size");
        if (pos + count > self.bytes.size())
            self.bytes.resize(pos + count);
        auto* dest = self.bytes.data() + pos;
        std::memcpy(dest, data, count);
        if (self.m_swap)
            SwapComponents(dest, count, components, steps);
        return count;
    }
};

// Serializers receive a native stream that cannot consume bytes belonging to
// the next block. Reads through this adapter advance the underlying stream
// too, and preserve multi-component endian conversion.
class BlockInput final : public NiBinaryStream {
public:
    BlockInput(NiBinaryStream& input, unsigned length) : m_input(input), m_begin(input.GetPosition())
    {
        if (length > (std::numeric_limits<unsigned>::max)() - m_begin)
            throw std::length_error("NIF block position overflow");
        m_end = m_begin + length;
        m_uiAbsoluteCurrentPos = m_begin; // Object code sees the original file offsets.
        m_pfnRead = Read;
    }
    unsigned Remaining() const { return m_end - m_uiAbsoluteCurrentPos; }
    void Seek(int delta) override
    {
        const auto position = static_cast<long long>(m_uiAbsoluteCurrentPos) + delta;
        if (position < m_begin || position > m_end)
            throw std::runtime_error("NIF object tried to seek past its block");
        m_input.Seek(delta);
        if (m_input.GetPosition() != position)
            throw std::runtime_error("NIF object stream seek failed");
        m_uiAbsoluteCurrentPos = static_cast<unsigned>(position);
    }

private:
    NiBinaryStream& m_input;
    unsigned m_begin;
    unsigned m_end;
    static unsigned Read(NiBinaryStream* input, void* data, unsigned bytes, unsigned* components, unsigned count)
    {
        auto& self = *static_cast<BlockInput*>(input);
        if (bytes > self.m_end - self.m_uiAbsoluteCurrentPos)
            throw std::runtime_error("NIF object tried to read past its block");
        return self.m_input.BinaryRead(data, bytes, components, count);
    }
};
}

unsigned FnvNif::RemainingBlockBytes(const NiStream& stream)
{
    const auto* window = dynamic_cast<const BlockInput*>(stream.m_pkIstr);
    return window ? window->Remaining() : (std::numeric_limits<unsigned>::max)();
}

NiStream::NiStream()
    : m_BSStreamHeader{}, m_kGroups{}, m_uiNifFileVersion(kCurrentVersion), m_uiNifFileUserDefinedVersion(kCurrentUserVersion),
      m_acFileName{}, m_bSaveLittleEndian(true), m_bSourceIsLittleEndian(true), m_pkSearchPath(nullptr),
      m_kObjects{}, m_kObjectSizes{}, m_kTopObjects{}, m_kFixedStrings{}, m_pkIstr(nullptr), m_pkOstr(nullptr),
      m_kLinkIDs{}, m_uiLinkIndex(0), m_kLinkIDBlocks{}, m_uiLinkBlockIndex(0), m_pkSaveLinks(nullptr),
      m_usNiAVObjectFlags(0), m_usNiTimeControllerFlags(0), m_usNiPropertyFlags(0), m_eBackgroundLoadStatus(IDLE),
      m_bBackgroundLoadExitStatus(false), m_uiLoad(0), m_uiLink(0), m_uiPostLink(0), m_pkThread(nullptr),
      m_pkBGLoadProc(nullptr), m_ePriority(2), m_kAffinity{0xffffffffU, 0xffffffffU}, m_acLastLoadedRTTI{},
      m_uiLastError(0), m_acLastErrorMessage{}, m_acFilePath{}
{
    m_kGroups.m_usGrowBy = 1;
    m_kObjects.m_uiGrowBy = 1024;
    m_kTopObjects.m_uiGrowBy = m_kObjectSizes.m_uiGrowBy = 1;
    m_kFixedStrings.m_uiGrowBy = 128;
    m_BSStreamHeader.uiVersion = 34;
}

NiStream::~NiStream()
{
    // Load/Save borrow their stream for the duration of the virtual call.
    ClearTopLevelObjects();
    ResetStreamState();
    FnvMemory::Free(m_kLinkIDs.m_pBase);
    FnvMemory::Free(m_kLinkIDBlocks.m_pBase);
    delete m_pkSaveLinks;
}

void NiStream::vf07() {} // PC 0x00A29680 is the empty virtual callback.

void NiStream::ResetStreamState()
{
    std::lock_guard<std::recursive_mutex> guard(FnvNif::StreamObjectLock());
    ReplaceArray(m_kObjects, 0);
    ClearGroups(*this);
    if (m_pkSaveLinks) {
        m_pkSaveLinks->ids.clear();
        m_pkSaveLinks->substituted.clear();
    }
    m_kLinkIDs.m_uiUsed = m_kLinkIDBlocks.m_uiUsed = m_uiLinkIndex = m_uiLinkBlockIndex = 0;
}

void NiStream::ClearTopLevelObjects()
{
    std::lock_guard<std::recursive_mutex> guard(FnvNif::StreamObjectLock());
    ReplaceArray(m_kTopObjects, 0);
    ReplaceArray(m_kObjectSizes, 0);
    ClearFixedStrings();
}

bool NiStream::Load(NiBinaryStream* input)
{
    if (m_pkIstr)
        return Error(*this, 2, "A NIF load is already in progress.");
    if (!input || !static_cast<bool>(*input))
        return Error(*this, 1, "Cannot open NIF input.");
    m_pkIstr = input;
    struct ResetInput { NiBinaryStream*& input; ~ResetInput() { input = nullptr; } } reset{m_pkIstr};
    return LoadStream();
}

void NiStream::SetStreamPath(const char* path)
{
    const auto size = path ? (std::min)(std::strlen(path), sizeof(m_acFilePath) - 1) : 0;
    if (size)
        std::memmove(m_acFilePath, path, size);
    m_acFilePath[size] = '\0';
    for (unsigned i = 0; i < size; ++i)
        if (m_acFilePath[i] == '/')
            m_acFilePath[i] = '\\';
}

extern bool DAT_011f4780;

bool NiStream::GetNextSearchPath(char* output, unsigned capacity)
{
    if (!DAT_011f4780 || !output || !capacity)
        return false;
    const auto size = (std::min)(std::strlen(m_acFilePath), static_cast<size_t>(capacity) - 1);
    std::memmove(output, m_acFilePath, size);
    output[size] = '\0';
    DAT_011f4780 = false;
    return true;
}

bool NiStream::Load(const char* name)
{
    if (!name || !*name || std::strlen(name) >= sizeof(m_acFileName))
        return Error(*this, 1, "Invalid NIF filename.");
    SetStreamPath(name);
    std::memcpy(m_acFileName, m_acFilePath, std::strlen(m_acFilePath) + 1);
    std::unique_ptr<NiFile> file(NiFile::GetFile(m_acFileName, NiFile::READ_ONLY, 0x8000));
    return Load(file.get());
}

bool NiStream::Load(char* buffer, int size)
{
    if (!buffer || size <= 0)
        return Error(*this, 1, "NIF memory buffer is empty.");
    BufferInput input(buffer, static_cast<unsigned>(size));
    return Load(&input);
}

extern unsigned char DAT_011f607c;

bool NiStream::LoadHeader()
{
    if (!m_pkIstr)
        return Error(*this, 2, "NIF input is not initialized.");
    FnvNif::Header header;
    FnvNif::Error error;
    if (!FnvNif::ReadHeader(*m_pkIstr, DAT_011f607c != 0, header, m_BSStreamHeader, error))
        return Error(*this, error.code, error.message.c_str());
    ReplaceArray(m_kObjects, header.blocks);
    m_uiNifFileVersion = header.version;
    m_uiNifFileUserDefinedVersion = header.userVersion;
    m_bSourceIsLittleEndian = header.littleEndian;
    return true;
}

bool NiStream::LoadRTTIString(char* name, unsigned capacity)
{
    return (m_pkIstr && FnvNif::ReadTypeName(*m_pkIstr, name, capacity)) ||
        Error(*this, 2, "Invalid or truncated NIF type name.");
}

bool NiStream::LoadRTTIAndObjects()
{
    if (!m_pkIstr)
        return Error(*this, 2, "NIF input is not initialized.");
    FnvNif::TypeTable types;
    FnvNif::Error error;
    std::vector<FnvNif::Factory> factories;
    if (!FnvNif::ReadTypeTable(*m_pkIstr, m_kObjects.m_uiMaxSize, m_uiNifFileVersion, types, error) ||
        !FnvNif::ResolveTypes(types, m_uiNifFileVersion, factories, error))
        return Error(*this, error.code, error.message.c_str());
    for (unsigned i = 0; i < factories.size(); ++i) {
        auto* object = factories[i] ? factories[i]() : nullptr;
        if (factories[i] && !object)
            return Error(*this, 5, "NIF create function returned no object.");
        PutObject(m_kObjects, i, object);
    }
    return true;
}

bool NiStream::LoadObject()
{
    char name[256];
    if (!LoadRTTIString(name, sizeof(name)))
        return false;
    auto factory = FnvNif::FindFactory(name);
    if (!factory)
        return Error(*this, 5, (std::string(name) + ": cannot find create function.").c_str());
    auto* object = factory();
    if (!object)
        return Error(*this, 5, "NIF create function returned no object.");
    const NiPointer<NiObject> retain(object);
    PutObject(m_kObjects, m_uiLoad, object);
    object->LoadBinary(*this);
    return true;
}

bool NiStream::LoadObjectSizeTable()
{
    if (!m_pkIstr)
        return Error(*this, 2, "NIF input is not initialized.");
    std::vector<unsigned> sizes;
    FnvNif::Error error;
    if (!FnvNif::ReadBlockSizes(*m_pkIstr, m_kObjects.m_uiSize, sizes, error))
        return Error(*this, error.code, error.message.c_str());
    const auto count = static_cast<unsigned>(sizes.size());
    ReplaceArray(m_kObjectSizes, count);
    if (count)
        std::copy(sizes.begin(), sizes.end(), m_kObjectSizes.m_pBase);
    m_kObjectSizes.m_uiSize = m_kObjectSizes.m_uiESize = count;
    return true;
}

void NiStream::LoadObjectGroups()
{
    const unsigned count = ReadUnsigned(*this);
    if (count >= 0xffffU)
        throw std::length_error("NIF group table overflow");
    ClearGroups(*this);
    m_kGroups.m_pBase = new NiObjectGroup*[count + 1]{};
    m_kGroups.m_usMaxSize = static_cast<unsigned short>(count + 1);
    m_kGroups.m_usSize = 1; // ID zero means independent allocations.
    unsigned total = 0;
    for (unsigned i = 1; i <= count; ++i) {
        const unsigned size = ReadUnsigned(*this);
        if (size > 0x20000000U - total)
            throw std::length_error("NIF object groups exceed the allocation limit");
        total += size;
        auto group = std::make_unique<NiObjectGroup>();
        group->m_uiSize = size;
        group->m_pvBuffer = size ? FnvMemory::Allocate(size) : nullptr;
        if (size && !group->m_pvBuffer)
            throw std::bad_alloc();
        group->m_pvFree = group->m_pvBuffer;
        group->m_uiRefCount = 1;
        m_kGroups.m_pBase[i] = group.release();
        ++m_kGroups.m_usSize;
        ++m_kGroups.m_usESize;
    }
}

void NiObjectGroup::DecRefCount()
{
    if (_InterlockedDecrement(reinterpret_cast<volatile long*>(&m_uiRefCount)) == 0) {
        FnvMemory::Free(m_pvBuffer);
        delete this;
    }
}

void* NiObjectGroup::Allocate(unsigned size)
{
    if (!m_pvFree)
        return nullptr;
    auto* base = static_cast<char*>(m_pvBuffer);
    auto* cursor = static_cast<char*>(m_pvFree);
    const auto available = m_uiSize - static_cast<size_t>(cursor - base);
    if (size > available)
        return nullptr;
    m_pvFree = cursor + size;
    _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_uiRefCount));
    return cursor;
}

NiObject* NiStream::GetLoadedObject(unsigned id)
{
    if (id == kNullLink)
        return nullptr;
    if (id >= m_kObjects.m_uiSize)
        throw std::runtime_error("NIF object link is out of range");
    return m_kObjects.m_pBase[id].m_pObject;
}

NiObject* NiStream::GetLoadedObject()
{
    if (m_uiLinkIndex >= m_kLinkIDs.m_uiUsed)
        throw std::runtime_error("NIF object is missing a link");
    return GetLoadedObject(m_kLinkIDs.m_pBase[m_uiLinkIndex++]);
}

NiObject* NiStream::DeserializeObject() { return GetLoadedObject(ReadUnsigned(*this)); }
void NiStream::ReadLinkID() { AppendLink(m_kLinkIDs, ReadUnsigned(*this)); }
void NiStream::ReadLinkArray() { ReadMultipleLinkIDs(); }
unsigned NiStream::ReadMultipleLinkIDs()
{
    const auto count = ReadUnsigned(*this);
    if (count > kMaxObjects)
        throw std::length_error("NIF object link array exceeds the stream limit");
    SetLinkIDCount(count);
    for (unsigned i = 0; i < count; ++i)
        ReadLinkID();
    return count;
}

void NiStream::SetLinkIDCount(unsigned links) { AppendLink(m_kLinkIDBlocks, links); }
unsigned NiStream::GetLinkID()
{
    if (m_uiLinkBlockIndex >= m_kLinkIDBlocks.m_uiUsed)
        throw std::runtime_error("NIF object is missing its link count");
    return m_kLinkIDBlocks.m_pBase[m_uiLinkBlockIndex++];
}

void NiStream::LoadTopLevelObjects()
{
    const unsigned count = ReadUnsigned(*this);
    if (count > kMaxObjects)
        throw std::length_error("NIF root table overflow");
    for (unsigned i = 0; i < count; ++i)
        PutObject(m_kTopObjects, i, DeserializeObject());
}

// @fnv 0x00a63cb0
void NiStream::SetSelectiveUpdateFlagsTTTFRecursive(NiAVObject* object)
{
    object->m_uFlags = (object->m_uFlags & ~0x10u) | 0x0eu;
    if (NiNode* node = object->IsSceneNode()) {
        for (unsigned i = 0; i < node->m_kChildren.m_usSize; ++i)
            if (auto* child = node->m_kChildren.m_pBase[i].m_pObject)
                SetSelectiveUpdateFlagsTTTFRecursive(child);
    }
}

// @fnv 0x00a63d10
void NiStream::SetSelectiveUpdateFlagsForOldVersions()
{
    // The PC header reader normally requires 4.2.1.0 or newer. The load
    // pass still uses its own earlier cutoff and scans the link-ID table.
    if (m_uiNifFileVersion >= 0x0401000cu)
        return;
    for (unsigned i = 0; i < m_kObjects.m_uiSize; ++i) {
        auto* object = m_kObjects.m_pBase[i].m_pObject;
        if (!object || !object->IsKindOfType(&FnvStartup::NiAVObjectRTTI))
            continue;
        auto* scene = static_cast<NiAVObject*>(object);
        if (!scene->m_pkParent)
            SetSelectiveUpdateFlagsTTTFRecursive(scene);
    }
}

// @fnv 0x00a65c60
bool NiStream::LoadStream()
{
    ClearTopLevelObjects();
    ResetStreamState();
    m_uiLastError = 0;
    m_acLastErrorMessage[0] = '\0';
    m_acLastLoadedRTTI[0] = '\0';
    m_uiLoad = m_uiLink = m_uiPostLink = 0;
    m_bBackgroundLoadExitStatus = false;
    // A failed transaction must never expose a partial root graph. Successful
    // loads retain only the roots; other references are owned by the objects.
    struct Finish {
        NiStream& stream;
        ~Finish() {
            stream.ResetStreamState();
            if (!stream.m_bBackgroundLoadExitStatus)
                stream.ClearTopLevelObjects();
        }
    } finish{*this};
    try {
        if (!LoadHeader())
            return false;
        const bool typed = m_uiNifFileVersion >= kHasRTTI;
        const bool sized = m_uiNifFileVersion >= kSizedBlocks;
        const auto count = m_kObjects.m_uiMaxSize;
        if ((typed && !LoadRTTIAndObjects()) || (sized && !LoadObjectSizeTable()) ||
            (m_uiNifFileVersion >= kFixedStrings && !LoadFixedStrings()))
            return false;
        if (m_uiNifFileVersion >= kHasGroups)
            LoadObjectGroups();
        for (; m_uiLoad < count; ++m_uiLoad) {
            if (!CheckLoading(*this))
                return Error(*this, 2, "NIF load cancelled.");
            if (!typed) {
                if (!LoadObject())
                    return false;
                continue;
            }
            const auto begin = m_pkIstr->GetPosition();
            auto* object = m_kObjects.m_pBase[m_uiLoad].m_pObject;
            if (object) {
                const NiPointer<NiObject> keepAlive(object);
                if (const auto* rtti = object->GetRTTI()) {
                    const auto length = (std::min)(std::strlen(rtti->m_pcName), sizeof(m_acLastLoadedRTTI) - 1);
                    std::memcpy(m_acLastLoadedRTTI, rtti->m_pcName, length);
                    m_acLastLoadedRTTI[length] = '\0';
                }
                if (sized) {
                    BlockInput block(*m_pkIstr, m_kObjectSizes.m_pBase[m_uiLoad]);
                    struct Restore { NiBinaryStream*& slot; NiBinaryStream* input; ~Restore() { slot = input; } };
                    Restore restore{m_pkIstr, m_pkIstr};
                    m_pkIstr = &block;
                    object->LoadBinary(*this);
                } else {
                    object->LoadBinary(*this);
                }
            } else {
                SkipPayload(*this, m_kObjectSizes.m_pBase[m_uiLoad]);
            }
            if (sized && m_pkIstr->GetPosition() - begin != m_kObjectSizes.m_pBase[m_uiLoad])
                return Error(*this, 2, (std::string(m_acLastLoadedRTTI) + ": NIF block size mismatch.").c_str());
        }
        LoadTopLevelObjects();
        const auto substituted = [this](unsigned i) {
            return m_pkSaveLinks && i < m_pkSaveLinks->substituted.size() && m_pkSaveLinks->substituted[i];
        };
        for (; m_uiLink < count; ++m_uiLink) {
            if (!CheckLoading(*this))
                return Error(*this, 2, "NIF load cancelled.");
            if (auto* object = m_kObjects.m_pBase[m_uiLink].m_pObject; object && !substituted(m_uiLink))
                object->LinkObject(*this);
        }
        for (; m_uiPostLink < count; ++m_uiPostLink) {
            if (!CheckLoading(*this))
                return Error(*this, 2, "NIF load cancelled.");
            if (auto* object = m_kObjects.m_pBase[m_uiPostLink].m_pObject; object && !substituted(m_uiPostLink))
                object->PostLinkObject(*this);
        }
        for (unsigned i = 0; i < m_kTopObjects.m_uiSize; ++i) {
            if (!CheckLoading(*this))
                return Error(*this, 2, "NIF load cancelled.");
            FnvNif::RunPostProcess(*this, m_kTopObjects.m_pBase[i].m_pObject);
        }
        if (!CheckLoading(*this))
            return Error(*this, 2, "NIF load cancelled.");
        SetSelectiveUpdateFlagsForOldVersions();
        m_bBackgroundLoadExitStatus = true;
        return true;
    } catch (const std::exception& exception) {
        return Error(*this, 2, exception.what());
    }
}

void NiStream::ChangeObject(NiObject* object)
{
    if (m_uiLoad >= m_kObjects.m_uiSize)
        throw std::runtime_error("No current NIF block to replace");
    if (object == m_kObjects.m_pBase[m_uiLoad].m_pObject)
        return;
    if (!m_pkSaveLinks)
        m_pkSaveLinks = new NiStreamSaveLinks;
    m_pkSaveLinks->substituted.resize(m_kObjects.m_uiSize);
    m_pkSaveLinks->substituted[m_uiLoad] = true;
    PutObject(m_kObjects, m_uiLoad, object);
}
void NiStream::InsertObject(NiObject* object) { PutObject(m_kTopObjects, m_kTopObjects.m_uiSize, object); }
int NiStream::GetObjectCount() { return static_cast<int>(m_kTopObjects.m_uiSize); }
NiObject* NiStream::GetRootObject(unsigned index) const
{
    return index < m_kTopObjects.m_uiSize ? m_kTopObjects.m_pBase[index].m_pObject : nullptr;
}
bool NiStream::RegisterSaveObject(NiObject* object)
{
    if (!object)
        return false;
    if (!m_pkSaveLinks)
        m_pkSaveLinks = new NiStreamSaveLinks;
    auto& ids = m_pkSaveLinks->ids;
    const auto index = m_kObjects.m_uiSize;
    auto [at, inserted] = ids.emplace(object, index);
    if (!inserted)
        return false;
    try {
        PutObject(m_kObjects, index, object);
    } catch (...) {
        ids.erase(at);
        throw;
    }
    return true;
}

void NiStream::RegisterObjects()
{
    for (unsigned i = 0; i < m_kTopObjects.m_uiSize; ++i)
        if (auto* root = GetRootObject(i))
            root->RegisterStreamables(*this);
}

unsigned NiStream::GetLinkIDFromObject(const NiObject* object) const
{
    if (!object || !m_pkSaveLinks)
        return kNullLink;
    const auto found = m_pkSaveLinks->ids.find(object);
    return found != m_pkSaveLinks->ids.end() ? found->second : kNullLink;
}

void NiStream::SaveLinkID(const NiObject* object)
{
    FnvStartup::WriteStreamValue(*this, GetLinkIDFromObject(object));
}

void NiStream::SaveTopLevelObjects()
{
    FnvStartup::WriteStreamValue(*this, m_kTopObjects.m_uiSize);
    for (unsigned i = 0; i < m_kTopObjects.m_uiSize; ++i)
        SaveLinkID(GetRootObject(i));
}

void NiStream::SaveCString(const char* value)
{
    const auto length = value ? std::strlen(value) : 0;
    if (length > 0x100000U)
        throw std::length_error("NIF string is too long");
    const auto width = static_cast<unsigned>(length);
    FnvStartup::WriteStreamValue(*this, width);
    FnvStartup::WriteStreamBytes(*this, value, width, 1);
}

void NiStream::SaveHeader()
{
    constexpr char identifier[] = "Gamebryo File Format, Version 20.2.0.7\n";
    m_pkOstr->SetEndianSwap(false);
    FnvStartup::WriteStreamBytes(*this, identifier, sizeof(identifier) - 1, 1);
    FnvStartup::WriteStreamValue(*this, kCurrentVersion);
    FnvStartup::WriteStreamValue(*this, static_cast<unsigned char>(m_bSaveLittleEndian));
    FnvStartup::WriteStreamValue(*this, kCurrentUserVersion);
    FnvStartup::WriteStreamValue(*this, m_kObjects.m_uiSize);
    FnvStartup::WriteStreamValue(*this, m_BSStreamHeader.uiVersion);
    auto writeInfo = [&](const char (&value)[64]) {
        const auto* end = std::find(value, value + sizeof(value), '\0');
        const auto length = static_cast<unsigned char>(end - value);
        const auto width = static_cast<unsigned char>(length < sizeof(value) ? length + 1 : length);
        FnvStartup::WriteStreamValue(*this, width);
        FnvStartup::WriteStreamBytes(*this, value, width, 1);
    };
    writeInfo(m_BSStreamHeader.pAuthor);
    writeInfo(m_BSStreamHeader.pProcessScript);
    writeInfo(m_BSStreamHeader.pExportScript);
    m_pkOstr->SetEndianSwap(!m_bSaveLittleEndian);
}

unsigned NiStream::PreSaveObjectSizeTable()
{
    const auto start = m_pkOstr->GetPosition();
    for (unsigned i = 0; i < m_kObjects.m_uiSize; ++i)
        FnvStartup::WriteStreamValue(*this, 0U);
    return start;
}

bool NiStream::SaveObjectSizeTable(unsigned start)
{
    const auto end = m_pkOstr->GetPosition();
    if (start > end || end - start > static_cast<unsigned>((std::numeric_limits<int>::max)()))
        return false;
    m_pkOstr->Seek(-static_cast<int>(end - start));
    if (m_pkOstr->GetPosition() != start)
        return false;
    for (unsigned i = 0; i < m_kObjectSizes.m_uiSize; ++i)
        FnvStartup::WriteStreamValue(*this, m_kObjectSizes.m_pBase[i]);
    const auto written = m_pkOstr->GetPosition();
    if (written > end)
        return false;
    m_pkOstr->Seek(static_cast<int>(end - written));
    return m_pkOstr->GetPosition() == end;
}

bool NiStream::SaveStream()
{
    if (!m_pkOstr)
        return Error(*this, 1, "Cannot open NIF output.");
    ResetStreamState();
    ClearFixedStrings();
    ReplaceArray(m_kObjectSizes, 0);
    struct Finish {
        NiStream& stream;
        ~Finish() {
            stream.ResetStreamState();
            stream.ClearFixedStrings();
            ReplaceArray(stream.m_kObjectSizes, 0);
        }
    } finish{*this};
    try {
        m_uiLastError = 0;
        m_acLastErrorMessage[0] = '\0';
        m_uiNifFileVersion = kCurrentVersion;
        m_uiNifFileUserDefinedVersion = kCurrentUserVersion;
        RegisterObjects();
        std::unordered_map<std::string, unsigned short> typeIndices;
        std::vector<std::string> names;
        std::vector<unsigned short> indices;
        for (unsigned i = 0; i < m_kObjects.m_uiSize; ++i) {
            auto* object = m_kObjects.m_pBase[i].m_pObject;
            if (object->GetGroup())
                return Error(*this, 2, "Saving grouped NIF geometry is not ported.");
            auto* typed = object->GetStreamableRTTI();
            if (!typed || !typed->m_pcName || std::strlen(typed->m_pcName) >= 256)
                return Error(*this, 2, "Invalid NIF type for save.");
            auto [at, inserted] = typeIndices.emplace(typed->m_pcName, static_cast<unsigned short>(names.size()));
            if (inserted) {
                if (names.size() == 0x8000)
                    return Error(*this, 2, "Too many NIF classes for save.");
                names.emplace_back(typed->m_pcName);
            }
            const auto flag = object->StreamCanSkip() ? 0x8000U : 0;
            indices.push_back(static_cast<unsigned short>(at->second | flag));
        }
        SaveHeader();
        FnvStartup::WriteStreamValue(*this, static_cast<unsigned short>(names.size()));
        for (const auto& name : names)
            SaveCString(name.c_str());
        for (auto index : indices)
            FnvStartup::WriteStreamValue(*this, index);
        const auto table = PreSaveObjectSizeTable();
        FnvStartup::WriteStreamValue(*this, m_kFixedStrings.m_uiSize);
        unsigned maxLength = 0;
        for (unsigned i = 0; i < m_kFixedStrings.m_uiSize; ++i) {
            auto* handle = m_kFixedStrings.m_pBase[i].m_kHandle;
            if (handle)
                maxLength = (std::max)(maxLength, static_cast<unsigned>(std::strlen(handle)));
        }
        FnvStartup::WriteStreamValue(*this, maxLength);
        for (unsigned i = 0; i < m_kFixedStrings.m_uiSize; ++i)
            SaveCString(m_kFixedStrings.m_pBase[i].m_kHandle);
        FnvStartup::WriteStreamValue(*this, 0U); // no object groups for the supported save path
        ReplaceArray(m_kObjectSizes, m_kObjects.m_uiSize);
        for (unsigned i = 0; i < m_kObjects.m_uiSize; ++i) {
            const auto start = m_pkOstr->GetPosition();
            m_kObjects.m_pBase[i].m_pObject->SaveBinary(*this);
            m_kObjectSizes.m_pBase[i] = m_pkOstr->GetPosition() - start;
        }
        m_kObjectSizes.m_uiSize = m_kObjectSizes.m_uiESize = m_kObjects.m_uiSize;
        SaveTopLevelObjects();
        return SaveObjectSizeTable(table) || Error(*this, 2, "Cannot update the NIF block size table.");
    } catch (const std::exception& exception) {
        return Error(*this, 2, exception.what());
    }
}

bool NiStream::Save(NiBinaryStream* output)
{
    if (!output || !output->m_pfnWrite || m_pkOstr)
        return Error(*this, 1, "Cannot open NIF output.");
    m_pkOstr = output;
    struct ResetOutput { NiBinaryStream*& output; ~ResetOutput() { output = nullptr; } } reset{m_pkOstr};
    return SaveStream();
}

bool NiStream::Save(NiFile* output) { return Save(static_cast<NiBinaryStream*>(output)); }

bool NiStream::Save(const char* name)
{
    if (!name || !*name || std::strlen(name) >= sizeof(m_acFileName))
        return Error(*this, 1, "Invalid NIF filename.");
    SetStreamPath(name);
    std::memcpy(m_acFileName, m_acFilePath, std::strlen(m_acFilePath) + 1);
    std::unique_ptr<NiFile> file(NiFile::GetFile(m_acFileName, NiFile::WRITE_ONLY, 0x8000));
    return Save(file.get());
}

bool NiStream::Save(char*& buffer, int& size)
{
    buffer = nullptr;
    size = 0;
    BufferOutput output;
    if (!Save(&output))
        return false;
    auto* copy = static_cast<char*>(FnvMemory::Allocate(output.bytes.size()));
    if (!copy)
        return Error(*this, 2, "Cannot allocate NIF output.");
    std::memcpy(copy, output.bytes.data(), output.bytes.size());
    buffer = copy;
    size = static_cast<int>(output.bytes.size());
    return true;
}
