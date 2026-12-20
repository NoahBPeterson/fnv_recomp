
// src/gamebryo2.2/corelibs/nimain/nitribasedgeom_iso_variant.cpp - variant unit created 2026-11-01 by rtm_route.py: community reworks of src/gamebryo2.2/corelibs/nimain/nitribasedgeom.cpp that match byte for byte only
// with VC9 SP1 and /MT /O2 /GS /EHsc /Gy (unit lists /MT /O2 /GS /EHsc /Gy). Declarations copied from that unit's skeleton.

#include "../../../../include/NiStream.h"
#include "nitribasedgeom_decls.h"
#include "../../../../include/NiLines.h"
#include "../../../../include/NiTriBasedGeom.h"
#include "NiGeometryRTTI.h"
#include "NiViewerStrings.h"
#include "../../../../include/NiUpdateData.h"

// @fnv 0x00a74790
// src: COMMUNITY 0x00a74790
const NiRTTI* NiLines::GetRTTI() const
{
    return &NiGeometryTypes::NiLines;
}

// @fnv 0x00a89760
// 00a89790 is the compiler-generated scalar deleting destructor.
NiTriBasedGeom::~NiTriBasedGeom() = default;

struct FUN_00a59f90_holder
{
    void __thiscall FUN_00a59f90(NiUpdateData& UpdateData, unsigned int uFlags);
};
struct ParticleDownwardPassReceiver
{
    virtual void slot0();
    virtual void slot1();
    virtual void slot2();
    virtual void slot3();
    virtual void slot4();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual void slot8();
    virtual void slot9();
    virtual void slot10();
    virtual void slot11();
    virtual void slot12();
    virtual void slot13();
    virtual void slot14();
    virtual void slot15();
    virtual void slot16();
    virtual void slot17();
    virtual void slot18();
    virtual void slot19();
    virtual void slot20();
    virtual void slot21();
    virtual void slot22();
    virtual void slot23();
    virtual void slot24();
    virtual void slot25();
    virtual void slot26();
    virtual void slot27();
    virtual void slot28();
    virtual void slot29();
    virtual void slot30();
    virtual void slot31();
    virtual void slot32();
    virtual void slot33();
    virtual void slot34();
    virtual void slot35();
    virtual void slot36();
    virtual void slot37();
    virtual void slot38();
    virtual void slot39();
    virtual void slot40();
    virtual void slot41();
    virtual void slot42();
    virtual void slot43();
    virtual void slot44();
    virtual void slot45();
    virtual void dispatch(void* data);
    void __thiscall NiParticleSystem_UpdateDownwardPass(void* UpdateData, unsigned int uFlags);
};
// @fnv 0x00c1ad90
// src: XBOX_PDB 0x00c1ad90
// pdb: NiParticleSystem::UpdateDownwardPass | NiParticleSystem.obj | retail, upstream name already matches, high
// pdb params: UpdateData, uFlags
void ParticleDownwardPassReceiver::NiParticleSystem_UpdateDownwardPass(void* UpdateData, unsigned int uFlags)
{
    NiUpdateData* update = (NiUpdateData*)UpdateData;
    if (update->pad2 != 0)
    {
        update->pad3 = 1;
        return;
    }
    dispatch(UpdateData);
    ((FUN_00a59f90_holder*)this)->FUN_00a59f90(*(NiUpdateData*)UpdateData, uFlags);
}

// @fnv 0x00a74780
void NiTriBasedGeom::LinkObject(NiStream& stream)
{
    NiGeometry::LinkObject(stream);
}

// @fnv 0x00a89780
const NiRTTI* NiTriBasedGeom::GetRTTI() const
{
    return &NiGeometryTypes::NiTriBasedGeom;
}

// @fnv 0x00a897c0
void NiTriBasedGeom::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiGeometry::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiGeometryTypes::NiTriBasedGeom.m_pcName));
}

// @fnv 0x00a9b180
void NiTriBasedGeom::LoadBinary(NiStream& stream)
{
    NiGeometry::LoadBinary(stream);
}

// @fnv 0x00c1ad80
void NiTriBasedGeom::ReplaceModelData(NiGeometryData* data)
{
    NiGeometry::ReplaceModelData(data);
}
