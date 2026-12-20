#pragma once

struct NiStream;

template <class T> class NiTPrimitiveArray;

// pdb: class NiBoundingVolume, size 0x4, 0 members
class NiBoundingVolume
{
public:
    NiBoundingVolume() = default;
    static NiBoundingVolume* __cdecl CreateFromStream(NiStream& stream);

    virtual void LoadBinary(NiStream& kStream);
    virtual void __thiscall SaveBinary(NiStream& kStream);
    virtual ~NiBoundingVolume();
    virtual int F3() const;
    virtual unsigned int GetWhichObjectIntersect() const;
    // PC 010F16F4: slots 5 through 11 are pure virtual.
    virtual void v5(NiBoundingVolume*, void*) = 0;
    virtual NiBoundingVolume* v6() = 0;
    virtual NiBoundingVolume* Clone() = 0;
    virtual void Copy(const NiBoundingVolume& kABV) = 0;
    virtual bool IsEqual(const NiBoundingVolume& kABV) const = 0;
    virtual bool IsDifferent(NiBoundingVolume* pkOther) = 0;
    virtual void AddViewerStrings(char* pcPrefix, NiTPrimitiveArray<char*>* pkStrings) = 0;
};
