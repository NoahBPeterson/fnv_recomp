#include "fnv_native_nistream.h"

#include "NiBinaryStream.h"
#include "NiStream.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <mutex>
#include <utility>

// Only this search-path flag is shared with the original callers. The maps
// at the neighboring x86 addresses are not valid native objects.
bool DAT_011f4780 = true;
// Zero-initialized policy byte read by NiBinaryStream_GetEndianMatchHint.
unsigned char DAT_011f607c = 0;

namespace {

struct Registry {
    std::mutex mutex;
    std::map<std::string, FnvNif::Factory, std::less<>> factories;
    std::vector<FnvNif::PostProcess> post;
};

Registry& RegistryInstance()
{
    static Registry registry;
    return registry;
}

bool Fail(FnvNif::Error& error, unsigned code, std::string message)
{
    error = {code, std::move(message)};
    return false;
}

constexpr unsigned kOptionalTypesVersion = 0x14020005;

unsigned TypeIndex(std::uint16_t reference, unsigned version)
{
    return version >= kOptionalTypesVersion ? reference & 0x7fffU : reference;
}

}

void NiStream__SDMInit()
{
    RegistryInstance();
    DAT_011f4780 = true;
}

void NiStream__SDMShutdown()
{
    auto& registry = RegistryInstance();
    std::lock_guard<std::mutex> lock(registry.mutex);
    registry.factories.clear();
    registry.post.clear();
}

int NiStream::RegisterObjectLoader(const char* name, FnvNif::Factory factory)
{
    if (!name || !*name || !factory)
        return 1;
    auto& registry = RegistryInstance();
    std::lock_guard<std::mutex> lock(registry.mutex);
    registry.factories.insert_or_assign(name, factory);
    return 0;
}

void NiStream::UnregisterObjectLoader(const char* name)
{
    if (!name)
        return;
    auto& registry = RegistryInstance();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto found = registry.factories.find(name);
    if (found != registry.factories.end())
        registry.factories.erase(found);
}

void NiStream_UnregisterLoader(const char* name)
{
    NiStream::UnregisterObjectLoader(name);
}

void NiStream::RegisterPostProcess(FnvNif::PostProcess callback)
{
    if (!callback)
        return;
    auto& registry = RegistryInstance();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto freeSlot = std::find(registry.post.begin(), registry.post.end(), nullptr);
    if (freeSlot != registry.post.end())
        *freeSlot = callback;
    else
        registry.post.push_back(callback);
}

void NiStream::RemovePostProcess(FnvNif::PostProcess callback)
{
    if (!callback)
        return;
    auto& registry = RegistryInstance();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto found = std::find(registry.post.begin(), registry.post.end(), callback);
    if (found != registry.post.end())
        *found = nullptr;
}

namespace FnvNif {

Factory FindFactory(const char* name)
{
    if (!name)
        return nullptr;
    auto& registry = RegistryInstance();
    std::lock_guard<std::mutex> lock(registry.mutex);
    auto found = registry.factories.find(name);
    return found == registry.factories.end() ? nullptr : found->second;
}

void RunPostProcess(NiStream& stream, NiObject* root)
{
    if (!root)
        return;
    std::vector<PostProcess> callbacks;
    {
        auto& registry = RegistryInstance();
        std::lock_guard<std::mutex> lock(registry.mutex);
        callbacks = registry.post;
    }
    for (auto callback : callbacks)
        if (callback)
            callback(stream, root);
}

bool ReadBytes(NiBinaryStream& input, void* data, unsigned size, unsigned componentSize)
{
    if (!size)
        return true;
    if (!input.m_pfnRead)
        return false;
    auto got = input.m_pfnRead(&input, data, size, &componentSize, 1);
    input.m_uiAbsoluteCurrentPos += got;
    return got == size;
}

bool ReadHeader(NiBinaryStream& input, bool requireMatchingEndian, Header& header, BSStreamHeader& bethesda, Error& error)
{
    Header parsed;
    BSStreamHeader metadata{};
    input.SetEndianSwap(false);
    char line[128]{};
    unsigned length = 0;
    char byte = 0;
    while (length + 1 < sizeof(line)) {
        if (!ReadBytes(input, &byte, 1, 1) || byte == '\n')
            break;
        line[length++] = byte;
    }
    if (byte != '\n' || !std::strstr(line, "File Format"))
        return Fail(error, 2, "Not a NIF file.");
    auto readUnsigned = [&](unsigned& value) { return ReadBytes(input, &value, sizeof(value), sizeof(value)); };
    if (!readUnsigned(parsed.version))
        return Fail(error, 2, "Truncated NIF version.");
    // Limits from the PC 1.4.0.525 image at 0x011A9B08, 0x011A9B0C and 0x011A9B10.
    if (parsed.version < 0x04020100)
        return Fail(error, 3, "NIF version is too old.");
    if (parsed.version > 0x14020007)
        return Fail(error, 4, "Unknown NIF version.");
    if (parsed.version >= 0x14000003) {
        unsigned char endian = 0;
        if (!ReadBytes(input, &endian, 1, 1) || endian > 1)
            return Fail(error, 2, "Invalid NIF endian flag.");
        parsed.littleEndian = endian == 1;
        if (!parsed.littleEndian && requireMatchingEndian)
            return Fail(error, 6, "Endian mismatch.");
    }
    if (parsed.version >= 0x0a000108 && !readUnsigned(parsed.userVersion))
        return Fail(error, 2, "Truncated NIF user version.");
    if (parsed.version == 0x0a000165)
        parsed.userVersion = 1;
    if (parsed.userVersion > 11)
        return Fail(error, 4, "Unknown NIF user defined version.");
    if (!readUnsigned(parsed.blocks) || parsed.blocks > 0x100000U)
        return Fail(error, 2, "Invalid NIF block count.");

    if (parsed.version > 0x0a000100 && (parsed.version <= 0x0a000108 || parsed.userVersion)) {
        if (parsed.version > 0x0a000101 && !readUnsigned(metadata.uiVersion))
            return Fail(error, 2, "Truncated Bethesda NIF version.");
        if (parsed.version == 0x0a000102)
            parsed.version = 0x0a000101;
        const auto readExportString = [&](char (&value)[64]) {
            unsigned char size = 0;
            char raw[255];
            if (!ReadBytes(input, &size, 1, 1) || !ReadBytes(input, raw, size, 1))
                return false;
            std::memcpy(value, raw, (std::min)(static_cast<unsigned>(size), 63U));
            return true;
        };
        if (!readExportString(metadata.pAuthor) || !readExportString(metadata.pProcessScript) ||
            !readExportString(metadata.pExportScript))
            return Fail(error, 2, "Truncated Bethesda NIF export metadata.");
        if (metadata.uiVersion < 0x15)
            return Fail(error, 3, "NIF BSversion is too old.");
    }
    input.SetEndianSwap(!parsed.littleEndian);
    header = parsed;
    bethesda = metadata;
    error = {};
    return true;
}

bool ReadTypeName(NiBinaryStream& input, char* name, unsigned capacity)
{
    std::uint32_t length = 0;
    if (!name || capacity < 2 || !ReadBytes(input, &length, sizeof(length), sizeof(length)) ||
        !length || length >= capacity || !ReadBytes(input, name, length, 1) || std::memchr(name, 0, length))
        return false;
    name[length] = '\0';
    return true;
}

bool ReadBlockSizes(NiBinaryStream& input, unsigned blocks, std::vector<unsigned>& sizes, Error& error)
{
    std::vector<unsigned> parsed;
    for (unsigned i = 0; i < blocks; ++i) {
        unsigned size = 0;
        if (!ReadBytes(input, &size, sizeof(size), sizeof(size)))
            return Fail(error, 2, "Truncated NIF block size table.");
        parsed.push_back(size);
    }
    sizes = std::move(parsed);
    error = {};
    return true;
}

bool ReadStringTable(NiBinaryStream& input, std::vector<std::string>& strings, Error& error)
{
    constexpr unsigned kMaxEntries = 0x100000;
    constexpr unsigned kMaxStringBytes = 0x100000;
    constexpr unsigned kMaxTableBytes = 0x4000000;
    const auto readUnsigned = [&](unsigned& value) { return ReadBytes(input, &value, sizeof(value), sizeof(value)); };
    unsigned count = 0;
    unsigned maxLength = 0;
    if (!readUnsigned(count) || !readUnsigned(maxLength) || count > kMaxEntries || maxLength > kMaxStringBytes)
        return Fail(error, 2, "Invalid or truncated NIF string table header.");
    std::vector<std::string> parsed;
    unsigned total = 0;
    for (unsigned i = 0; i < count; ++i) {
        unsigned length = 0;
        if (!readUnsigned(length) || length > maxLength || length > kMaxTableBytes - total)
            return Fail(error, 2, "NIF string exceeds the declared length or table budget.");
        std::string text(length, '\0');
        if (!ReadBytes(input, text.data(), length, 1) || std::memchr(text.data(), 0, length))
            return Fail(error, 2, "Invalid or truncated NIF string table entry.");
        total += length;
        parsed.push_back(std::move(text));
    }
    strings = std::move(parsed);
    error = {};
    return true;
}

bool ReadTypeTable(NiBinaryStream& input, unsigned blocks, unsigned version, TypeTable& table, Error& error)
{
    TypeTable parsed;
    std::uint16_t count = 0;
    if (!ReadBytes(input, &count, sizeof(count), sizeof(count)))
        return Fail(error, 2, "Truncated NIF type count.");
    if (version >= kOptionalTypesVersion && count > 0x8000)
        return Fail(error, 2, "NIF type count exceeds the index range.");
    for (unsigned i = 0; i < count; ++i) {
        char name[256];
        if (!ReadTypeName(input, name, sizeof(name)))
            return Fail(error, 2, "Invalid or truncated NIF type name.");
        parsed.names.emplace_back(name);
    }
    // Do not reserve untrusted block counts up front. Each entry has to be
    // present in the input and in range before it can grow the allocation.
    for (unsigned i = 0; i < blocks; ++i) {
        std::uint16_t reference = 0;
        if (!ReadBytes(input, &reference, sizeof(reference), sizeof(reference)))
            return Fail(error, 2, "Truncated NIF block type indices.");
        if (TypeIndex(reference, version) >= count)
            return Fail(error, 2, "NIF block type index is out of range.");
        parsed.references.push_back(reference);
    }
    table = std::move(parsed);
    error = {};
    return true;
}

bool ResolveTypes(const TypeTable& table, unsigned version, std::vector<Factory>& factories, Error& error)
{
    std::vector<Factory> byName;
    byName.reserve(table.names.size());
    {
        auto& registry = RegistryInstance();
        std::lock_guard<std::mutex> lock(registry.mutex);
        for (const auto& name : table.names) {
            if (version < 0x14010001 && name == "NiControllerManager")
                return Fail(error, 3, "Older files may not contain animation data. Reexport required.");
            const auto found = registry.factories.find(name);
            byName.push_back(name == "bhkConvexListShape" || found == registry.factories.end() ? nullptr : found->second);
        }
    }
    std::vector<Factory> resolved;
    resolved.reserve(table.references.size());
    for (const auto ref : table.references) {
        const auto i = TypeIndex(ref, version);
        if (i >= byName.size())
            return Fail(error, 2, "NIF block type index is out of range.");
        auto factory = byName[i];
        const bool optional = version >= kOptionalTypesVersion && (ref & 0x8000U);
        if (!factory && !optional)
            return Fail(error, 5, table.names[i] + ": cannot find create function.");
        resolved.push_back(factory);
    }
    factories = std::move(resolved);
    error = {};
    return true;
}

} // namespace FnvNif
