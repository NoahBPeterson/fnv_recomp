#pragma once

#include "NiTriShape.h"
#include "NiBound.h"
#include "NiLayoutCheck.h"

// pdb: class BSResizableTriShape, size 0x110, bases: NiTriShape, 2 members
class BSResizableTriShape : public NiTriShape
{
  public:
    virtual ~BSResizableTriShape();
    virtual const NiRTTI* GetRTTI() const;
    virtual BSResizableTriShape* IsResizableTriShape() const;
    virtual NiObject* MakeClone(CloningProcess& process);
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    virtual void GetViewerStrings(NiViewerStringsArray* pkStrings);
    virtual void UpdateWorldBound();
    void RenderImmediate(NiRenderer* renderer) override;
    void RenderWithRenderer(NiRenderer* renderer) override;
    virtual void SetLocalBound(NiBound bound);
    virtual void* GetBoundingVolume();

    void CopyMemberData(BSResizableTriShape* source, CloningProcess* process);
    void SetNumPrimitives(unsigned int count);
    unsigned int GetNumPrimitives();
    void __local_vftable_ctor_closure();

    static NiObject* CreateObject();

    // PC A86DD0 clears the count immediately after NiTriShape.
    unsigned int uiNumPrimitives;
    NiBound LocalBound;
};

FNV_NI_LAYOUT_CHECK(Resizable_count, offsetof(BSResizableTriShape, uiNumPrimitives), 0xc4, sizeof(NiTriShape));
FNV_NI_LAYOUT_CHECK(Resizable_bound, offsetof(BSResizableTriShape, LocalBound), 0xc8, sizeof(NiTriShape) + 4);
FNV_NI_LAYOUT_CHECK(Resizable_size, sizeof(BSResizableTriShape), 0xd8, sizeof(NiTriShape) + 24);
