#pragma once

#include "NiRefObject.h"
#include "NiTFixedStringMap.h"

class NiGlobalConstantEntry;

class NiRenderer;
class RefCountedNamedObject;
class NiShader;
class NiShaderLibrary;

// pdb: class NiShaderFactory, size 0x24, bases: NiRefObject, 4 members
class NiShaderFactory : public NiRefObject
{
public:
    NiShaderFactory();
    ~NiShaderFactory() override;

    // 010A2164, slots 2-15. Keep the release methods distinct: overloaded
    // virtuals may be grouped in reverse order by the Win32 compiler.
    virtual NiShader* RetrieveShader(const char* name, unsigned implementation, bool reportNotFound);
    virtual NiShader* FindShader(const char* name, unsigned implementation);
    virtual bool ReleaseShader(NiShader* shader);
    virtual bool ReleaseShaderByName(const char* name, unsigned implementation);
    virtual void InsertShader(NiShader* shader, unsigned implementation);
    virtual void RemoveShader(const char* name, unsigned implementation);
    virtual void RemoveAllShaders();
    virtual bool IsDefaultShader(NiShader* shader);
    virtual void InsertLibrary(NiShaderLibrary* library);
    virtual NiShaderLibrary* FindLibrary(const char* name);
    virtual void RemoveLibrary(const char* name);
    virtual void RemoveAllLibraries();
    virtual NiShaderLibrary* GetFirstLibrary();
    virtual NiShaderLibrary* GetNextLibrary();

    // Slots 16-27 are all _purecall in the PC base table. Their concrete
    // counterparts in 010F0CC4 provide the renderer-specific operations.
    virtual unsigned GetPixelShaderMinor(unsigned version) = 0;
    virtual unsigned GetPixelShaderMajor(unsigned version) = 0;
    virtual unsigned MakePixelShaderVersion(unsigned major, unsigned minor) = 0;
    virtual unsigned GetVertexShaderMinor(unsigned version) = 0;
    virtual unsigned GetVertexShaderMajor(unsigned version) = 0;
    virtual unsigned MakeVertexShaderVersion(unsigned major, unsigned minor) = 0;
    virtual const char* GetPlatform() = 0;
    virtual const char* GetFirstProgramDirectory(void*& pos) = 0;
    virtual const char* GetNextProgramDirectory(void*& pos) = 0;
    virtual void AddProgramDirectory(const char* path) = 0;
    virtual void RemoveProgramDirectory(const char* path) = 0;
    virtual void RemoveAllProgramDirectories() = 0;

    static NiShaderFactory* __cdecl GetInstance();

    NiTFixedStringMap<NiGlobalConstantEntry*> m_kGlobalConstantMap; // src: XBOX_RETAIL_PDB +0x8 (old: m_kGlobalConstantEntryMap)
    bool (__cdecl* m_pfnClassCreate)(const char*, NiRenderer*, int, char**, bool, // src: XBOX_RETAIL_PDB +0x18 (old: m_pFindGlobalConstantEntry)
                                               RefCountedNamedObject**);
    unsigned int (__cdecl* m_pfnRunParser)(const char*, NiRenderer*, const char*, bool); // src: XBOX_RETAIL_PDB +0x1c (old: GlobalConstantEntryRegistry)
    unsigned int (__cdecl* m_pfnErrorCallback)(const char*, unsigned int, bool); // src: XBOX_RETAIL_PDB +0x20 (old: GlobalConstantMapContext)

protected:
    static NiShaderFactory* ms_pShaderFactory;
};
