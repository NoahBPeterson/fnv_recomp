#pragma once

#include "fnv_shader_package_lifecycle.h"

#pragma pack(push, 8)
#include <memory>
#pragma pack(pop)

class NiD3DVertexShader;
class NiD3DPixelShader;
struct IDirect3DDevice9;

namespace FnvStartup {
struct ShaderCode {
    const void* data = nullptr;
    unsigned bytes = 0;
    // A search result may outlive CloseStartupShaderPackage. Loose bytecode
    // instead stays owned by the synchronous caller until creation returns.
    std::shared_ptr<const void> owner;
    explicit operator bool() const noexcept { return data != nullptr; }
};
ShaderCode StartupVertexShaderCode(const char* name);
ShaderCode StartupPixelShaderCode(const char* name);
NiD3DVertexShader* BuildVertexProgram(const char* name, const char* profile, ShaderCode);
NiD3DPixelShader* BuildPixelProgram(const char* name, const char* profile, ShaderCode);
IDirect3DDevice9* ActiveProgramDevice() noexcept;
void FreeLegacyShaderCode(void*) noexcept;
}
