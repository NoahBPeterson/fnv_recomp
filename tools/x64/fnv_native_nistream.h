#pragma once

#include "fnv_bs_loaders.h"
#include <cstdint>
#include <string>
#include <vector>

class NiBinaryStream;
class NiFixedString;
class NiObject;
struct BSStreamHeader;
struct NiStream;

namespace FnvNif {

using Factory = NiObject* (*)();
using PostProcess = void (*)(NiStream&, NiObject*);

Factory FindFactory(const char* name);
void RunPostProcess(NiStream& stream, NiObject* root);
void AssignFixedString(NiFixedString& target, const NiFixedString& source);
// UINT_MAX when called outside a sized payload window.
unsigned RemainingBlockBytes(const NiStream& stream);

struct Error {
    unsigned code = 0;
    std::string message;
};

struct TypeTable {
    std::vector<std::string> names;
    std::vector<std::uint16_t> references;
};

struct Header {
    unsigned version = 0;
    unsigned userVersion = 0;
    unsigned blocks = 0;
    bool littleEndian = true;
};

bool ReadHeader(NiBinaryStream& input, bool requireMatchingEndian, Header& header, BSStreamHeader& bethesda, Error& error);
bool ReadBlockSizes(NiBinaryStream& input, unsigned blocks, std::vector<unsigned>& sizes, Error& error);
bool ReadStringTable(NiBinaryStream& input, std::vector<std::string>& strings, Error& error);
// Read only the names and 16-bit indices, the two tables before the block sizes.
bool ReadBytes(NiBinaryStream& input, void* data, unsigned size, unsigned componentSize);
bool ReadTypeName(NiBinaryStream& input, char* name, unsigned capacity);
bool ReadTypeTable(NiBinaryStream& input, unsigned blocks, unsigned version, TypeTable& table, Error& error);
// Validate every required factory before callers are allowed to create objects.
bool ResolveTypes(const TypeTable& table, unsigned version, std::vector<Factory>& factories, Error& error);

}
