"""Route x64 shader startup and render-state callers through typed device services."""

import re
from x64_startup_objects import drop_functions

STATE_HEADER = '#include "fnv_dx9_render_state_bridge.h"\n'
PACKAGE_HEADER = '#include "fnv_shader_package_bridge.h"\n'
RENDERER = 'src/gamebryo2.2/corelibs/niconsolerenderer/'


def port_shader_tables(source, path):
    # The matching units model each element of the startup tables as an
    # independent global. Use one owner per array; flags index a byte.
    if path == 'src/staging/blk_00a80000_o2.cpp':
        start = source.index('extern unsigned char DAT_011f5fb4;')
        end = source.index('\n}', source.index('void __cdecl NiShaderConstantMapEntry_InitializeAttribTable()\n', start))
        source = source[:start] + source[end + 2:]
        start = source.index('extern unsigned short DAT_011f5f7c;')
        end = source.index('\n}', start)
        source = source[:start] + source[end + 2:]
        start = source.index('void __cdecl NiShaderConstantMapEntry_InitializeAttribTable();')
        end = source.index('\n}', source.index('void __cdecl NiShaderConstantMapEntry__SDMInit()', start))
        return source[:start] + source[end + 2:]
    if path.startswith(RENDERER):
        source = re.sub(r'\b(?:g_auiSCAttributeTypes|g_aiE89C70ConstantTypes)\b', 'DAT_011f5fc4', source)
        for address, element in [('5fc4', 'unsigned int'), ('5fb4', 'unsigned char'),
                                 ('5f90', 'unsigned int'), ('5f7c', 'unsigned short')]:
            name = 'DAT_011f' + address
            if name in source:
                source = re.sub(r'(?m)^extern (?:\"C\" )?(?:unsigned )?\w+ ' + name + r'\[\d*\];\n', '', source)
                source = 'extern ' + element + ' ' + name + '[256];\n' + source
    return source


def port_shader_attributes(source, path):
    if path == 'include/NiSCMExtraData.h':
        return '#include "fnv_shader_attributes.h"\n'
    if path == 'src/gamebryo2.2/corelibs/nimain/niscmextradata.cpp':
        # The native class lives alongside the other NiExtraData types.
        return '#include "NiSCMExtraData.h"\n#include "fnv_shader_tables.inl"\n'
    if path != RENDERER + 'nid3dshaderconstantmap.cpp':
        return source

    start = source.index('const void* __stdcall GetShaderConstantValue(')
    end = source.index('\n}', start)
    source = source[:start] + '''const void* __stdcall GetShaderConstantValue(NiShaderConstantMapEntry* entry, NiExtraData* extra)
{
    return entry ? FnvShader::AttributeValue(entry->m_uiFlags, extra) : nullptr;''' + source[end:]
    source = source.replace('    unsigned int count = entry->m_uiDataSize / entry->m_uiDataStride;',
                            '''    if (!entry || !entry->m_pvDataSource || !entry->m_uiDataStride)
        return nullptr;
    unsigned int count = entry->m_uiDataSize / entry->m_uiDataStride;''')
    source = source.replace('reinterpret_cast<const unsigned int*>(DAT_011f5fb4 + 16)', 'DAT_011f5fc4')
    source = re.sub(r'(?m)^extern (?:unsigned int|float) DAT_0126f(?:7b0|7b4|7cc|7e0)(?:\[\d*\])?;\n', '', source)
    start = source.index('struct TexCache\n')
    end = source.index('    unsigned int NiD3DShaderConstantMap_SetAttributeConstant(', start)
    source = source[:start] + '''struct TexConstantMap : NiShaderConstantMap
{
''' + source[end:]
    source = source.replace('TexCache* pkExtraData', 'NiSCMExtraData* pkExtraData')
    start = source.index('    if (!pkGeometry)', start)
    end = source.index('    int type = DAT_011f5fc4', start)
    # Never dereference a raw cached pointer before verifying that the
    # geometry still owns it: named data can be removed or replaced.
    source = source[:start] + '''    if (!pkGeometry || !pkEntry || !pkShaderProgram)
        return 1;
    NiExtraData* extra = pkGeometry->GetExtraData(pkEntry->m_kKey);
    if (pkExtraData) {
        const unsigned lane = static_cast<unsigned>(m_eProgramType);
        const auto reg = pkEntry->m_uiShaderRegister;
        auto* hit = pkExtraData->Find(reg, uiPass, lane, bGlobal);
        if (extra && !hit)
            pkExtraData->Add(reg, uiPass, lane, extra, bGlobal);
    }
    const void* data = extra ? GetShaderConstantValue(pkEntry, extra) : GetConstantData(pkEntry);
    if (!data)
        return extra ? 0x40 : 0x10;

''' + source[end:]
    source = source.replace('    void* GetExtraDataPtr(NiShaderConstantMapEntry* apEntry, NiExtraData* apExtra);\n', '')
    source = source.replace('    void* pData = GetExtraDataPtr(pkEntry, pExtraData);',
                            '''    const void* pData = GetShaderConstantValue(pkEntry, pExtraData);
    if (!pData || uiOperatorNum >= 2)
        return 0x40;''')
    # AttributeValue has already padded the three rows to float4.
    start = source.index('        g_afSCMatrixConstants[uiOperatorNum][0] = pf[0];')
    end = source.index('        g_afSCMatrixConstants[uiOperatorNum][12]', start)
    source = source[:start] + '''        for (unsigned i = 0; i < 12; ++i)
            g_afSCMatrixConstants[uiOperatorNum][i] = pf[i];
''' + source[end:]
    return '''#include "fnv_shader_attributes.h"
static thread_local unsigned DAT_0126f7b0, DAT_0126f7b4[4];
static thread_local float DAT_0126f7cc[4], DAT_0126f7e0[16];
''' + source


def port_shader_bindings(source, path):
    if path == RENDERER + 'nid3dshader_decls.h':
        source = source.replace('extern int DAT_0126f74c;', 'class NiD3DPass;\nextern NiD3DPass* DAT_0126f74c;')
        return source.replace('extern char* DAT_0126f750;', '')
    if path != RENDERER + 'nid3dshader.cpp':
        return source
    source = source.replace('return *(int*)(DAT_0126f74c + 0x5c) != 0;',
                            'return DAT_0126f74c && DAT_0126f74c->m_spVertexShader.m_pObject;')
    start = source.index('    char* oldString = DAT_0126f750;')
    end = source.index('    DAT_0126f738 =', start)
    source = source[:start] + '    ShaderCacheName = "__NDL_SCMData";\n' + source[end:]
    start = source.index('    char* old = DAT_0126f750;')
    end = source.index('\n}', start)
    source = source[:start] + '    ShaderCacheName = NiFixedString();' + source[end:]
    start = source.index('struct ShaderConstantBindingCounts\n')
    end = source.index('struct PassStub', start)
    source = source[:start] + source[end:]
    start = source.index('    if (apObject)', source.index('unsigned int __fastcall RenderPartitionedSkinGeometry('))
    end = source.index('    unsigned int result = ((NiD3DPass*)', start)
    source = source[:start] + '''    if (apObject) {
        if (auto* bindings = dynamic_cast<NiSCMExtraData*>(apObject->GetExtraData(ShaderCacheName)))
            bindings->Reset();
    }
''' + source[end:]
    start = source.index('struct ConstantEntry\n')
    end = source.index('\n}', source.index('extern "C" void __cdecl BindShaderConstants(', start)) + 2
    return '''#include "fnv_shader_attributes.h"
#include <memory>
#include "NiGeometry.h"
#include "NiShaderConstantMapEntry.h"
static NiFixedString ShaderCacheName;
''' + source[:start] + '#include "fnv_shader_bindings.inl"\n' + source[end:]


def port_shaders(source, path):
    source = port_shader_bindings(source, path)
    source = port_shader_tables(source, path)
    source = port_shader_attributes(source, path)
    if path == 'include/NiD3DShaderProgram.h':
        source = source.replace('class NiRTTI;', 'struct IDirect3DDevice9;\nclass NiRTTI;')
        source = source.replace('    virtual ~NiD3DShaderProgram();', '''    NiD3DShaderProgram(IDirect3DDevice9* device, ProgramType type) noexcept;
    NiD3DShaderProgram(const NiD3DShaderProgram&) = delete;
    NiD3DShaderProgram& operator=(const NiD3DShaderProgram&) = delete;
    IDirect3DDevice9* NativeDevice() const noexcept;
    void SetNativeDevice(IDirect3DDevice9*) noexcept;
    void CopyProgramCode(unsigned bytes, const void* code);

    virtual ~NiD3DShaderProgram();''')
        # The original only has one GetName slot (0x00cc0760).
        source = source.replace('    virtual char* GetVariableName(unsigned int);\n', '')
        source = source.replace('    unsigned int GetCodeSize() const;', '''    char* GetVariableName(unsigned int);
    unsigned int GetCodeSize() const;''')
        return source
    if path == 'include/NiD3DPixelShader.h':
        return source.replace('class NiD3DRenderer;', 'class NiD3DRenderer;\nstruct IDirect3DPixelShader9;').replace(
            '    NiD3DPixelShader(NiD3DRenderer* pkRenderer);', '''    explicit NiD3DPixelShader(IDirect3DDevice9*);
    IDirect3DPixelShader9* NativeShader() const noexcept;
    bool EnsureNativeShader();
    NiD3DPixelShader(NiD3DRenderer* pkRenderer);''')
    if path == 'include/NiD3DVertexShader.h':
        source = source.replace('class COMUnknownInterface;', 'class COMUnknownInterface;\nstruct IDirect3DVertexShader9;')
        source = source.replace('    NiD3DVertexShader(GraphicsRenderer* pkRenderer);', '''    explicit NiD3DVertexShader(IDirect3DDevice9*);
    IDirect3DVertexShader9* NativeShader() const noexcept;
    bool EnsureNativeShader();
    NiD3DVertexShader(GraphicsRenderer* pkRenderer);''')
        source = source.replace('    virtual void vf31();', '    virtual unsigned GetShaderUsage() const;')
        source = source.replace('    virtual int IsRecreated();',
            '    virtual IDirect3DVertexShader9* GetVertexShaderHandle() const;\n    int IsRecreated();')
        source = source.replace('    virtual void vf37();', '    virtual bool UsesSoftwareVP() const;')
        source = source.replace('    using NiD3DShaderProgram::GetRTTI;',
            '    bool SetShaderConstant(NiShaderConstantMapEntry*, void*, unsigned) override;\n'
            '    bool SetShaderConstantArray(NiShaderConstantMapEntry*, void*, unsigned, unsigned, unsigned short*) override;\n\n'
            '    using NiD3DShaderProgram::GetRTTI;')
        return source
    if path == 'src/nid3dvertexshader_h_unit.cpp':
        return '#include "fnv_native_dx9_programs.inl"\n'
    if path in ('src/staging/blk_00bc0000_o2.cpp', 'src/bsshader/shadowscenenode.cpp'):
        # Match the native NiStream tag before this unit emits the
        # NiObjectNET::RegisterStreamables vtable reference.
        return 'struct NiStream;\n' + source
    if path == 'src/gamebryo2.2/corelibs/nimain/nishaderfactory.cpp':
        return drop_functions(source, r'(?m)^const NiRTTI\* NiD3DShaderProgram::GetRTTI\(\) const\s*\{')
    if path == RENDERER + 'nid3dpixelshader.cpp':
        return drop_functions(source, r'(?m)^void (?:__thiscall )?NiD3DPixelShader::\w+\([^;\n]*\)\s*\{')
    if path == RENDERER + 'nid3dvertexshader.cpp':
        return drop_functions(source, r'(?m)^void NiD3DVertexShader::(?:UnloadShader|BuildVertexShader)\(\)\s*\{')
    if path == RENDERER + 'nid3dpixelshader_o2_noo1_nooy_variant.cpp':
        return drop_functions(source, r'(?m)^NiD3DPixelShader::~NiD3DPixelShader\(\)\s*\{')
    if path == RENDERER + 'nid3dshaderprogramcreatorasm.cpp':
        return drop_functions(source, r'(?m)^inline NiD3D(?:Vertex|Pixel)Shader::NiD3D(?:Vertex|Pixel)Shader'
            r'\([^;\n]*\)[^{;]*\{')
    if path == RENDERER + 'nid3dshaderprogramcreatorhlsl.cpp':
        source = drop_functions(source, r'(?m)^(?:void|void\*) (?:__thiscall )?NiD3DShaderProgram::'
            r'(?:SetShaderCode|SetShaderProfile|SetName|GetCode)\([^;\n]*\)\s*\{')
        return drop_functions(source, r'(?m)^void __thiscall NiD3DVertexShader::SetShaderUsage\([^;\n]*\)\s*\{')
    if path == 'src/bsshader/bsshadermanager.cpp':
        start = source.index('            DAT_011f9498 = new TextureLoaderInit(')
        stop = source.index('            InitShaders();', start)
        source = source[:start] + (
            '            FnvStartup::OpenStartupShaderPackage(ShaderBuffer_GetCurrentBufferType());\n' + source[stop:])
        start = source.index('                if (DAT_011f9498)')
        stop = source.index('\n            }', start)
        source = source[:start] + '                FnvStartup::CloseStartupShaderPackage();' + source[stop:]
        return ('#include "fnv_shader_package_lifecycle.h"\n' +
                source.replace('void* GetTextureSource();', 'int ShaderBuffer_GetCurrentBufferType();'))
    if path == 'src/bsshader/bsshader.cpp':
        source = source.replace('    ShaderBufferRecord* pprePackagedShader = 0;',
            '    const auto pprePackagedShader = FnvStartup::StartupPixelShaderCode(apCacheName);')
        source = source.replace('    ShaderBufferRecord* pCacheEntry = 0;',
            '    const auto pCacheEntry = FnvStartup::StartupVertexShaderCode(apCacheName);')
        source = re.sub(r'    if \(DAT_011f9498\)\n        \w+ = DAT_011f9498->Get\(apCacheName\);\n', '', source)
        source = source.replace('        pshaderbuffer = (unsigned int*)pprePackagedShader->pData;',
            '        pshaderbuffer = static_cast<unsigned int*>(const_cast<void*>(pprePackagedShader.data));\n'
            '        uiShaderSize = pprePackagedShader.bytes;')
        source = source.replace('        bytecode = ((CacheEntryView*)pCacheEntry)->data;',
            '        bytecode = static_cast<char*>(const_cast<void*>(pCacheEntry.data));\n'
            '        bytecodeSize = pCacheEntry.bytes;')
        source = source.replace('    GeometryRelatedType* pd3dShader;\n', '')
        start = source.index('            ShaderDevice_be1750* pdevice = *(ShaderDevice_be1750**)')
        stop = source.index('\n        }', start)
        source = source[:start] + ('            pshader = FnvStartup::BuildPixelProgram(apCacheName, apTarget,\n'
                                   '                {pshaderbuffer, uiShaderSize, pprePackagedShader.owner});' + source[stop:])
        source = re.sub(r'^    \w+(?:\*)? d3dShader(?: = 0)?;\n', '', source, flags=re.M)
        start = source.index('            VertexDevice* device = ((VertexRendererView*)g_pkRenderer)->GetDevice();')
        stop = source.index('\n        }', start)
        source = source[:start] + ('            result = FnvStartup::BuildVertexProgram(apCacheName, apTarget,\n'
                                   '                {bytecode, bytecodeSize, pCacheEntry.owner});' + source[stop:])
        # Bytecode size was only read if writing the loose cache succeeded.
        source = source.replace('            bytecode = (char*)pCompiledShader->GetBufferPointer();',
            '            bytecodeSize = pCompiledShader->GetBufferSize();\n'
            '            bytecode = (char*)pCompiledShader->GetBufferPointer();')
        source = source.replace('                pshaderbuffer = (unsigned int*)pCompiledCode->GetBufferPointer();',
            '                uiShaderSize = pCompiledCode->GetBufferSize();\n'
            '                pshaderbuffer = (unsigned int*)pCompiledCode->GetBufferPointer();')
        source = source.replace('                FileView* pFileView = (FileView*)pCacheFile;\n'
                                '                bytecodeSize = pFileView->methods->size(pFileView);',
                                '                bytecodeSize = pCacheFile->GetSize();')
        source = source.replace('    if (bfreeBuffer)\n        g_memoryManager.Deallocate(pshaderbuffer);',
            '    if (bfreeBuffer)\n        g_memoryManager.Deallocate(pshaderbuffer);\n'
            '    if (pCompiledCode)\n        pCompiledCode->Release();')
        source = source.replace('    if (owned)\n        g_memoryManager.Deallocate(bytecode);',
            '    if (owned)\n        g_memoryManager.Deallocate(bytecode);\n'
            '    if (pCompiledShader)\n        pCompiledShader->Release();')
        return PACKAGE_HEADER + source
    if path == 'src/bsshader/bsbatchrenderer.cpp':
        source = source.replace(
            'reinterpret_cast<FUN_00e879b0_holder*>(static_cast<NiDX9Renderer*>(DAT_011f9508)->pRenderState)\n'
            '        ->CallSlot68WithField(aiValue, 0);',
            'FnvStartup::SetCullMode(static_cast<NiDX9Renderer*>(DAT_011f9508)->pRenderState, aiValue);')
        source = source.replace('extern NiDX9Renderer* DAT_011f9508;\n', '')
        source = re.sub(
            r'reinterpret_cast<FUN_00b98540_Dev\*>\(DAT_011f9508->pRenderState\)->SetState\(([^;]+), 0, 0\);',
            r'FnvStartup::SetRenderState(static_cast<NiDX9Renderer*>(::DAT_011f9508)->pRenderState, \1);',
            source)
        return STATE_HEADER + source
    if path == 'src/bsshader/tileshader.cpp':
        start = source.index('        NiDX9RenderState* p = pR->pRenderState;')
        end = source.index('\n    }', start)
        return STATE_HEADER + source[:start] + (
            '        FnvStartup::SetRenderState(pR->pRenderState, 0xae, uiValue & 0xff);' + source[end:])
    if path == 'src/fallout/interface/interfacemanager_o2_variant.cpp':
        start = source.index('        RenderStateManager* manager = reinterpret_cast<RenderStateManager*>(')
        end = source.index('\n        break;', start)
        return STATE_HEADER + source[:start] + (
            '        FnvStartup::RestoreRenderState(static_cast<NiDX9Renderer*>(DAT_011f9508)->pRenderState, state);'
            + source[end:])
    if path == RENDERER + 'niconsolerenderer.cpp':
        return STATE_HEADER + source.replace('((ScaleSink*)self->pRenderState)->v62(bNonUnitScale);',
            'FnvStartup::SetNonUnitScale(self->pRenderState, bNonUnitScale);')
    if path == RENDERER + 'nid3dpass_decls.h':
        return STATE_HEADER + source.replace('extern "C" void* DAT_0126f714;',
                                             'extern "C" FnvStartup::DX9RenderState* DAT_0126f714;')
    if path == RENDERER + 'nid3dpass.cpp':
        start = source.index('    if (renderer)\n        DAT_0126f714')
        stop = source.index('\n}', start)
        return '#include "NiDX9Renderer.h"\n' + source[:start] + (
            '    DAT_0126f714 = renderer ? static_cast<NiDX9Renderer*>(renderer)->pRenderState : nullptr;' + source[stop:])
    return source
