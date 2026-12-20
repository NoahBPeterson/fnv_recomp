
// src/gamebryo2.2/corelibs/nimain/niviewerstrings.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/niviewerstrings.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.
#include "NiViewerStrings.h"
#include "NiExtraDataViewer.h"
#include "NiExtraData.h"
#include "NiFloatExtraData.h"
#include "NiFloatsExtraData.h"
#include "NiColor.h"
#include "NiColorA.h"
#include "NiAlphaProperty.h"
#include "NiShadeProperty.h"
#include "NiRTTI.h"
#include "fnv_startup_scene.h"
#include "fnv_native_viewer_strings.inl"

// PC viewer allocation sizes include the terminator, as in the scalar viewers.
// @fnv 0x00a696c0
char* NiColor::GetViewerString(const char* prefix) const
{
    return FormatViewerText(prefix, 0x22, "%s = (%5.3f,%5.3f,%5.3f)", r, g, b);
}

// @fnv 0x00a69720
char* NiColorA::GetViewerString(const char* prefix) const
{
    return FormatViewerText(prefix, 0x24, "%s = (%5.3f,%5.3f,%5.3f,%5.3f)", r, g, b, a);
}

// The PC's viewer chain is base-first. Use each class's own descriptor,
// not the dynamic type of the object being inspected.
// @fnv 0x00a5ca80
void NiObjectNET::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(FnvStartup::NiObjectNETRTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d5e0("m_kName", m_kName.m_kHandle));
}

// @fnv 0x00a5d850
void NiProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObjectNET::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// @fnv 0x00a81600
void NiShadeProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiProperty::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString("m_bSmooth", (m_uFlags & 1) != 0));
}

// @fnv 0x00a5cb90
char* GetAlphaBlendFuncName(const char* prefix, int mode)
{
    static const char* const names[] = {
        "ALPHA_ONE", "ALPHA_ZERO", "ALPHA_SRCCOLOR", "ALPHA_INVSRCCOLOR",
        "ALPHA_DESTCOLOR", "ALPHA_INVDESTCOLOR", "ALPHA_SRCALPHA", "ALPHA_INVSRCALPHA",
        "ALPHA_DESTALPHA", "ALPHA_INVDESTALPHA", "ALPHA_SRCALPHASAT"
    };
    const auto index = static_cast<unsigned>(mode);
    return FormatViewerText(prefix, 0x16, "%s = %s",
                            index < sizeof(names) / sizeof(*names) ? names[index] : "UNKNOWN!!!");
}

// @fnv 0x00a5cd00
char* FormatTestCondition(const char* prefix, int mode)
{
    static const char* const names[] = {
        "TEST_ALWAYS", "TEST_LESS", "TEST_EQUAL", "TEST_LESSEQUAL",
        "TEST_GREATER", "TEST_NOTEQUAL", "TEST_GREATEREQUAL", "TEST_NEVER"
    };
    const auto index = static_cast<unsigned>(mode);
    return FormatViewerText(prefix, 0x16, "%s = %s",
                            index < sizeof(names) / sizeof(*names) ? names[index] : "UNKNOWN!!!");
}

// @fnv 0x00a5d080
void NiAlphaProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiProperty::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString("m_bAlpha", (m_uFlags & 1) != 0));
    AppendViewerString(*strings, GetAlphaBlendFuncName("m_eSrcBlend", (m_uFlags >> 1) & 15));
    AppendViewerString(*strings, GetAlphaBlendFuncName("m_eDestBlend", (m_uFlags >> 5) & 15));
    AppendViewerString(*strings, NiGetViewerString("m_bAlphaTest", (m_uFlags & 0x200) != 0));
    AppendViewerString(*strings, FormatTestCondition("m_eTestMode", (m_uFlags >> 10) & 7));
    AppendViewerString(*strings, NiGetViewerString_00a7d410("m_ucTestRef", m_ucAlphaTestRef));
    AppendViewerString(*strings, NiGetViewerString("m_bNoSorter", (m_uFlags & 0x2000) != 0));
}

// @fnv 0x00a7d330
// src: COMMUNITY 0x00a7d330
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* NiViewerStrings_NiGetViewerString_Title(const char* pcText)
{
    return FormatViewerText(pcText, 9, "--- %s ---");
}

// @fnv 0x00a7d370
// src: XBOX_PDB 0x00a7d370
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* NiGetViewerString(const char* pcPrefix, bool bValue)
{
    return FormatViewerText(pcPrefix, 9, bValue ? "%s = true" : "%s = false");
}

// @fnv 0x00a7d3d0
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
void* __cdecl FormatStringAssignment(const char* pcPrefix, char cValue)
{
    return FormatViewerText(pcPrefix, 5, "%s = %c", cValue);
}

// @fnv 0x00a7d410
// src: XBOX_PDB 0x00a7d410
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, call graph, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* __cdecl NiGetViewerString_00a7d410(const char* pcPrefix, unsigned char ucValue)
{
    return FormatViewerText(pcPrefix, 7, "%s = %u", static_cast<unsigned>(ucValue));
}

// @fnv 0x00a7d450
// src: XBOX_PDB 0x00a7d450
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* __cdecl NiGetViewerString_00a7d450(const char* pcPrefix, short sValue)
{
    return FormatViewerText(pcPrefix, 10, "%s = %hd", sValue);
}

// @fnv 0x00a7d490
// src: XBOX_PDB 0x00a7d490
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* __cdecl NiGetViewerString_00a7d490(const char* pcPrefix, unsigned short usValue)
{
    return FormatViewerText(pcPrefix, 9, "%s = %hu", usValue);
}

// @fnv 0x00a7d4d0
// src: XBOX_PDB 0x00a7d4d0
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* __cdecl NiGetViewerString_00a7d4d0(const char* pcPrefix, int iValue)
{
    return FormatViewerText(pcPrefix, 15, "%s = %d", iValue);
}

// @fnv 0x00a7d510
// src: XBOX_PDB 0x00a7d510
// pdb: NiGetViewerString | NiViewerStrings.obj | debug, call graph, medium
// pdb params: pcPrefix, uiValue
// pdb locals: pcString, uiLen
char* __cdecl NiGetViewerString_00a7d510(const char* pcPrefix, unsigned int uiValue)
{
    return FormatViewerText(pcPrefix, 14, "%s = %u", uiValue);
}

// @fnv 0x00a7d550
// src: XBOX_PDB 0x00a7d550
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* __cdecl NiGetViewerString_00a7d550(const char* pcPrefix, float fValue)
{
    return FormatViewerText(pcPrefix, 20, "%s = %g", fValue);
}

// @fnv 0x00a7d5a0
// src: XBOX_PDB 0x00a7d5a0
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* __cdecl NiGetViewerString_00a7d5a0(const char* pcPrefix, void* pvValue)
{
    return FormatViewerText(pcPrefix, sizeof(void*) == 4 ? 16 : 20, "%s = %p", pvValue);
}

// @fnv 0x00a7d5e0
// src: XBOX_PDB 0x00a7d5e0
// pdb: NiGetViewerString | NiViewerStrings.obj | retail, string-set bridge, high
// pdb params: pcRttiName
// pdb locals: pcString, uiLen
char* NiGetViewerString_00a7d5e0(char const* pcPrefix, char const* pcValue)
{
    if (!pcValue)
        return FormatViewerText(pcPrefix, 8, "%s = NULL");
    const size_t length = std::strlen(pcValue);
    if (length > UINT_MAX - 4)
        return nullptr;
    return FormatViewerText(pcPrefix, length + 4, "%s = %s", pcValue);
}

// @fnv 0x00a7b580
void GetExtraDataViewerStrings(const NiExtraData& data, NiViewerStringsArray* strings)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("NiExtraData"));
    AppendViewerString(*strings, NiGetViewerString_00a7d5e0("m_pcName", data.m_kName.m_kHandle));
}

// @fnv 0x00a9a520
void NiFloatExtraData::GetViewerStrings(NiViewerStringsArray* strings)
{
    GetExtraDataViewerStrings(*this, strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("NiFloatExtraData"));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fValue", m_fValue));
}

// @fnv 0x00a89280
void NiFloatsExtraData::GetViewerStrings(NiViewerStringsArray* strings)
{
    GetExtraDataViewerStrings(*this, strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("NiFloatsExtraData"));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiSize", m_uiSize));
    for (unsigned i = 0; i < m_uiSize; ++i)
        AppendViewerString(*strings, NiGetViewerString_00a7d550("m_pfValue[i]", m_pfValue[i]));
}

// @fnv 0x00a92290
void GetVectorExtraDataViewerStrings(const NiExtraData& data, const float* values, NiViewerStringsArray* strings)
{
    GetExtraDataViewerStrings(data, strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("NiVectorExtraData"));
    auto* line = static_cast<char*>(_NiMalloc_00aa1070(0x37));
    if (line)
    {
        std::snprintf(line, 0x37, "Vector = (%5.3f,%5.3f,%5.3f,%5.3f)",
                      values[0], values[1], values[2], values[3]);
        AppendViewerString(*strings, line);
    }
}
