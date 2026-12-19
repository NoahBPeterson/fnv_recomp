"""Port the NIF registry, stream and supported scene classes for native Windows."""

import re

from x64_startup_objects import drop_functions


NIMAIN = 'src/gamebryo2.2/corelibs/nimain/'
UNITS = {
    NIMAIN + 'nistream.cpp', NIMAIN + 'nimainsdm.cpp', NIMAIN + 'ninode.cpp',
    NIMAIN + 'nipersistentsrctexturerendererdata.cpp',
    NIMAIN + 'niextradata.cpp', NIMAIN + 'niintegerextradata.cpp', NIMAIN + 'nistringextradata.cpp',
    NIMAIN + 'nibooleanextradata.cpp', NIMAIN + 'nifloatextradata.cpp', NIMAIN + 'niobjectnet.cpp',
    NIMAIN + 'nisourcetexture.cpp',
    NIMAIN + 'nistream_h_unit.cpp', NIMAIN + 'nigeometrydata.cpp',
    NIMAIN + 'niavobject.cpp', NIMAIN + 'niavobject_inl_unit.cpp',
    NIMAIN + 'console/niavobject_console.cpp', NIMAIN + 'console/nitransform_h_unit.cpp',
    'src/bsshader/bsfadenode.cpp', 'src/bsshader/bsshadermanager.cpp',
    'src/bsaudio/bsaudiodefines_h_unit.cpp', 'src/bsmenu/tilerect_ob1_variant.cpp',
    'src/unmapped/debugtextparticlesystem.cpp', 'src/generated/global_object_initializers_o2.cpp',
    'src/gamebryo2.2/corelibs/niparticle/nimeshpsysdata.cpp',
    'src/fallout_shared/modelloader.cpp', 'src/fallout_shared/niformarray.cpp',
    'src/bsmain/bsstream_h_unit.cpp', 'src/bsmain/queuedfiles_o2_variant.cpp',
    'src/bsshader/distantlodshaderproperty.cpp',
    'src/staging/blk_00a40000_o2.cpp', 'src/staging/blk_00a40000_o2_noehsc_variant.cpp',
    'src/staging/blk_00a60000_o2.cpp', 'src/staging/blk_00c20000_od.cpp',
    'src/staging/blk_00c20000_od_ob1_variant.cpp',
}
# NiMain startup (00a89cc0) and shutdown (00a8a280). Manifest symbols
# g_*_arg0 name the same strings by the RTTI initializer that references
# them. None means no individual shutdown call in the original.
MAIN_LOADERS = (
    ('0109df08', 'BSPackedAdditionalGeometryData', 'g_011f4aac_arg0'),
    ('0109d378', 'NiAdditionalGeometryData', 'g_011f4a30_arg0'),
    ('0109f220', 'NiAlphaAccumulator', 'g_011f5f74_arg0'),
    ('0109b4e0', 'NiAlphaProperty', 'g_011f4408_arg0'),
    ('0109f210', 'NiAmbientLight', 'g_011f5f6c_arg0'),
    ('0109f1fc', 'NiCullingProperty', 'g_011f5d20_arg0'),
    ('0109f1e4', 'NiAutoNormalParticles', 'NiAutoNormalParticles'),
    ('0109f1c8', 'NiAutoNormalParticlesData', 'NiAutoNormalParticlesData'),
    ('0109dec4', 'NiBillboardNode', 'g_011f4aa0_arg0'),
    ('0109df58', 'NiBinaryExtraData', 'g_011f4ab8_arg0'),
    ('0109f1b4', 'NiBooleanExtraData', 'g_011f5f5c_arg0'),
    ('0109f1a8', 'NiBSPNode', 'g_011f5f54_arg0'),
    ('0109cd04', 'NiCamera', 'g_011f4a18_arg0'),
    ('0109f190', 'NiClusterAccumulator', 'NiClusterAccumulator'),
    ('0109b0f8', 'NiCollisionSwitch', 'NiCollisionSwitch'),
    ('0109ed6c', 'NiColorExtraData', 'g_011f5b68_arg0'),
    ('0109ca34', 'NiDefaultAVObjectPalette', 'g_011f4a04_arg0'),
    ('0109d890', 'NiDirectionalLight', 'g_011f4a68_arg0'),
    ('0109f17c', 'NiDitherProperty', 'g_011f5f48_arg0'),
    ('0109dab0', 'NiExtraData', 'g_011f4a80_arg0'),
    ('0109f168', 'NiFloatExtraData', 'g_011f5f40_arg0'),
    ('0109ecb0', 'NiFloatsExtraData', 'g_011f5b60_arg0'),
    ('0109f158', 'NiFogProperty', 'g_011f5f34_arg0'),
    ('0109f144', 'NiIntegerExtraData', 'g_011f5f2c_arg0'),
    ('0109f130', 'NiIntegersExtraData', 'g_011f5f24_arg0'),
    ('0109f124', 'NiLODNode', 'g_011f5f1c_arg0'),
    ('0109d64c', 'NiLines', 'g_011f4a48_arg0'),
    ('0109f118', 'NiLinesData', 'g_011f5b88_arg0'),
    ('0109d79c', 'NiMaterialProperty', 'g_011f4a5c_arg0'),
    ('0109b6b8', 'NiNode', 'g_011f4428_arg0'),
    ('0109f10c', 'NiPalette', 'g_011f5c08_arg0'),
    ('0109f0f8', 'NiParticleMeshes', 'g_011f5f14_arg0'),
    ('0109f0e0', 'NiParticleMeshesData', 'g_011f5f0c_arg0'),
    ('0109f0d4', 'NiParticles', 'g_011f5f64_arg0'),
    ('0109f0c4', 'NiParticlesData', 'g_011f5ef0_arg0'),
    ('0109f0a0', 'NiPersistentSrcTextureRendererData', 'DAT_0109f0a0'),
    ('0109dc94', 'NiPixelData', 'g_011f4a90_arg0'),
    ('0109de0c', 'NiPointLight', 'g_011f4a98_arg0'),
    ('0109f07c', 'NiRotatingParticles', 'NiRotatingParticles'),
    ('0109f064', 'NiRotatingParticlesData', 'NiRotatingParticlesData'),
    ('0109f054', 'NiScreenLODData', 'g_011f5ee8_arg0'),
    ('0109ea78', 'NiScreenElements', 'g_011f5b48_arg0'),
    ('0109ebd4', 'NiScreenElementsData', 'g_011f5b50_arg0'),
    ('0109f044', 'NiScreenTexture', 'g_011f5ee0_arg0'),
    ('0109e314', 'NiShadeProperty', 'g_011f5ae0_arg0'),
    ('0109e6a0', 'NiSkinData', 'g_011f5b24_arg0'),
    ('0109e6ec', 'NiSkinInstance', 'g_011f5b2c_arg0'),
    ('0109c808', 'BSDismemberSkinInstance', None),
    ('0109e560', 'NiSkinPartition', 'g_011f5b1c_arg0'),
    ('0109f030', 'NiSortAdjustNode', 'g_011f5ed8_arg0'),
    ('0109baa4', 'NiSourceTexture', 'g_011f444c_arg0'),
    ('0109bb6c', 'NiSourceCubeMap', None),
    ('0109f01c', 'NiSpecularProperty', 'g_011f5ecc_arg0'),
    ('0109f010', 'NiSpotLight', 'g_011f5ec4_arg0'),
    ('0109cb84', 'NiStencilProperty', 'g_011f4a0c_arg0'),
    ('0109d43c', 'NiStringExtraData', 'g_011f4a38_arg0'),
    ('0109effc', 'NiStringsExtraData', 'g_011f5ebc_arg0'),
    ('0109efec', 'NiSwitchNode', 'g_011f5eb4_arg0'),
    ('0109efd4', 'NiSwitchStringExtraData', 'g_011f5eac_arg0'),
    ('0109efc4', 'NiTextureEffect', 'g_011f5e94_arg0'),
    ('0109c7a0', 'NiTexturingProperty', 'g_011f49a4_arg0'),
    ('0109d548', 'NiTriShape', 'g_011f4a40_arg0'),
    ('0109e96c', 'BSSegmentedTriShape', None),
    ('0109db9c', 'NiTriShapeData', 'g_011f4a88_arg0'),
    ('0109e408', 'NiTriShapeDynamicData', 'g_011f5af4_arg0'),
    ('0109ce38', 'NiTriStrips', 'g_011f4a20_arg0'),
    ('0109d990', 'NiTriStripsData', 'g_011f4a70_arg0'),
    ('0109efac', 'NiTriStripsDynamicData', 'g_011f5e8c_arg0'),
    ('0109ef98', 'NiVectorExtraData', 'g_011f5e84_arg0'),
    ('0109b7dc', 'NiVertexColorProperty', 'g_011f4430_arg0'),
    ('0109ef30', 'NiVertWeightsExtraData', 'g_011f5b78_arg0'),
    ('0109ef84', 'NiScreenSpaceCamera', 'g_011f5e6c_arg0'),
    ('0109ef70', 'NiScreenGeometry', 'g_011f5e5c_arg0'),
    ('0109ef58', 'NiScreenGeometryData', 'g_011f5e54_arg0'),
    ('0109ef48', 'NiScreenPolygon', 'g_011f5e64_arg0'),
)

def port_main_loaders(source):
    registrations = re.findall(r'FUN_00a64900\(&DAT_(\w+), (\w+)\);', source)
    if [key for key, _ in registrations] != [key for key, _, _ in MAIN_LOADERS]:
        raise ValueError('Unexpected NiMain loader table')
    source = source.replace('extern char DAT_011f5b80;', 'static char DAT_011f5b80 = 0;', 1)
    source = source.replace('extern char DAT_011f5b80;\n', '')
    for (_, old), (key, name, release) in zip(registrations, MAIN_LOADERS):
        if release and release != name:
            reference = f'NiStream::UnregisterObjectLoader((char const*)&{release});'
            if reference not in source:
                raise ValueError('Unexpected NiMain shutdown key: ' + name)
            source = source.replace(reference, f'NiStream::UnregisterObjectLoader("{name}");')
            source = source.replace(f'extern char const* const {release};\n', '')
        if name.endswith('ExtraData') or name in ('NiNode', 'NiCollisionSwitch'):
            # Both NiNode and the legacy NiCollisionSwitch use 00a5f030.
            factory = 'NiNode_CreateObject' if name in ('NiNode', 'NiCollisionSwitch') else name + '_CreateObject'
            source = source.replace(f'void __cdecl {old}();\n', '')
            call = f'NiStream::RegisterObjectLoader("{name}", {factory});'
        else:
            # Keep unported factories visible to the linker; never reinterpret
            # a void-returning declaration as a native object factory.
            call = f'FUN_00a64900("{name}", {old});'
        source = source.replace(f'FUN_00a64900(&DAT_{key}, {old});', call)
        source = source.replace(f'extern const char DAT_{key};\n', '')
    return '#include "fnv_native_extradata.h"\nNiObject* NiNode_CreateObject();\n' + source


EXTRA_VIRTUALS = (
    '    const NiRTTI* GetRTTI() const override;\n'
    '    void LoadBinary(NiStream&) override;\n'
    '    void SaveBinary(NiStream&) override;\n'
    '    bool IsEqual(NiObject*) const override;\n'
    '    NiObject* MakeClone(CloningProcess&) override;\n'
)
NATIVE_EXTRA_SHELLS = {
    'nibinaryextradata.cpp': (
        r'void\* __cdecl NiBinaryExtraData_CreateObject\(\)',
        r'bool NiBinaryExtraData::IsEqual\([^\n]*\) const',
        r'NiExtraData\* NiBinaryExtraData::CreateClone_00a7f920\([^\n]*\)',
        r'void NiBinaryExtraData::(?:GetViewerStrings_00a7fa90|LoadBinary_00a7f9a0|SaveBinary_00a7fa20)\([^\n]*\)',
    ),
    'nicolorextradata.cpp': (r'unsigned int\* __cdecl NiColorExtraData_CreateObject\(\)',),
    'nifloatsextradata.cpp': (
        r'void\* __cdecl NiFloatsExtraData_CreateObject\(\)',
        r'void NiFloatsExtraData::LoadBinary\([^\n]*\)',
        r'NiFloatsExtraData\* NiFloatsExtraData::CreateNiFloatsExtraData\([^\n]*\)',
    ),
    # The misnamed 00c540a0 is BSFurnitureMarker's reader. It already has
    # a typed owner in fnv_native_bs_extra.inl, not the integer NIF array.
    'niintegersextradata.cpp': (r'void NiIntegersExtraData::LoadBinary\([^\n]*\)',),
    'niintegersextradata_o2_variant.cpp': (
        r'NiExtraData\* NiIntegersExtraData_CreateObject\(\)',
        r'void NiIntegersExtraData::GetViewerStrings\([^\n]*\)',
    ),
    'nistringsextradata.cpp': (
        r'void\* __cdecl NiStringsExtraData_CreateObject\(\)',
        r'void __thiscall NiStringsExtraData::(?:FreeStrings|CopyMembers)\([^\n]*\)',
        r'void NiStringsExtraData::LoadStringArray\([^\n]*\)',
        r'static __forceinline NiStringsExtraData\* InitializeStringsExtraData\([^\n]*\)',
        r'NiStringsExtraData\* NiStringsExtraData::CreateClone_00a94990\([^\n]*\)',
        r'bool NiStringsExtraData::IsEqual\([^\n]*\) const',
    ),
    'niswitchstringextradata.cpp': (r'void\* __cdecl NiSwitchStringExtraData_CreateObject\(\)',),
    'nivertweightsextradata.cpp': (r'void\* __cdecl CreateNiExtraData\(\)',),
    'niextradata.cpp': (
        r'void NiExtraData::(?:LoadBinary|LinkObject|SaveBinary)\(NiStream& kStream\)',
        r'NiExtraData::NiExtraData\(const NiFixedString& aName\)',
        r'__fastcall NiExtraData::NiExtraData\(\)',
        r'NiExtraData\* NiExtraData_CreateObject\(\)',
    ),
    'niintegerextradata.cpp': (
        r'void NiIntegerExtraData::LoadBinary\(NiStream& kStream\)',
        r'NiExtraData\* NiIntegerExtraData_CreateObject\(\)',
    ),
    'nibooleanextradata.cpp': (r'void\* __cdecl NiBooleanExtraData_CreateObject\(\)',),
    'nifloatextradata.cpp': (r'void\* __cdecl NiFloatExtraData_CreateObject\(\)',),
    'nistringextradata.cpp': (
        r'void\* __cdecl NiStringExtraData_CreateObject\(\)',
        r'void NiStringExtraData::SaveBinary_00a74200\(NiStream& stream\)',
        r'void __fastcall NiStringExtraData_LoadBinary\([^\n]*\)',
        r'bool __fastcall NiStringExtraData_RegisterStreamables\([^\n]*\)',
        r'unsigned char __fastcall NiStringExtraData_Equals\([^\n]*\)',
        r'NiStringExtraData\* __fastcall NiStringExtraData_Destroy\([^\n]*\)',
        r'void\* __fastcall NiStringExtraData_CreateCopy\([^\n]*\)',
        r'void __fastcall NiStringExtraData_GetViewerStrings\([^\n]*\)',
    ),
}
UNITS.update(NIMAIN + name for name in NATIVE_EXTRA_SHELLS)
UNITS.add('src/staging/blk_00a80000_o2.cpp')
BS_EXTRA_VARIANTS = {
    'src/staging/blk_00c40000_od.cpp',
    'src/staging/blk_00c40000_od_ob1_variant.cpp',
    'src/staging/blk_00c40000_od_ob1_variant_rtm_variant.cpp',
    'src/staging/blk_00c40000_od_ob1_variant_helpers_variant.cpp',
    'src/staging/blk_00c40000_od_ehs_ob1_noehsc_variant.cpp',
}
UNITS.update(BS_EXTRA_VARIANTS)

# Some VC9 reconstruction units emit their own inline copies of these
# functions. Rebuild their owners and the users of the shared inline header
# so the AMD64 scene object is the only provider.
SCENE_REFCOUNT = re.compile(
    r'(?m)^[ \t]*(?:__declspec\(\w+\)[ \t]+)?(?:inline[ \t]+|__forceinline[ \t]+)?'
    r'void[ \t]+(?:NiAVObject|NiNode|NiObjectNET)::(?:IncRefCount|DecRefCount)\(\)'
    r'(?:[ \t]+(?:throw\(\)|noexcept))?\s*\{'
)
TRANSFORM_DEFAULT = re.compile(
    r'(?m)^[ \t]*(?:inline[ \t]+|__forceinline[ \t]+)?NiTransform::NiTransform\(\)'
    r'(?:[ \t]*:[^{};\n]+)?\s*\{'
)


def uses_native_nistream(root, path):
    if path in UNITS:
        return True
    if not path.endswith('.cpp'):
        return False
    source = (root / path).read_text(encoding='latin1')
    return bool(SCENE_REFCOUNT.search(source) or TRANSFORM_DEFAULT.search(source)
                or '"NiObjectNET_inline.h"' in source)


def port_main_math(source, path):
    # 00a813c0 is called once by NiMain startup. Both tables have 512
    # float entries. Keep the single-precision accumulator and the original
    # scale factors from 011ab3fc (float) and 0109e268 (double).
    if path == NIMAIN + 'nimath.cpp':
        source = source.replace('namespace fnv_00a813c0 {', '').replace('}  // namespace fnv_00a813c0', '')
        source = source.replace('extern float g_fSinTable[512];', 'float DAT_011f52e0[512];')
        source = source.replace('extern float g_fCosTable[512];', 'float DAT_011f4ae0[512];')
        source = source.replace('extern float g_fTwoPi;', 'static constexpr float g_fTwoPi = 6.2831854820251465f;')
        source = source.replace('extern double g_fAngleStep;', 'static constexpr double g_fAngleStep = 1.0 / 512;')
        return source.replace('g_fSinTable', 'DAT_011f52e0').replace('g_fCosTable', 'DAT_011f4ae0')
    if path.endswith('/nipsyscylinderemitter.cpp'):
        source = source.replace('g_afSinTable', 'DAT_011f52e0').replace('g_afCosTable', 'DAT_011f4ae0')
    for name in ('DAT_011f52e0', 'DAT_011f4ae0'):
        if name in source:
            source, count = re.subn(r'(?m)^extern (?:"C" )?(?:const )?float ' + name + r'\[(?:512)?\];.*\n', '', source)
            if count:
                source = 'extern float ' + name + '[512];\n' + source
    return source


def port_nistream(source, path):
    source = port_main_math(source, path)
    if path == NIMAIN + 'niintegersextradata_o2_variant.cpp':
        # The vtable emitted here must see struct NiStream, like the native
        # stream definitions, not the stale class forward declaration.
        source = '#include "NiStream.h"\n' + source
    source = drop_functions(drop_functions(source, SCENE_REFCOUNT), TRANSFORM_DEFAULT)
    if path == 'include/BSStream.h':
        # Never access either pointer through the retail 32-bit integer aliases.
        start = source.index('    union')
        end = source.index('    BSStream();', start)
        return source[:start] + '''    struct ObjectReferences;
    ObjectReferences* m_pObjectNameMap;
    NiPointer<NiObject> m_spNodeReferences;

    void RegisterNamedObject(const char* name, NiObjectNET* object);
    NiObjectNET* FindNamedObject(const char* name) const;
    BSStream(const BSStream&) = delete;
    BSStream& operator=(const BSStream&) = delete;
''' + source[end:]
    if path == 'src/bsmain/bsstream.h':
        return '#pragma once\n#include "../../include/BSStream.h"\n'
    if path in ('src/bsmain/queuedfiles_o2_variant.cpp', 'src/bsshader/distantlodshaderproperty.cpp'):
        return drop_functions(source, r'(?m)^inline BSStream::BSStream\(\)\s*\{')
    if path == 'include/hkPackedNiTriStripsData.h':
        return source.replace('    static NiObject* __cdecl CreateObject();', '''    struct Triangle { unsigned short vertices[3], weld; };
    struct Point { float x, y, z; };
    struct Subpart { unsigned filter, vertexCount, material; };

    hkPackedNiTriStripsData() = default;
    hkPackedNiTriStripsData(const hkPackedNiTriStripsData&) = delete;
    hkPackedNiTriStripsData& operator=(const hkPackedNiTriStripsData&) = delete;
    ~hkPackedNiTriStripsData() override;
    static NiObject* CreateObject();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;

    unsigned TriangleCount() const { return m_triangleCount; }
    unsigned VertexCount() const { return m_vertexCount; }
    unsigned SubpartCount() const { return m_subpartCount; }
    const Triangle* Triangles() const { return m_triangles; }
    const Point* Vertices() const { return m_vertices; }
    const Subpart* Subparts() const { return m_subparts; }

private:
    unsigned m_triangleCount = 0;
    unsigned m_vertexCount = 0;
    unsigned short m_subpartCount = 0;
    Triangle* m_triangles = nullptr;
    Point* m_vertices = nullptr;
    Subpart* m_subparts = nullptr;''')
    if path == 'src/unmapped/debugtextparticlesystem.cpp':
        # The exact 0x00ca34c0 factory now lives in fnv_native_packed_collision.
        # Its x86 stand-in had no other callers or uses of the CA34C0 types.
        start = source.index('class CA34C0Object')
        end = source.index('// @fnv 0x00ca3550', start)
        source = source[:start] + source[end:]
        source = re.sub(r'(?m)^extern "C" void\* hkPackedNiTriStripsData_ms_RTTI;[^\n]*',
                        '#include "hkPackedNiTriStripsData.h"', source)
        return source.replace('return &hkPackedNiTriStripsData_ms_RTTI;',
                              'return const_cast<NiRTTI*>(&hkPackedNiTriStripsData::ms_RTTI);')
    if path == 'src/generated/global_object_initializers_o2.cpp':
        return re.sub(r'(?m)^GlobalObjectO2_00a7b610 hkPackedNiTriStripsData_ms_RTTI\([^\n]*\);\n', '', source)
    if path == 'include/original_global_object_initializers_o2.h':
        return re.sub(r'(?m)^extern GlobalObjectO2_00a7b610 hkPackedNiTriStripsData_ms_RTTI;[^\n]*\n', '', source)
    if path == 'src/bsmenu/tilerect_ob1_variant.cpp':
        # Tile::Extra inherits our NiExtraData stream slots. Give MSVC the
        # complete struct tag before it emits that vtable.
        return '#include "NiStream.h"\n' + source
    if path == NIMAIN + 'console/niavobject_console.cpp':
        return drop_functions(source, r'(?m)^void NiAVObject::UpdateWorldData\([^()]*\)\s*\{')
    if path == NIMAIN + 'console/nitransform.inl':
        return drop_functions(source, r'(?m)^void NiAVObject::UpdateWorldLoc\(\)\s*\{')
    if path == 'include/NiAVObject.h':
        return source.replace('    virtual ~NiAVObject();', '    virtual ~NiAVObject();\n'
                              '    bool RegisterStreamables(NiStream&) override;')
    if path == 'include/NiNode.h':
        return source.replace('#include "NiTObjectArray.h"', '#include "NiTObjectArray.h"\n\n'
            'template<> NiTArray<NiPointer<NiAVObject>, NiTNewInterface<NiPointer<NiAVObject>>>::NiTArray(\n'
            '    unsigned, unsigned);\n'
            'template<> NiTObjectArray<NiPointer<NiAVObject>>::NiTObjectArray(unsigned, unsigned);').replace(
                '    virtual ~NiNode();', '    virtual ~NiNode();\n'
                '    NiNode* IsSceneNode() const override;\n'
                '    bool RegisterStreamables(NiStream&) override;')
    if path == 'include/BSFadeNode.h':
        return source.replace('    ~BSFadeNode();', '    ~BSFadeNode() override;\n'
                              '    const NiRTTI* GetRTTI() const override;\n'
                              '    BSFadeNode* IsFadeNode() const override;')
    if path == 'include/NiExtraData.h':
        return source.replace('    __fastcall NiExtraData();', '    NiExtraData();').replace(
            '    virtual ~NiExtraData();', '    virtual ~NiExtraData();\n'
            '    const NiRTTI* GetRTTI() const override;\n'
            '    bool RegisterStreamables(NiStream&) override;\n'
            '    bool IsEqual(NiObject*) const override;')
    if path == 'include/NiBinaryExtraData.h':
        # The byte buffer is first (+0c on PC). Its size is a word, not
        # the competing 'data' pointer in the original layout union.
        source = source.replace('    virtual void LinkObject(NiStream& stream);',
                                '    const NiRTTI* GetRTTI() const override;')
        return source[:source.index('    union')] + '''    char* m_pData = nullptr;
    unsigned m_uiSize = 0;
};
'''
    if path == 'include/NiColorExtraData.h':
        return source.replace('    virtual void SaveBinary(NiStream& kStream);\n', EXTRA_VIRTUALS)
    if path == 'include/NiIntegersExtraData.h':
        return source.replace('    virtual void LoadBinary(NiStream& arStream);\n', EXTRA_VIRTUALS)
    if path == 'include/NiFloatsExtraData.h':
        return source.replace('    unsigned int m_uiSize;', '    unsigned int m_uiSize = 0;').replace(
            '    float* m_pfValue;', '    float* m_pfValue = nullptr;')
    if path == 'include/NiStringsExtraData.h':
        return source[:source.index('    union')] + '''    unsigned m_uiSize = 0;
    char** m_ppcValue = nullptr;
};
'''
    if path == 'include/NiBooleanExtraData.h':
        return source.replace('#pragma pack(push, 1)\n', '').replace('#pragma pack(pop)\n', '').replace(
            '    virtual ~NiBooleanExtraData();\n', '    virtual ~NiBooleanExtraData();\n' + EXTRA_VIRTUALS).replace(
            '    bool m_bValue;', '    bool m_bValue = false;')
    if path == 'include/NiFloatExtraData.h':
        return source.replace('  public:\n', '  public:\n' + EXTRA_VIRTUALS).replace('    float m_fValue;', '    float m_fValue = 0.0f;')
    if path == 'include/NiIntegerExtraData.h':
        return source.replace('    virtual void LoadBinary(NiStream& kStream);\n', EXTRA_VIRTUALS).replace(
            '    int m_iValue;', '    int m_iValue = 0;')
    if path == 'include/NiStringExtraData.h':
        return '''#pragma once
#include "NiExtraData.h"

class NiStringExtraData : public NiExtraData
{
public:
    ~NiStringExtraData() override;
''' + EXTRA_VIRTUALS + '''    bool RegisterStreamables(NiStream&) override;
    const NiFixedString& GetString();
    char BSXFlags_IsEqual(const char*);
    NiFixedString m_kString;
};
'''
    if path == 'include/BSXFlags.h':
        return source.replace('    BSXFlags();', '    const NiRTTI* GetRTTI() const override;\n'
                              '    NiObject* MakeClone(CloningProcess&) override;\n    BSXFlags();')
    if path in BS_EXTRA_VARIANTS:
        source = drop_functions(source, r'(?m)^bool NiStringExtraData::IsEqual\(NiObject\* other\) const\s*\{')
        source = drop_functions(source, r'(?m)^template <> __forceinline NiTObjectArray<NiPointer<NiAVObject> >::NiTObjectArray\([^\n]*\)\s*:[^{};]*\{')
        return drop_functions(source, r'(?m)^SpawnedObject_b9874\* BSXFlags_CreateObject\(\)\s*\{')
    if path == 'src/gamebryo2.2/corelibs/niparticle/nimeshpsysdata.cpp':
        return drop_functions(source, r'(?m)^template <>\ninline NiTObjectArray<NiPointer<NiAVObject> >::NiTObjectArray\([^{};]*\{')
    if path == NIMAIN + 'niobjectnet.cpp':
        for signature in (r'void NiObjectNET::(?:LoadBinary|LinkObject)\(NiStream& kStream\)',
                          r'bool NiObjectNET::SetExtraDataSize\(unsigned short usSize\)',
                          r'unsigned int NiNode::GetNumChildren\(\)'):
            source = drop_functions(source, r'(?m)^' + signature + r'\s*\{')
        return '#include "NiStream.h"\n' + source.replace('#include "fnv_native_niobjectnet.inl"\n', '')
    if path == NIMAIN + 'niavobject.cpp':
        return '#include "NiStream.h"\n' + source.replace('#include "fnv_native_avobject.inl"\n', '')
    if path == NIMAIN + 'niavobject.inl':
        return drop_functions(source, r'(?m)^void NiAVObject::EnsureWorldBound\(\)\s*\{')
    if path == NIMAIN + 'ninode.cpp':
        source = source.replace('#include "fnv_native_node.inl"\n', '')
        return '#include "NiStream.h"\n' + drop_functions(
            source, r'(?m)^NiAVObject\* NiNode::GetObjectByName\(const NiFixedString& kName\) const\s*\{')
    if path == 'src/bsshader/bsshadermanager.cpp':
        # The binary field must hold both tangent arrays before either is read.
        source = source.replace('    if (pExtraData)\n    {\n        unsigned count = static_cast<const NiGeometry*>(apGeom)->GetVertexCount();',
                                '    if (pExtraData && pExtraData->m_pData &&\n'
                                '        static_cast<const NiGeometry*>(apGeom)->GetVertexCount() <=\n'
                                '            pExtraData->m_uiSize / (2 * sizeof(TangentPoint3)))\n'
                                '    {\n        unsigned count = static_cast<const NiGeometry*>(apGeom)->GetVertexCount();')
        return source.replace('NiStream::RegisterObjectLoader(g_011f9140_arg0, BSFadeNode::CreateObject);',
                              'NiStream::RegisterObjectLoader("BSFadeNode", BSFadeNode::CreateObject);')
    if path == 'src/staging/blk_00a80000_o2.cpp':
        return drop_functions(source, r'(?m)^void\* __cdecl NiVectorExtraData_CreateObject\(\)\s*\{')
    if path == 'src/bsshader/bsfadenode.cpp':
        return drop_functions(source, r'(?m)^NiObject\* BSFadeNode::CreateObject\(\)\s*\{')
    if path.startswith(NIMAIN) and path[len(NIMAIN):] in NATIVE_EXTRA_SHELLS:
        for signature in NATIVE_EXTRA_SHELLS[path[len(NIMAIN):]]:
            source = drop_functions(source, r'(?m)^' + signature + r'\s*\{')
        return source
    if path == 'include/NiStream.h':
        source = source.replace('class NiObject;', 'class NiObject;\nstruct NiStreamSaveLinks;')
        source = re.sub(r'(?m)^    (NiTPointerMapStorage<const NiObject\*, unsigned int> m_kRegisterMap;).*$',
                        r'    union { \1 NiStreamSaveLinks* m_pkSaveLinks; };', source)
        return source.replace('void LoadRTTIString(unsigned int pcString);',
                              'bool LoadRTTIString(char* name, unsigned capacity);\n    bool LoadFixedStrings();\n'
                              '    void ClearFixedStrings();\n'
                              '    void ReadLinkArray();\n'
                              '    NiObject* GetRootObject(unsigned index) const;\n'
                              '    void WriteFixedString(const NiFixedString&);').replace(
            '    static void RegisterPostProcess(void(__cdecl* function)(NiStream&, NiObject*));',
            '    static void RegisterPostProcess(void(__cdecl* function)(NiStream&, NiObject*));\n'
            '    static void RemovePostProcess(void(__cdecl* function)(NiStream&, NiObject*));')
    if path == NIMAIN + 'nistream.cpp':
        # The actual ABI now lives in fnv_native_nistream_load.cpp. Neither
        # this x86 shell nor its independent map is safe to instantiate.
        signatures = (
            r'void NiStream::RegisterPostProcess\(NiStreamPostProcess function\)',
            r'__declspec\(noinline\) int NiStream::RegisterObjectLoader\([^\n]*\)',
            r'__declspec\(noinline\) void NiStream::LoadRTTIString\(unsigned int pcString\)',
            r'bool NiStream::LoadHeader\(\)',
            r'bool NiStream::LoadObjectSizeTable\(\)',
            r'bool NiStream::RegisterFixedString\(const NiFixedString& kString\)',
            r'void NiStream::ReadFixedString\(NiFixedString& kString\)',
            r'bool NiStream::Load\([^\n]*\)',
            r'bool NiStream::Save\([^\n]*\)',
            r'void NiStream::SetStreamPath\(const char\* path\)',
            r'bool NiStream::GetNextSearchPath\(char\* pcPath, unsigned int uiStringLen\)',
            r'void NiStream::ClearTopLevelObjects\(\)',
            r'void NiStream::ResetStreamState\(\)',
            r'void NiStream::LoadObjectGroups\(\)',
            r'void NiStream::LoadTopLevelObjects\(\)',
            r'void NiStream::SetLinkIDCount\(unsigned int uiLinks\)',
            r'NiObjectGroup\* NiStream::GetObjectGroup\(unsigned int groupID\)',
            r'__declspec\(noinline\) unsigned int NiStream::GetLinkID\(\)',
            r'void NiStream::ChangeObject\(NiObject\* pkNewObject\)',
            r'void NiStream::InsertObject\(NiObject\* pkObject\)',
            r'bool NiStream::RegisterSaveObject\(NiObject\* pkObject\)',
            r'void NiStream::RegisterObjects\(\)',
            r'void NiStream::SaveTopLevelObjects\(\)',
            r'void NiStream::SaveHeader\(\)',
            r'void NiStream::SaveCString\(const char\* pcString\)',
            r'unsigned int NiStream::PreSaveObjectSizeTable\(\)',
            r'bool NiStream::SaveObjectSizeTable\(unsigned int uiStartOffset\)',
            r'bool NiStreamLs::NiStream_LoadStream\(\)',
            r'bool FUN_00a66850_shell::NiStream_SaveStream\(\)',
            r'bool NiStream::LoadRTTIAndObjects\(\)',
            r'bool NiStream::LoadObject\(\)',
            r'__declspec\(noinline\) NiObject\* NiStream::GetLoadedObject\(\)',
            r'inline NiObject\* NiStream::GetLoadedObject\(unsigned int id\)',
            r'NiObject\* NiStream::DeserializeObject\(\)',
            r'void RemovePostProcess\(S_00a63540_PostProcess apPostProcess\)',
        )
        for signature in signatures:
            source = drop_functions(source, r'(?m)^' + signature + r'\s*\{')
        start = source.index('namespace fnv_00a660a0 {')
        end = source.index('}  // namespace fnv_00a660a0', start) + len('}  // namespace fnv_00a660a0')
        source = source[:start] + source[end:]
        source = drop_functions(source, r'(?m)^void\* InvokeNamedFunction\(const char\* name\)\s*\{')
        source = drop_functions(source, r'(?m)^void __cdecl NiStream_UnregisterLoader\(const char\* pcClassName\)\s*\{')
        # Don't pull the CRT headers after this VC9 unit's private CRT declarations.
        return '#include "fnv_native_nistream.h"\n' + source + '''
namespace fnv_00a634b0 {
void* InvokeNamedFunction(const char* name)
{
    auto factory = FnvNif::FindFactory(name);
    return factory ? factory() : nullptr;
}
}
namespace fnv_00a63520 {
void NiStream_UnregisterLoader(const char* name)
{
    NiStream::UnregisterObjectLoader(name);
}
}
'''
    if path == NIMAIN + 'nistream.inl':
        return '#include "NiStream.h"\n'  # SaveLinkID is in the native stream.
    if path == NIMAIN + 'nigeometrydata.cpp':
        return drop_functions(source, r'(?m)^inline void NiObjectGroup::DecRefCount\(\)\s*\{')
    if path == 'src/fallout_shared/modelloader.cpp':
        source = source.replace('#define Save Save_fnv_00c3a950\n', '')
        for declaration in (
            r'bool NiStream::Save\(const char\* apPath\)',
            r'bool NiStream::BSStream_Load\(const char\* apFileName, BSFile\* apFile\)',
            r'BSStream::~BSStream\(\)',
            r'void BSStream::DestroyObject\(\)',
            r'unsigned int BSStream::NiStream_GetObjectCount\(\)',
            r'NiNode\* BSStream::NiStream_GetObjectAt\(unsigned int i\)',
        ):
            source = drop_functions(source, r'(?m)^' + declaration + r'\s*\{')
        return source
    if path == 'src/fallout_shared/niformarray.cpp':
        # The old stream save accidentally instantiated this external
        # template as a side effect. Put the pointer-sized setter with its
        # actual caller, preserving the array's live-element accounting.
        return source + '''
template <>
void NiTLargeArray<TESForm*, NiTMallocInterface<TESForm*> >::SetAt(unsigned index, TESForm* const& value)
{
    if (index >= m_uiSize)
    {
        m_uiSize = index + 1;
        m_uiESize += value != nullptr;
    }
    else
    {
        m_uiESize += value != nullptr;
        m_uiESize -= m_pBase[index] != nullptr;
    }
    m_pBase[index] = value;
}
'''
    if path == 'src/staging/blk_00a60000_o2.cpp':
        return drop_functions(source, r'(?m)^void NiStream__SDMShutdown\(\)\s*\{')
    if path == 'src/staging/blk_00c20000_od_ob1_variant.cpp':
        source = drop_functions(source, r'(?m)^PFN_NiObjectLoader __cdecl BSStream_GetCreatorFunction\(const char\* apObjectName\)\s*\{')
        return source + '''
namespace FnvNif { PFN_NiObjectLoader FindFactory(const char*); }
PFN_NiObjectLoader BSStream_GetCreatorFunction(const char* name)
{
    return FnvNif::FindFactory(name);
}
'''
    if path == 'src/staging/blk_00c20000_od.cpp':
        source = source.replace('    char* copy3;\n', '').replace('    copy3 = 0;\n', '')
        source = source.replace("if (pathX[len4 - 1] != '\\\\')", "if (len4 && pathX[len4 - 1] != '\\\\')")
        return re.sub(r'(?m)^                if \(loader != 0\)\n                \{\n'
                      r'                    nVal = strlen\(key\);.*?\n                \}',
                      '                if (loader)\n                    NiStream::RegisterObjectLoader(key, loader);',
                      source, count=1, flags=re.DOTALL)
    if path == NIMAIN + 'nipersistentsrctexturerendererdata.cpp':
        return source.replace('    NiStream_UnregisterLoader("NiPersistentSrcTextureRendererData");',
                              '    NiStream::UnregisterObjectLoader("NiPersistentSrcTextureRendererData");')
    if path == NIMAIN + 'nimainsdm.cpp':
        return port_main_loaders(source)
    if path == 'src/staging/blk_00a40000_o2.cpp':
        return drop_functions(source, r'(?m)^NiObjectBase\* __cdecl NiNode_CreateObject\(\)\s*\{')
    if path == 'src/staging/blk_00a40000_o2_noehsc_variant.cpp':
        return source.replace('NiObjectBase* __cdecl NiNode_CreateObject();', 'NiObject* NiNode_CreateObject();')
    return source
