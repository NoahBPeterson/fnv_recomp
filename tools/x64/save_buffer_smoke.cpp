#include "fnv_x64.h"
#include "Actor.h"
#include "BGSSaveFormBuffer.h"
#include "BGSSaveLoadManager.h"
#include "MemoryManager.h"
#include "fnv_native_allocator.h"
#include "bgssaveloadfile_types_BGSSaveLoadFile.h"
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

// Record the writes below SaveLoadFile::Write; no disk or save-game access.
class BSFile
{
public:
    std::vector<char> bytes;
    int NiBinaryStream_Write(const char* data, unsigned int count)
    {
        bytes.insert(bytes.end(), data, data + count);
        return count;
    }
};
static BSFile sink;
SaveLoadFile::SaveLoadFile(const char*, bool, unsigned int)
    : pFile(&sink), m_uiBufferSize(0), m_uiFilePosition(0) {}

static BGSSaveLoadManager manager{};
BGSSaveLoadManager* DAT_011de134 = &manager;
static unsigned warnings;
void __cdecl SaveGameWarning(const char*, ...) { ++warnings; }
#include "writer.inl"

#define CHECK(test) do { if (!(test)) { std::printf("FAIL line %d: %s\n", __LINE__, #test); return 1; } } while (0)

int main()
{
    static_assert(sizeof(void*) == 4 && sizeof(BGSSaveGameBuffer) == 0x14 && sizeof(BGSSaveFormBuffer) == 0x24);
    static_assert(sizeof(BGSSaveFormBuffer::BGSSaveLoadFormHeader) == 9);
    static_assert(sizeof(SaveLoadFile) == 272);
    CHECK(FnvMemory::Initialize());
    char byte = 'x';
    {
        BGSSaveFormBuffer b;
        CHECK(!b.pBuffer && !b.iBufferSize && !b.iBufferPosition && !b.iDebugOverhead);
        CHECK(!b.GetForm() && !b.GetReference() && !b.GetActor());
        CHECK(!b.Header.changeFlags && !b.Header.formID[0] && !b.Header.formInfo && !b.Header.version);
        BGSSaveGameBuffer& base = b;
        b.SaveData(&byte, 1, 7);
        b.SaveData(&byte, 1u, 7);
        b.SaveData(&byte, static_cast<unsigned short>(1), static_cast<unsigned short>(7));
        b.FUN_00865e50(&byte, 1u, 7);
        base.SaveData(&byte, 1, 7);
        base.SaveData(&byte, 1u, 7u);
        base.WriteAtOffset(&byte, 1, 1);
        CHECK(b.iBufferSize == 65536 && b.iBufferPosition == 13 && b.iDebugOverhead == 6);
        CHECK(!std::memcmp(b.pBuffer, "x|x|x|x|x|x|x", 13));
        b.SaveData(nullptr, 0, 0);
        b.SaveData(&byte, -1, 0);
        CHECK(b.iBufferPosition == 14 && b.iDebugOverhead == 7 && b.pBuffer[13] == '|');
    }
    struct Case { unsigned value, width, encoded; };
    const Case cases[] = {
        {0, 1, 0}, {63, 1, 0xfc}, {64, 2, 0x101}, {16383, 2, 0xfffd},
        {16384, 4, 0x10002}, {0x3fffffff, 4, 0xfffffffe}
    };
    for (const auto& c : cases)
    {
        BGSSaveFormBuffer b;
        b.SaveData(&byte, 1, 0);
        const unsigned mark = b.StartVariableSizedValue();
        CHECK(mark == 2 && !std::memcmp(b.pBuffer, "x|#|", 4));
        b.SaveData(&byte, 1, 0);
        b.SaveVariableSizedValue_00865ff0(c.value, mark);
        CHECK(b.iBufferPosition == 5 + c.width && b.iDebugOverhead == 3);
        CHECK(!std::memcmp(b.pBuffer, "x|", 2));
        CHECK(!std::memcmp(b.pBuffer + mark, &c.encoded, c.width));
        CHECK(!std::memcmp(b.pBuffer + mark + c.width, "|x|", 3));
        BGSSaveFormBuffer direct;
        direct.SaveVariableSizedValue(c.value);
        CHECK(direct.iBufferPosition == c.width + 1 && direct.iDebugOverhead == 1);
        CHECK(!std::memcmp(direct.pBuffer, b.pBuffer + mark, c.width + 1));
    }
    {
        BGSSaveFormBuffer b;
        const unsigned mark = b.GetPos();
        b.SetChunk(0x40000000, mark);
        b.SaveVariableSizedValue(0x40000000);
        CHECK(warnings == 2 && b.iBufferPosition == 2 && !std::memcmp(b.pBuffer, "#|", 2));
    }
    static unsigned char payload[65533];
    for (unsigned i = 0; i < sizeof(payload); ++i)
        payload[i] = static_cast<unsigned char>(i);
    for (int simulated = 0; simulated < 2; ++simulated)
    {
        manager.bSimulatedMode = simulated != 0;
        BGSSaveFormBuffer b;
        const unsigned mark = b.GetPos();
        b.SaveData(payload, static_cast<unsigned int>(sizeof(payload)), 0);
        CHECK(mark == 0 && b.iBufferPosition == 65536 && b.iBufferSize == 65536);
        b.SetChunk(16384, mark);
        CHECK(b.iBufferPosition == 65539 && b.iBufferSize == 131072 && b.iDebugOverhead == 2);
        if (simulated)
            CHECK(!b.pBuffer);
        else
        {
            CHECK(!std::memcmp(b.pBuffer, "\x02\x00\x01\x00|", 5));
            CHECK(!std::memcmp(b.pBuffer + 5, payload, sizeof(payload)));
            CHECK(b.pBuffer[65538] == '|');
        }
    }
    manager.bSimulatedMode = false;
    const unsigned lengths[] = {0, 1, 255, 256, 65535, 65536, 0x10203};
    for (const unsigned size : lengths)
    {
        const unsigned type = size < 256 ? 0 : size < 65536 ? 1 : 2;
        const unsigned bytes = 1u << type;
        std::vector<char> data(size, 'a');
        BGSSaveFormBuffer b;
        b.Header.formInfo = 0xed; // Replace both size bits, preserve type 0x2d.
        b.Header.version = 17;
        b.Header.changeFlags = 0x78563412;
        b.WriteAtOffset(data.data(), size, 1);
        CHECK(b.GetSize() == size && b.GetOverhead() == 9 + bytes);
        CHECK(b.GetHavokWorldObjectCountInSceneGraph_0084e3a0() == size);
        SaveLoadFile file(nullptr, true, 0);
        sink.bytes.clear();
        b.Save(&file);
        CHECK(sink.bytes.size() == size + 9 + bytes);
        CHECK(!std::memcmp(sink.bytes.data(), "\0\0\0\x12\x34\x56\x78", 7));
        CHECK(static_cast<unsigned char>(sink.bytes[7]) == (0x2d | (type << 6)));
        CHECK(sink.bytes[8] == 17 && !std::memcmp(sink.bytes.data() + 9, &size, bytes));
        CHECK(!size || !std::memcmp(sink.bytes.data() + 9 + bytes, data.data(), size));
        unsigned decoded = ~0u;
        CHECK(ReadValueBySizeType(sink.bytes.data() + 9, &decoded, type) == bytes && decoded == size);
        unsigned char packed[5] = {0, 0, 0, 0, 0};
        packed[bytes] = 0xea;
        WriteTypedValue(packed, size, type);
        CHECK(!std::memcmp(packed, &size, bytes) && packed[bytes] == 0xea);
        sink.bytes.clear();
        b.FUN_00865c40(&file);
        CHECK(sink.bytes.size() == 4 + size && !std::memcmp(sink.bytes.data(), &size, 4));
        CHECK(!size || !std::memcmp(sink.bytes.data() + 4, data.data(), size));
        sink.bytes.clear();
        manager.bSimulatedMode = true;
        b.Save(&file);
        CHECK(sink.bytes.empty() && file.m_uiFilePosition == 9 + bytes + size);
        CHECK(file.m_uiBufferSize == file.m_uiFilePosition);
        file.m_uiFilePosition = 0;
        CHECK(file.Write(nullptr, 1) == 1 && file.m_uiBufferSize == 9 + bytes + size);
        manager.bSimulatedMode = false;
    }
    {
        // TESObjectREFR::SaveGame: reserve, measure, then patch a variable-size count.
        BGSSaveFormBuffer b;
        const unsigned mark = b.GetPos();
        const unsigned start = b.GetSize();
        b.WriteAtOffset(payload, 256, 1);
        b.SetChunk(b.GetSize() - start, mark);
        CHECK(b.GetSize() == 259 && b.GetOverhead() == 11);
        CHECK(!std::memcmp(b.pBuffer, "\x01\x04|", 3) && !std::memcmp(b.pBuffer + 3, payload, 256));
    }
    SaveLoadFile file(nullptr, true, 0);
    unsigned untouched = 42;
    WriteValueByType(&file, 100, 3);
    WriteTypedValue(&untouched, 100, 3);
    CHECK(!ReadValueBySizeType(nullptr, &untouched, 3) && untouched == 42 && sink.bytes.empty());
    std::puts("PASS Win32: writers, separators, backpatches, 64 KiB growth, form and game records, size-only pass");
    return 0;
}
