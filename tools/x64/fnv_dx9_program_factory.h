#pragma once

#include "fnv_shader_package_bridge.h"

#pragma pack(push, 8)
#include <d3d9.h>
#include <wrl/client.h>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#pragma pack(pop)

class NiD3DPixelShader;
class NiD3DVertexShader;

namespace FnvStartup {

class ShaderPackage;

// Native device binding and program maps of 0x00e81940 / 0x00e93ad0.
// The maps retain the D3D programs, not the engine wrappers: different
// passes can keep their own declaration, constants, and software-VP flag.
class DX9ProgramFactory {
public:
    explicit DX9ProgramFactory(IDirect3DDevice9&);
    ~DX9ProgramFactory();
    DX9ProgramFactory(const DX9ProgramFactory&) = delete;
    DX9ProgramFactory& operator=(const DX9ProgramFactory&) = delete;

    bool OpenPackage(const char* path);
    void ClosePackage();
    ShaderCode Lookup(const char* name, bool vertex);
    NiD3DVertexShader* CreateVertex(const char* name, const char* profile, ShaderCode);
    NiD3DPixelShader* CreatePixel(const char* name, const char* profile, ShaderCode);

private:
    template<class Shader>
    struct Entry {
        std::vector<DWORD> code;
        Microsoft::WRL::ComPtr<Shader> shader;
    };
    template<class Shader, class Create>
    Microsoft::WRL::ComPtr<Shader> GetOrCreate(std::unordered_map<std::string, Entry<Shader>>&,
        const char*, ShaderCode, bool vertex, Create);

    Microsoft::WRL::ComPtr<IDirect3DDevice9> m_device;
    std::mutex m_lock;
    std::shared_ptr<const ShaderPackage> m_package; // protected by m_lock
    std::unordered_map<std::string, Entry<IDirect3DVertexShader9>> m_vertexPrograms;
    std::unordered_map<std::string, Entry<IDirect3DPixelShader9>> m_pixelPrograms;
};

}
