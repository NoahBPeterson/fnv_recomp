#pragma once

#pragma pack(push, 8)
#include <d3d9.h>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#pragma pack(pop)

namespace FnvStartup {

class ShaderPackage {
public:
    enum class Status { Ready, Unreadable, Invalid };
    enum class Stage { Vertex, Pixel };

    struct Program {
        Stage stage;
        std::vector<DWORD> code;
    };

    Status Open(const char* path)
    {
        if (!path || !*path)
            return Status::Unreadable;
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file)
            return Status::Unreadable;
        const auto size = static_cast<std::streamoff>(file.tellg());
        if (size < 12 || size > static_cast<std::streamoff>(MaxBytes))
            return Status::Invalid;
        std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
        file.seekg(0, std::ios::beg);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), size))
            return Status::Unreadable;
        return Parse(bytes.data(), bytes.size());
    }

    Status Parse(const unsigned char* bytes, std::size_t size)
    {
        // PC 0x00b7fe40, ShaderBuffer::Load. Names occupy 256 bytes
        // even when shorter. All lengths are byte counts, not token counts.
        constexpr std::size_t headerBytes = 12, recordHeader = 260, minimumCodeBytes = 8;
        if (!bytes || size < headerBytes || size > MaxBytes || Read(bytes) != 100 ||
            Read(bytes + 8) != size - headerBytes)
            return Status::Invalid;
        const auto count = Read(bytes + 4);
        if (!count || count > (size - headerBytes) / (recordHeader + minimumCodeBytes))
            return Status::Invalid;
        std::unordered_map<std::string, Program> next;
        next.reserve(count);
        std::size_t offset = headerBytes;
        for (DWORD i = 0; i < count; ++i)
        {
            if (size - offset < recordHeader)
                return Status::Invalid;
            const auto* record = bytes + offset;
            const auto* endName = static_cast<const unsigned char*>(std::memchr(record, 0, 256));
            const auto byteCount = Read(record + 256);
            offset += recordHeader;
            if (!endName || endName == record || byteCount < minimumCodeBytes ||
                byteCount % sizeof(DWORD) || byteCount > size - offset)
                return Status::Invalid;
            std::string name(reinterpret_cast<const char*>(record), endName - record);
            const auto type = Read(bytes + offset) >> 16;
            if (type != 0xfffe && type != 0xffff)
                return Status::Invalid;
            Program program{type == 0xfffe ? Stage::Vertex : Stage::Pixel, {}};
            program.code.resize(byteCount / sizeof(DWORD));
            for (std::size_t j = 0; j < program.code.size(); ++j)
                program.code[j] = Read(bytes + offset + j * sizeof(DWORD));
            if (!IsProgram(program.code, program.stage))
                return Status::Invalid;
            // The retail comparator (0x00b7fce0) is case-insensitive.
            // NiTMapBase::SetAt replaces the previous case-equivalent record.
            next[CaseKey(std::move(name))] = std::move(program);
            offset += byteCount;
        }
        if (offset != size)
            return Status::Invalid;
        m_programs.swap(next);
        m_recordCount = count;
        return Status::Ready;
    }

    const Program* Find(const char* name, Stage stage) const
    {
        if (!name)
            return nullptr;
        const auto found = m_programs.find(CaseKey(name));
        return found == m_programs.end() || found->second.stage != stage ? nullptr : &found->second;
    }

    std::size_t Size() const noexcept { return m_programs.size(); }
    std::size_t RecordCount() const noexcept { return m_recordCount; }

    static bool IsProgram(const std::vector<DWORD>& code, Stage stage) noexcept
    {
        return IsProgram(code.data(), code.size(), stage);
    }

    static bool IsProgram(const DWORD* code, std::size_t count, Stage stage) noexcept
    {
        const auto type = stage == Stage::Vertex ? 0xfffeu : 0xffffu;
        return code && count >= 2 && (code[0] >> 16) == type && ValidInstructionBounds(code, count);
    }

    static std::string CaseKey(std::string name)
    {
        for (char& c : name)
            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c + ('a' - 'A'));
        return name;
    }

private:
    static constexpr std::size_t MaxBytes = 64u * 1024 * 1024;

    static DWORD Read(const unsigned char* p) noexcept
    {
        return DWORD(p[0]) | (DWORD(p[1]) << 8) | (DWORD(p[2]) << 16) | (DWORD(p[3]) << 24);
    }

    static bool ValidInstructionBounds(const DWORD* code, std::size_t count) noexcept
    {
        constexpr DWORD vs11 = D3DVS_VERSION(1, 1);
        const DWORD version = code[0];
        const auto major = D3DSHADER_VERSION_MAJOR(version);
        if (version != vs11 && major != 2 && major != 3)
            return false; // only the token formats present in the stock packages
        for (std::size_t i = 1; i < count;)
        {
            const DWORD token = code[i];
            if (token == D3DSIO_END)
                return i == count - 1;
            if (token & 0x80000000u)
                return false; // operand, not an instruction boundary
            const auto opcode = token & D3DSI_OPCODE_MASK;
            std::size_t operands;
            if (opcode == D3DSIO_COMMENT)
                operands = (token & D3DSI_COMMENTSIZE_MASK) >> D3DSI_COMMENTSIZE_SHIFT;
            else if (major >= 2)
                operands = (token & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
            else
            {
                // Shader model 1 has no instruction-length field. These
                // VS 1.1 opcodes cover the retail packages; reject others.
                switch (opcode)
                {
                case D3DSIO_NOP: operands = 0; break;
                case D3DSIO_MOV: case D3DSIO_RCP: case D3DSIO_RSQ: case D3DSIO_EXP: case D3DSIO_LOG:
                case D3DSIO_FRC: case D3DSIO_DCL: operands = 2; break;
                case D3DSIO_ADD: case D3DSIO_SUB: case D3DSIO_MUL: case D3DSIO_DP3: case D3DSIO_DP4:
                case D3DSIO_MIN: case D3DSIO_MAX: case D3DSIO_SLT: case D3DSIO_SGE: operands = 3; break;
                case D3DSIO_MAD: operands = 4; break;
                case D3DSIO_DEF: operands = 5; break;
                default: return false;
                }
            }
            if (operands >= count - i - 1)
                return false; // must leave at least the END token
            i += 1 + operands;
        }
        return false;
    }

    std::unordered_map<std::string, Program> m_programs;
    std::size_t m_recordCount = 0;
};

}
