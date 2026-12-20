#pragma once

#include "NiShaderFactory.h"

class NiDX9Renderer;

// pdb: class NiD3DShaderFactory, size 0x100, bases: NiShaderFactory, 5 members
class NiD3DShaderFactory : public NiShaderFactory
{
public:
    NiD3DShaderFactory();
    ~NiD3DShaderFactory() override;
    NiShader* RetrieveShader(const char* name, unsigned implementation, bool reportNotFound) override;
    NiShader* FindShader(const char* name, unsigned implementation) override;
    bool ReleaseShader(NiShader* shader) override;
    bool ReleaseShaderByName(const char* name, unsigned implementation) override;
    void InsertShader(NiShader* shader, unsigned implementation) override;
    void RemoveShader(const char* name, unsigned implementation) override;
    void RemoveAllShaders() override;
    bool IsDefaultShader(NiShader* shader) override;
    void InsertLibrary(NiShaderLibrary* library) override;
    NiShaderLibrary* FindLibrary(const char* name) override;
    void RemoveLibrary(const char* name) override;
    void RemoveAllLibraries() override;
    NiShaderLibrary* GetFirstLibrary() override;
    NiShaderLibrary* GetNextLibrary() override;
    unsigned GetPixelShaderMinor(unsigned version) override;
    unsigned GetPixelShaderMajor(unsigned version) override;
    unsigned MakePixelShaderVersion(unsigned major, unsigned minor) override;
    unsigned GetVertexShaderMinor(unsigned version) override;
    unsigned GetVertexShaderMajor(unsigned version) override;
    unsigned MakeVertexShaderVersion(unsigned major, unsigned minor) override;
    const char* GetPlatform() override;
    const char* GetFirstProgramDirectory(void*& pos) override;
    const char* GetNextProgramDirectory(void*& pos) override;
    void AddProgramDirectory(const char* path) override;
    void RemoveProgramDirectory(const char* path) override;
    void RemoveAllProgramDirectories() override;
    virtual void SetRenderer(NiDX9Renderer* renderer);
    virtual void PurgeAllShaderRendererData();
    virtual void RestoreAllShaderRendererData();

    static NiD3DShaderFactory* GetShaderFactory();
    static NiD3DShaderFactory* ms_pkD3DFactory; // PC 0126FA0C
    void ShutdownPoint3();
    static void __cdecl _SDMInit();
    void UpdateShaderMaterialCache(void*);
    void NiDX9MaterialManager_UpdateToDevice(void*);

    NiDX9Renderer* m_pkRenderer; // src: XBOX_RETAIL_PDB +0x24 (old: m_pOwnerShader)
    void* m_pkShaderMap; // src: XBOX_RETAIL_PDB +0x28 (old: m_pShaderMapStorage)
    void* m_kLibraryIter; // src: XBOX_RETAIL_PDB +0x2c (old: m_pShaderLibraryIterator)
    void* m_pkLibraryMap; // src: XBOX_RETAIL_PDB +0x30 (old: m_pShaderLibraryStorage)
    unsigned char unk34[0x4C];
    alignas(void*) unsigned char m_kShaderMapLock[0x80]; // src: XBOX_RETAIL_PDB +0x80 (old: m_kShaderMap)
};
