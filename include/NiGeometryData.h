#pragma once

#include "NiObject.h"
#include "NiBound.h"
#include "NiAVObject.h"
#include "NiPoint2.h"
#include "NiColorA.h"

class NiAdditionalGeometryData;
class NiTriShapeData;
class NiTriStripsData;
struct NiGeometryIterator;
class GeometryBufferView;
class GeometryVertexBuffer;
class TangentPoint3;
template <class T> class LayoutNiPointer;

enum NiGeometryData__DataFlags
{
    DataFlags_None = 0
};

// pdb: class NiGeometryData, size 0x40, bases: NiObject, 16 members
class NiGeometryData : public NiObject
{
  public:
    class RendererData
    {
      public:
        virtual ~RendererData();
        virtual bool IsKindEnabled(int) = 0;
    };

    enum Consistency
    {
        MUTABLE = 0,
        STATIC = 16384,
        VOLATILE = 32768,
        CONSISTENCY_MASK = 28672
    };

    enum DataFlags
    {
        NBT_METHOD_NONE = 0,
        NBT_METHOD_NDL = 4096,
        NBT_METHOD_DEPRECATED = 8192,
        NBT_METHOD_ATI = 12288,
        NBT_METHOD_MASK = 61440,
        TEXTURE_SET_MASK = 1
    };

    NiGeometryData();
    NiGeometryData(unsigned short, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                   unsigned short, NiGeometryData__DataFlags);
    virtual ~NiGeometryData();
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;

    virtual void LoadBinary(NiStream&);
    virtual void LinkObject(NiStream&);
    virtual bool RegisterStreamables(NiStream&);
    virtual void SaveBinary(NiStream&);
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    void SetObjectBound(NiBound* output) override;
    unsigned int GetBlockAllocationSize() override;
    NiObjectGroup* GetGroup() override;
    void SetGroup(NiObjectGroup*) override;

    virtual void SetActiveVertexCount(unsigned short);
    virtual unsigned short GetActiveVertexCount() const;
    virtual NiTriStripsData* IsTriStripsData();
    virtual NiTriShapeData* IsTriShapeData();
    virtual bool ContainsVertexData(int);
    virtual void CalculateNormals() = 0;

    void EnsureNormals(bool initialize);
    void Replace(unsigned short vertices, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                 unsigned short textureSets, unsigned short nbtMethod);
    void SetData(unsigned short vertices, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                 unsigned short textureSets, unsigned short nbtMethod);

    void SetDataConsistency(Consistency);
    void SetDataConsistency(int);
    void SetDirtyFlags(unsigned int);
    void SetCompressFlags(unsigned char);
    void SetCompressFlags(unsigned int);
    bool LockPackedVertexData(bool writeAccess);
    void UnlockPackedVertexData();
    void GetVerticesIterator(NiGeometryIterator& out);
    void GetNormalsIterator(NiGeometryIterator& out);
    void GetColorsIterator(NiGeometryIterator& out);
    void GetTextureSetIterator(unsigned int set, NiGeometryIterator& out);

    // Existing face-generation and beam callers use earlier names for the lock.
    bool IsGeometryDataStreamable(bool);
    bool HasAdditionalGeometryData(unsigned int);
    void SetByteAtOffset38(int);
    void SetByteAtOffset38(unsigned char);
    void IncRefCount() { NiRefObject::IncRefCount(); }
    void DecRefCount() { NiRefObject::DecRefCount(); }
    void* GetSharedObject();
    void CreateCopy(NiPointer<NiGeometryData>*);
    void CreateCopy(LayoutNiPointer<NiGeometryData>*);
    NiPoint3* GetVertices();
    NiColorA* GetColors();
    // The allocated count is independent of the dynamic active range.
    unsigned short GetVertexCount() const { return m_usVertices; }
    unsigned short GetUVSetCount() const;

    int GetConsistency_00457b80();
    void FUN_004410f0(int);
    NiPoint2* NiGeometryData_GetTextureSet(unsigned short);
    void NiGeometryData_ReplaceData(unsigned short, TangentPoint3*, TangentPoint3*, NiColorA*,
                      NiPoint2*, unsigned short, unsigned int);
    void FUN_00a67050(int);
    void NiGeometryData_UnlockPackedVertexData();
    void NiGeometryData_GetVerticesIterator(GeometryBufferView&);
    void NiGeometryData_GetVerticesIterator(GeometryVertexBuffer&);

    unsigned short m_usVertices;
    unsigned short m_usID;
    unsigned short m_usDataFlags;
    unsigned short m_usDirtyFlags;
    NiBound m_kBound;
    NiPoint3* m_pkVertex;
    NiPoint3* m_pkNormal;
    NiColorA* m_pkColor;
    NiPoint2* m_pkTexture;
    NiPointer<NiAdditionalGeometryData> m_spAdditionalGeomData;
    void* m_pkBuffData;
    unsigned char m_ucKeepFlags;
    unsigned char m_ucCompressFlags;
    bool m_bVBLocked;
    bool m_bVBLockWrite;
    bool m_bSaveVertexData;
    unsigned char _pad3D[3];
};
