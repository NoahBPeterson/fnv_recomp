
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiStream.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_viewer_strings.inl"
#include "fnv_asm_helpers.h"
#include <cmath>
#include "NiMathTolerance.h"
#include "NiPoint3.h"
// In-class bodies of the former Point stand-in.
__forceinline NiPoint3::NiPoint3(float px, float py, float pz) : x(px), y(py), z(pz)
{}
inline NiPoint3 NiPoint3::operator-() const
{
    return NiPoint3(-x, -y, -z);
}
__forceinline NiPoint3 NiPoint3::operator*(float scalar) const
{
    return NiPoint3(scalar * x, scalar * y, scalar * z);
}
__forceinline NiPoint3 NiPoint3::operator/(float scalar) const
{
    float inverse = 1.0f / scalar;
    return NiPoint3(x * inverse, y * inverse, z * inverse);
}
inline bool NiPoint3::operator==(const NiPoint3& other) const
{
    return other.x == x && other.y == y && other.z == z;
}
#include "NiMatrix3.h"

// PC 011F4248..011F426B is zero-initialized storage, immediately before
// NiPoint3::ZERO. The default constructor does not write any entries.
const NiMatrix3 NiMatrix3::ZERO{};
// PC 011A9448: nine row-major floats (not the zero matrix above).
const NiMatrix3 NiMatrix3::IDENTITY{IdentityTag{}};

// @fnv 0x00439f50
// pdb: NiMatrix3::GetCol | MultiBoundMarkerData.obj
void NiMatrix3::GetCol(unsigned column, NiPoint3& out) const
{
    out.x = m_pEntry[0][column];
    out.y = m_pEntry[1][column];
    out.z = m_pEntry[2][column];
}

// @fnv 0x004769c0
void NiMatrix3::SetCol(unsigned int column, const float* values)
{
    m_pEntry[0][column] = values[0];
    m_pEntry[1][column] = values[1];
    m_pEntry[2][column] = values[2];
}

// @fnv 0x00476980
NiMatrix3::NiMatrix3(const NiPoint3& col0, const NiPoint3& col1, const NiPoint3& col2)
{
    SetCol(0, col0.components);
    SetCol(1, col1.components);
    SetCol(2, col2.components);
}

// @fnv 0x00476930
void NiMatrix3::GetRow(unsigned int row, NiPoint3& point) const
{
    point.x = m_pEntry[row][0];
    point.y = m_pEntry[row][1];
    point.z = m_pEntry[row][2];
}

// @fnv 0x004768c0
NiMatrix3 NiMatrix3::Transpose() const
{
    NiPoint3 rows[3];
    GetRow(0, rows[0]);
    GetRow(1, rows[1]);
    GetRow(2, rows[2]);
    return NiMatrix3(rows[0], rows[1], rows[2]);
}

// @fnv 0x004b4500
// Each PC row stays on the x87 stack until its final float store.
NiPoint3 NiMatrix3::operator*(const NiPoint3& point) const
{
    NiPoint3 result;
    for (unsigned i = 0; i < 3; ++i)
    {
        const float* row = m_pEntry[i];
        result.components[i] = static_cast<float>(double(row[0]) * point.x +
            double(row[1]) * point.y + double(row[2]) * point.z);
    }
    return result;
}

// @fnv 0x004b46a0
// The PC writes all nine cofactors before the singularity test. Mesh
// normals use this result even when Inverse returns false.
bool NiMatrix3::Inverse(NiMatrix3& out) const
{
    const auto& m = m_pEntry;
    auto& a = out.m_pEntry;
    for (unsigned r = 0; r < 3; ++r)
    {
        const unsigned i = (r + 1) % 3, j = (r + 2) % 3;
        for (unsigned c = 0; c < 3; ++c)
        {
            const unsigned u = (c + 1) % 3, v = (c + 2) % 3;
            a[r][c] = static_cast<float>(double(m[u][i]) * m[v][j] - double(m[u][j]) * m[v][i]);
        }
    }
    const float det = static_cast<float>(double(m[0][0]) * a[0][0] +
                                         double(m[0][1]) * a[1][0] + double(m[0][2]) * a[2][0]);
    if (std::fabs(double(det)) <= FnvMath::wideZeroTolerance)
        return false;

    const float inv = 1.0f / det;
    for (auto& row : a)
        for (float& value : row)
            value *= inv;
    return true;
}

// Row-vector product: a normal is multiplied by the inverse on the right.
NiPoint3 operator*(const NiPoint3& point, const NiMatrix3& matrix)
{
    const auto& m = matrix.m_pEntry;
    NiPoint3 result;
    for (unsigned c = 0; c < 3; ++c)
        result.components[c] = static_cast<float>(double(m[0][c]) * point.x +
                                                   double(m[1][c]) * point.y + double(m[2][c]) * point.z);
    return result;
}

// @fnv 0x00a59980
// pdb: NiMatrix3::EigenSolveSymmetric | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: afEigenvalue, akEigenvector
// pdb locals: kMat, bConverged, bReflection, afSubd
void NiMatrix3::EigenSolveSymmetric(float* afEigenvalue, NiPoint3* akEigenvector)
{
    float* pafMatrix = &akEigenvector[0].x;
    NiMatrix3 recordCopy;
    recordCopy = *this;
    float intermediate[2];
    bool negate = recordCopy.Tridiagonal(afEigenvalue, intermediate);
    recordCopy.QLAlgorithm(afEigenvalue, intermediate);
    pafMatrix[0] = recordCopy.m_pEntry[0][0];
    pafMatrix[1] = recordCopy.m_pEntry[1][0];
    pafMatrix[2] = recordCopy.m_pEntry[2][0];
    pafMatrix[3] = recordCopy.m_pEntry[0][1];
    pafMatrix[4] = recordCopy.m_pEntry[1][1];
    pafMatrix[5] = recordCopy.m_pEntry[2][1];
    if (negate) {
        pafMatrix[6] = -recordCopy.m_pEntry[0][2];
        pafMatrix[7] = -recordCopy.m_pEntry[1][2];
        pafMatrix[8] = -recordCopy.m_pEntry[2][2];
    } else {
        pafMatrix[6] = recordCopy.m_pEntry[0][2];
        pafMatrix[7] = recordCopy.m_pEntry[1][2];
        pafMatrix[8] = recordCopy.m_pEntry[2][2];
    }
}

// Reads the 3x3 matrix elements from the stream's binary reader, loading each element individually.
// @fnv 0x00a59a30
// pdb: NiMatrix3::LoadBinary | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: stream
// pdb locals: p, i
void NiMatrix3::LoadBinary(NiStream& stream)
{
    for (auto& row : m_pEntry)
        for (float& value : row)
            FnvStartup::ReadStreamValue(stream, value);
}

// @fnv 0x00a58510
// PC 0x0109afc0 is single-precision pi.
float __cdecl AcosClamped(float fValue)
{
    if (-1.0 < fValue) {
        if (fValue < 1.0f)
            return (float)acos(fValue);
        else
            return 0.0f;
    } else {
        return 3.1415927410125732f;
    }
}

// @fnv 0x00a598a0
// Preserve signed zero; the original compares against 0 before writing.
__declspec(noinline) void __fastcall ZeroSmallValues(NiMatrix3* matrix)
{
    constexpr float threshold = 1.0e-8f; // PC 0x0109afc4
    for (auto& row : matrix->m_pEntry)
        for (float& value : row)
            if (value != 0.0f && std::fabs(value) <= threshold)
                value = 0.0f;
}

// Saves all nine components, in row order, after clearing small values.
// @fnv 0x00a59a90
// pdb: NiMatrix3::SaveBinary | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: stream
// pdb locals: row, col
void NiMatrix3::SaveBinary(NiStream& stream)
{
    ZeroSmallValues(this);
    for (const auto& row : m_pEntry)
        for (float value : row)
            FnvStartup::WriteStreamValue(stream, value);
}

// Transforms each of count source points by a 3x3 matrix plus translation, writing the results to destination.
// @fnv 0x00a582f0
// src: GAMEBRYO_LIB 0x00a582f0
// pdb: NiMatrix3::TransformVertices | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: rot, trn, uiVertexCount, pInVertex, pOutVertex
// pdb locals: vinvert3, vres1, vres3, vres4, vinvert2, vres2, vtrn, vinvert1, vrot, vinvert4, ivc4, i
extern "C" void NiMatrix3_TransformVertices(const float* rot,const float* trn,unsigned int uiVertexCount,const NiPoint3* pInVertex,NiPoint3* pOutVertex) {
 for(unsigned int i=0;i<uiVertexCount;++i) {
  pOutVertex[i].x=rot[0]*pInVertex[i].x+trn[0]+rot[1]*pInVertex[i].y+pInVertex[i].z*rot[2];
  pOutVertex[i].y=rot[3]*pInVertex[i].x+trn[1]+rot[4]*pInVertex[i].y+rot[5]*pInVertex[i].z;
  pOutVertex[i].z=rot[6]*pInVertex[i].x+trn[2]+pInVertex[i].y*rot[7]+rot[8]*pInVertex[i].z;
 }
}

// Product this * kRhs, filled column by column as the exe stores it; NIM3_ROWCOL(r, c) is row r of this dotted
// with column c of kRhs, summed left to right.
#define NIM3_ROWCOL(r, c) \
    static_cast<float>(double(m_pEntry[r][0]) * kRhs.m_pEntry[0][c] + double(m_pEntry[r][1]) * kRhs.m_pEntry[1][c] + double(m_pEntry[r][2]) * kRhs.m_pEntry[2][c])
// @fnv 0x0043F8D0
// pdb: NiMatrix3::operator* | ModelLoader.obj | debug, call graph, medium
// pdb params: mat
// pdb locals: vfResult12, vfResult01, kTemp, vfResult11, vfResult10And30, vfResult01And21, vfResult12And32, vfResult20, vfResult00And20, kThisTranspose, vfResult11And31, vfResult10, vfResult21, prd, vfResult00, vfResult02, vfResult22, vfResult02And22
NiMatrix3 NiMatrix3::operator*(const NiMatrix3& kRhs) const
{
    NiMatrix3 kOut;
    kOut.m_pEntry[0][0] = NIM3_ROWCOL(0, 0);
    kOut.m_pEntry[1][0] = NIM3_ROWCOL(1, 0);
    kOut.m_pEntry[2][0] = NIM3_ROWCOL(2, 0);
    kOut.m_pEntry[0][1] = NIM3_ROWCOL(0, 1);
    kOut.m_pEntry[1][1] = NIM3_ROWCOL(1, 1);
    kOut.m_pEntry[2][1] = NIM3_ROWCOL(2, 1);
    kOut.m_pEntry[0][2] = NIM3_ROWCOL(0, 2);
    kOut.m_pEntry[1][2] = NIM3_ROWCOL(1, 2);
    kOut.m_pEntry[2][2] = NIM3_ROWCOL(2, 2);
    return kOut;
}
#undef NIM3_ROWCOL

// @fnv 0x0043F850
// pdb: NiMatrix3::MakeYRotation | ModelLoader.obj | retail, upstream name already matches, high
// pdb params: fAngle
// pdb locals: cs, sn
void NiMatrix3::MakeYRotation(float fAngle) {
 float s,c;
 fnv_SinCos(fAngle,s,c);
 m_pEntry[0][0]=c; m_pEntry[0][1]=0.0f; m_pEntry[0][2]=-s;
 m_pEntry[1][0]=0.0f; m_pEntry[1][1]=1.0f; m_pEntry[1][2]=0.0f;
 m_pEntry[2][0]=s; m_pEntry[2][1]=0.0f; m_pEntry[2][2]=c;
}

// this^T * kMat: entry (r, c) is column r of this dotted with column c of kMat, stored column by column.
#define NIM3_COLCOL(r, c) \
    static_cast<float>(double(m_pEntry[0][r]) * kMat.m_pEntry[0][c] + double(m_pEntry[1][r]) * kMat.m_pEntry[1][c] + double(m_pEntry[2][r]) * kMat.m_pEntry[2][c])
// @fnv 0x00a588a0
// pdb: NiMatrix3::TransposeTimes | NiMatrix3.obj | debug, upstream name already matches, high
// pdb params: mat
// pdb locals: prd
NiMatrix3 NiMatrix3::TransposeTimes(const NiMatrix3& kMat) const
{
    NiMatrix3 kPrd;
    kPrd.m_pEntry[0][0] = NIM3_COLCOL(0, 0);
    kPrd.m_pEntry[1][0] = NIM3_COLCOL(1, 0);
    kPrd.m_pEntry[2][0] = NIM3_COLCOL(2, 0);
    kPrd.m_pEntry[0][1] = NIM3_COLCOL(0, 1);
    kPrd.m_pEntry[1][1] = NIM3_COLCOL(1, 1);
    kPrd.m_pEntry[2][1] = NIM3_COLCOL(2, 1);
    kPrd.m_pEntry[0][2] = NIM3_COLCOL(0, 2);
    kPrd.m_pEntry[1][2] = NIM3_COLCOL(1, 2);
    kPrd.m_pEntry[2][2] = NIM3_COLCOL(2, 2);
    return kPrd;
}
#undef NIM3_COLCOL
// Z * (X * Y): the product order matters for noncommuting rotations.
// FUN_00a59660: thiscall, three float angles on the stack.

// @fnv 0x00a59660
// pdb: NiMatrix3::FromEulerAnglesZXY | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: fZAngle, fXAngle, fYAngle
// pdb locals: kYRot, kXRot, kZRot
void NiMatrix3::FromEulerAnglesZXY(float fZAngle, float fXAngle, float fYAngle)
{
    NiMatrix3 kMat[3];
    float fSin, fCos;

    fnv_SinCos(fXAngle, fSin, fCos);
    kMat[0].m_pEntry[0][0] = 1.0f;
    kMat[0].m_pEntry[0][1] = 0.0f;
    kMat[0].m_pEntry[0][2] = 0.0f;
    kMat[0].m_pEntry[1][0] = 0.0f;
    kMat[0].m_pEntry[1][1] = fCos;
    kMat[0].m_pEntry[1][2] = fSin;
    kMat[0].m_pEntry[2][0] = 0.0f;
    kMat[0].m_pEntry[2][1] = -fSin;
    kMat[0].m_pEntry[2][2] = fCos;

    fnv_SinCos(fYAngle, fSin, fCos);
    kMat[1].m_pEntry[0][0] = fCos;
    kMat[1].m_pEntry[0][1] = 0.0f;
    kMat[1].m_pEntry[0][2] = -fSin;
    kMat[1].m_pEntry[1][0] = 0.0f;
    kMat[1].m_pEntry[1][1] = 1.0f;
    kMat[1].m_pEntry[1][2] = 0.0f;
    kMat[1].m_pEntry[2][0] = fSin;
    kMat[1].m_pEntry[2][1] = 0.0f;
    kMat[1].m_pEntry[2][2] = fCos;

    fnv_SinCos(fZAngle, fSin, fCos);
    kMat[2].m_pEntry[0][0] = fCos;
    kMat[2].m_pEntry[0][1] = fSin;
    kMat[2].m_pEntry[0][2] = 0.0f;
    kMat[2].m_pEntry[1][0] = -fSin;
    kMat[2].m_pEntry[1][1] = fCos;
    kMat[2].m_pEntry[1][2] = 0.0f;
    kMat[2].m_pEntry[2][0] = 0.0f;
    kMat[2].m_pEntry[2][1] = 0.0f;
    kMat[2].m_pEntry[2][2] = 1.0f;

    *this = kMat[2] * (kMat[0] * kMat[1]);
}

inline float NiSqrt(float fValue)
{
    return float(sqrt(fValue));
}

// The shared header does not yet declare this axis-angle overload.
struct FUN_00a58550_cls {
    float unk00, unk04, unk08, unk0C, unk10, unk14, unk18, unk1C, unk20;
    void GetAxisAngle(float* angle, float* ax, float* ay, float* az) const;
};

// Extracts the rotation axis and angle from a 3x3 matrix, normalizing the axis and handling degenerate cases.
// @fnv 0x00a58550
// pdb: NiMatrix3::ExtractAngleAndAxis | NiMatrix3.obj | debug, call graph, medium
// pdb params: fAngle, fX, fY, fZ
// pdb locals: fEpsilon, fTrace, fLength, fInvLength, tx, tz, ty
void FUN_00a58550_cls::GetAxisAngle(float* angle, float* apAxisX, float* apAxisY, float* apAxisZ) const
{
    float trace = unk00 + unk10 + unk20;
    float c = static_cast<float>((trace - 1.0) * 0.5);
    *angle = AcosClamped(c);

    *apAxisX = unk14 - unk1C;
    *apAxisY = unk18 - unk08;
    *apAxisZ = unk04 - unk0C;

    float len = NiSqrt(*apAxisX * *apAxisX + *apAxisY * *apAxisY + *apAxisZ * *apAxisZ);
    if (len > 1e-6f) {
        float inv = 1.0f / len;
        *apAxisX = *apAxisX * inv;
        *apAxisY = *apAxisY * inv;
        *apAxisZ = *apAxisZ * inv;
        return;
    }

    if (*angle > 1.0f) {
        *apAxisX = NiSqrt(static_cast<float>((unk00 + 1.0) * 0.5));
        *apAxisY = NiSqrt(static_cast<float>((unk10 + 1.0) * 0.5));
        *apAxisZ = NiSqrt(static_cast<float>((unk20 + 1.0) * 0.5));

        float t1 = (*apAxisX * unk00 + unk04 * *apAxisY) + unk08 * *apAxisZ - *apAxisX;
        float t2 = (unk0C * *apAxisX + unk10 * *apAxisY) + unk14 * *apAxisZ - *apAxisY;
        float t3 = (unk18 * *apAxisX + unk1C * *apAxisY) + unk20 * *apAxisZ - *apAxisZ;
        float s = t1 * t1 + t2 * t2 + t3 * t3;
        if (s < 1e-6f) {
            return;
        }
        *apAxisZ = -*apAxisZ;
        t1 = (*apAxisX * unk00 + unk04 * *apAxisY) + unk08 * *apAxisZ - *apAxisX;
        t2 = (unk0C * *apAxisX + unk10 * *apAxisY) + unk14 * *apAxisZ - *apAxisY;
        t3 = (unk18 * *apAxisX + unk1C * *apAxisY) + unk20 * *apAxisZ - *apAxisZ;
        s = t1 * t1 + t2 * t2 + t3 * t3;
        if (s < 1e-6f) {
            return;
        }
        *apAxisY = -*apAxisY;
        t1 = (*apAxisX * unk00 + unk04 * *apAxisY) + unk08 * *apAxisZ - *apAxisX;
        t2 = (unk0C * *apAxisX + unk10 * *apAxisY) + unk14 * *apAxisZ - *apAxisY;
        t3 = (unk18 * *apAxisX + unk1C * *apAxisY) + unk20 * *apAxisZ - *apAxisZ;
        s = t1 * t1 + t2 * t2 + t3 * t3;
        if (s < 1e-6f) {
            return;
        }
    } else {
        *apAxisX = 1.0f;
        *apAxisY = 0.0f;
        *apAxisZ = 0.0f;
    }
}

// Writes diagonal and subdiagonal values from the matrix fields and updates those fields in place.
// @fnv 0x00a58990
// pdb: NiMatrix3::Tridiagonal | NiMatrix3.obj | debug, upstream name already matches, high
// pdb params: afDiag, afSubd
// pdb locals: fM02, fM12, fM01, fM11, fM00, fEpsilon, fM22, fInvLength, fTmp
bool NiMatrix3::Tridiagonal(float* afDiag, float* afSubd)
{
    float cached_m01 = this->m_pEntry[0][1];
    float cached_m02 = this->m_pEntry[0][2];
    float cached_m11 = this->m_pEntry[1][1];
    float cached_m12 = this->m_pEntry[1][2];
    float cached_m22 = this->m_pEntry[2][2];
    afDiag[0] = m_pEntry[0][0];
    if (fabs(cached_m02) >= 1e-08f) {
        afSubd[0] = (float)sqrt(cached_m02 * cached_m02 + cached_m01 * cached_m01);
        float inv = 1.0f / afSubd[0];
        cached_m01 *= inv;
        cached_m02 *= inv;
        float tmp = 2.0f * cached_m01 * cached_m12 + cached_m02 * (cached_m22 - cached_m11);
        afDiag[1] = cached_m11 + cached_m02 * tmp;
        afDiag[2] = cached_m22 - cached_m02 * tmp;
        afSubd[1] = cached_m12 - cached_m01 * tmp;
        m_pEntry[0][0] = 1.0f;
        this->m_pEntry[0][1] = 0.0f;
        this->m_pEntry[0][2] = 0.0f;
        m_pEntry[1][0] = 0.0f;
        m_pEntry[2][0] = 0.0f;
        this->m_pEntry[1][1] = cached_m01;
        this->m_pEntry[1][2] = cached_m02;
        m_pEntry[2][1] = cached_m02;
        this->m_pEntry[2][2] = -cached_m01;
        return true;
    }
    afDiag[1] = cached_m11;
    afDiag[2] = cached_m22;
    afSubd[0] = cached_m01;
    afSubd[1] = cached_m12;
    m_pEntry[0][0] = 1.0f;
    this->m_pEntry[0][1] = 0.0f;
    this->m_pEntry[0][2] = 0.0f;
    m_pEntry[1][0] = 0.0f;
    this->m_pEntry[1][2] = 0.0f;
    m_pEntry[2][0] = 0.0f;
    m_pEntry[2][1] = 0.0f;
    this->m_pEntry[1][1] = 1.0f;
    this->m_pEntry[2][2] = 1.0f;
    return false;
}

// Computes the angle of the vector (x, y) using a polynomial approximation of atan, handling zero and quadrant cases.
// @fnv 0x00a811f0
// src: GAMEBRYO_LIB 0x00a811f0
// pdb: NiFastATan2 | NiMath.obj | debug, upstream name already matches, high
// pdb params: fY, fX
// pdb locals: fZ, fResult, fZ2, fOffset
float __cdecl NiFastATan2(float fY, float fX)
{
    if (fX == 0.0f && fY == 0.0f)
        return 0.0f;

    constexpr float halfPi = 1.5707963705062866f; // PC 0x011ab3f8
    constexpr float kPi = 3.1415927410125732f;
    float k = 0.0f;
    float fRatio;
    if ((float)fabs(fY) > (float)fabs(fX)) {
        fRatio = fX / fY;
        if (fRatio > 0.0f)
            k = halfPi;
        else if (fRatio < 0.0f)
            k = -halfPi;
        else
            return fY > 0.0f ? halfPi : -halfPi;
    } else {
        fRatio = fY / fX;
        if (fRatio == 0.0f)
            return fX > 0.0f ? 0.0f : kPi;
    }

    float s = fRatio * fRatio;
    float r = 0.0208351f * s;
    r = r - 0.085133f;
    r = r * s;
    r = r + 0.180141f;
    r = r * s;
    r = r - 0.3302995f;
    r = r * s;
    r = r + 0.999866f;
    r = r * fRatio;

    if (k != 0.0f)
        r = k - r;
    if (fY < 0.0f && fX < 0.0f)
        r -= 3.1415927f;
    if (fY > 0.0f && fX < 0.0f)
        r += 3.1415927f;
    return r;
}

static float DAT_011a9444 = 1.5707964f;

static inline float S_00a592c0_ASin(float fValue)
{
    if (-1.0f < fValue)
    {
        if (fValue < 1.0f)
            return float(asin(fValue));
        else
            return DAT_011a9444;
    }
    else
    {
        return -DAT_011a9444;
    }
}

// Extracts X, Y, and Z rotation angles from the 3x3 matrix entries, returning false when the pitch is at a gimbal lock limit.
// @fnv 0x00a592c0
// pdb: NiMatrix3::ToEulerAnglesXYZ | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: rfXAngle, rfYAngle, rfZAngle
// pdb locals: fRmY, fRpY
bool NiMatrix3::ToEulerAnglesXYZ(float& rfXAngle, float& rfYAngle, float& rfZAngle) const
{
    rfYAngle = -S_00a592c0_ASin(m_pEntry[0][2]);
    if (rfYAngle < DAT_011a9444)
    {
        if (rfYAngle > -DAT_011a9444)
        {
            rfXAngle = -NiFastATan2(-m_pEntry[1][2], m_pEntry[2][2]);
            rfZAngle = -NiFastATan2(-m_pEntry[0][1], m_pEntry[0][0]);
            return true;
        }
        else
        {
            float fRmY = NiFastATan2(m_pEntry[1][0], m_pEntry[1][1]);
            rfZAngle = 0.0f;
            rfXAngle = fRmY - rfZAngle;
            return false;
        }
    }
    else
    {
        float fRpY = NiFastATan2(m_pEntry[1][0], m_pEntry[1][1]);
        rfZAngle = 0.0f;
        rfXAngle = rfZAngle - fRpY;
        return false;
    }
}

// @fnv 0x00a59540
// pdb: NiMatrix3::FromEulerAnglesXYZ | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: fXAngle, fYAngle, fZAngle
// pdb locals: kYRot, kXRot, kZRot
void NiMatrix3::FromEulerAnglesXYZ(float fXAngle, float fYAngle, float fZAngle)
{
    NiMatrix3 rotations[3];
    float sine, cosine;
    fnv_SinCos(fXAngle, sine, cosine);

    NiMatrix3& x = rotations[2];
    x.m_pEntry[0][0] = 1.0f;
    x.m_pEntry[0][1] = 0.0f;
    x.m_pEntry[0][2] = 0.0f;
    x.m_pEntry[1][0] = 0.0f;
    x.m_pEntry[1][1] = cosine;
    x.m_pEntry[1][2] = sine;
    x.m_pEntry[2][0] = 0.0f;
    x.m_pEntry[2][1] = -sine;
    x.m_pEntry[2][2] = cosine;

    fnv_SinCos(fYAngle, sine, cosine);

    NiMatrix3& y = rotations[0];
    y.m_pEntry[0][0] = cosine;
    y.m_pEntry[0][1] = 0.0f;
    y.m_pEntry[0][2] = -sine;
    y.m_pEntry[1][0] = 0.0f;
    y.m_pEntry[1][1] = 1.0f;
    y.m_pEntry[1][2] = 0.0f;
    y.m_pEntry[2][0] = sine;
    y.m_pEntry[2][1] = 0.0f;
    y.m_pEntry[2][2] = cosine;

    fnv_SinCos(fZAngle, sine, cosine);

    NiMatrix3& z = rotations[1];
    z.m_pEntry[0][0] = cosine;
    z.m_pEntry[0][1] = sine;
    z.m_pEntry[0][2] = 0.0f;
    z.m_pEntry[1][0] = -sine;
    z.m_pEntry[1][1] = cosine;
    z.m_pEntry[1][2] = 0.0f;
    z.m_pEntry[2][0] = 0.0f;
    z.m_pEntry[2][1] = 0.0f;
    z.m_pEntry[2][2] = 1.0f;

    *this = rotations[2] * (rotations[0] * rotations[1]);
}

// @fnv 0x00a59780
// pdb: NiMatrix3::FromEulerAnglesZYX | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: fZAngle, fYAngle, fXAngle
// pdb locals: kYRot, kXRot, kZRot
void NiMatrix3::FromEulerAnglesZYX(float fZAngle, float fYAngle, float fXAngle)
{
    NiMatrix3 matrices[3];
    float c,s;
    fnv_SinCos(fXAngle,s,c);
    matrices[1].m_pEntry[0][0] = 1.0f;
    matrices[1].m_pEntry[0][1] = 0.0f;
    matrices[1].m_pEntry[0][2] = 0.0f;
    matrices[1].m_pEntry[1][0] = 0.0f;
    matrices[1].m_pEntry[1][1] = c;
    matrices[1].m_pEntry[1][2] = s;
    matrices[1].m_pEntry[2][0] = 0.0f;
    matrices[1].m_pEntry[2][1] = -s;
    matrices[1].m_pEntry[2][2] = c;
    fnv_SinCos(fYAngle,s,c);
    matrices[0].m_pEntry[0][0] = c;
    matrices[0].m_pEntry[0][1] = 0.0f;
    matrices[0].m_pEntry[0][2] = -s;
    matrices[0].m_pEntry[1][0] = 0.0f;
    matrices[0].m_pEntry[1][1] = 1.0f;
    matrices[0].m_pEntry[1][2] = 0.0f;
    matrices[0].m_pEntry[2][0] = s;
    matrices[0].m_pEntry[2][1] = 0.0f;
    matrices[0].m_pEntry[2][2] = c;
    fnv_SinCos(fZAngle,s,c);
    matrices[2].m_pEntry[0][0] = c;
    matrices[2].m_pEntry[0][1] = s;
    matrices[2].m_pEntry[0][2] = 0.0f;
    matrices[2].m_pEntry[1][0] = -s;
    matrices[2].m_pEntry[1][1] = c;
    matrices[2].m_pEntry[1][2] = 0.0f;
    matrices[2].m_pEntry[2][0] = 0.0f;
    matrices[2].m_pEntry[2][1] = 0.0f;
    matrices[2].m_pEntry[2][2] = 1.0f;
    *this = matrices[2] * (matrices[0] * matrices[1]);
}

// @fnv 0x00a598f0
// pdb: NiMatrix3::GetViewerString | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: pPrefix
// pdb locals: pString
char* NiMatrix3::GetViewerString(const char* pPrefix) const
{
    return FormatViewerText(pPrefix, 0x80, "%s = ((%g,%g,%g),(%g,%g,%g),(%g,%g,%g))",
                            m_pEntry[0][0], m_pEntry[0][1], m_pEntry[0][2],
                            m_pEntry[1][0], m_pEntry[1][1], m_pEntry[1][2],
                            m_pEntry[2][0], m_pEntry[2][1], m_pEntry[2][2]);
}

static __forceinline void EigenRotate(float& left, float& right, float cosine, float sine)
{
    float oldRight = right;
    right = sine*left + cosine*oldRight;
    left = cosine*left - sine*oldRight;
}




// Iteratively updates the matrix and diagonal and subdiagonal arrays, returning true when both subdiagonal entries are zero.
// @fnv 0x00a58b00
// pdb: NiMatrix3::QLAlgorithm | NiMatrix3.obj | retail, upstream name already matches, high
// pdb params: afDiag, afSubd
// pdb locals: iMax, i, fEValue0, fRoot, fDiff, fTmp1, fDiscr, fRatio, fTmp, fTmp0, fSum, fEValue1, fB, fCos, fA, fTmp2, fSin
bool NiMatrix3::QLAlgorithm(float* afDiag, float* afSubd)
{
    NiMatrix3* matrix = this;
    float scratch, sine, cosine, sum, difference, discriminant, low, high;
    for (int iteration = 0; iteration < 32; ++iteration)
    {
        sum = (float)fabs(afDiag[0]) + (float)fabs(afDiag[1]);
        if ((float)fabs(afSubd[0]) + sum == sum)
        {
            afSubd[0] = 0.0f;
            sum = (float)fabs(afDiag[1]) + (float)fabs(afDiag[2]);
            if ((float)fabs(afSubd[1]) + sum == sum)
            {
                afSubd[1] = 0.0f;
                return true;
            }
            sum = afDiag[2] + afDiag[1];
            difference = afDiag[1] - afDiag[2];
            discriminant = (float)sqrt((float)(difference*difference + 4.0*afSubd[1]*afSubd[1]));
            low = (float)(0.5*(sum-discriminant));
            high = (float)(0.5*(sum+discriminant));
            if (difference >= 0.0f)
            {
                cosine = afSubd[1];
                sine = afDiag[1] - low;
            }
            else
            {
                cosine = afDiag[2] - low;
                sine = afSubd[1];
            }
            scratch = 1.0f / (float)sqrt((float)(cosine*cosine + sine*sine));
            cosine *= scratch;
            sine *= scratch;
            
                scratch = matrix->m_pEntry[0][2];
                matrix->m_pEntry[0][2] = sine*matrix->m_pEntry[0][1] + cosine*scratch;
                matrix->m_pEntry[0][1] = cosine*matrix->m_pEntry[0][1] - sine*scratch;
            
                scratch = matrix->m_pEntry[1][2];
                matrix->m_pEntry[1][2] = sine*matrix->m_pEntry[1][1] + cosine*scratch;
                matrix->m_pEntry[1][1] = cosine*matrix->m_pEntry[1][1] - sine*scratch;
            
                scratch = matrix->m_pEntry[2][2];
                matrix->m_pEntry[2][2] = sine*matrix->m_pEntry[2][1] + cosine*scratch;
                matrix->m_pEntry[2][1] = cosine*matrix->m_pEntry[2][1] - sine*scratch;
            
            afDiag[1] = low;
            afDiag[2] = high;
            afSubd[1] = 0.0f;
            return true;
        }
        sum = (float)fabs(afDiag[1]) + (float)fabs(afDiag[2]);
        if ((float)fabs(afSubd[1]) + sum == sum)
        {
            afSubd[1] = 0.0f;
            sum = (float)fabs(afDiag[0]) + (float)fabs(afDiag[1]);
            if ((float)fabs(afSubd[0]) + sum == sum)
            {
                afSubd[0] = 0.0f;
                return true;
            }
            sum = afDiag[0] + afDiag[1];
            difference = afDiag[0] - afDiag[1];
            discriminant = (float)sqrt((float)(difference*difference + 4.0*afSubd[0]*afSubd[0]));
            low = (float)(0.5*(sum-discriminant));
            high = (float)(0.5*(sum+discriminant));
            if (difference >= 0.0f)
            {
                cosine = afSubd[0];
                sine = afDiag[0] - low;
            }
            else
            {
                cosine = afDiag[1] - low;
                sine = afSubd[0];
            }
            scratch = 1.0f / (float)sqrt((float)(cosine*cosine + sine*sine));
            cosine *= scratch;
            sine *= scratch;
            for (int rowIndex = 0; rowIndex < 3; ++rowIndex)
            {
                scratch = (&matrix->m_pEntry[0][0])[rowIndex * 3 + 1];
                (&matrix->m_pEntry[0][0])[rowIndex * 3 + 1] = sine*(&matrix->m_pEntry[0][0])[rowIndex * 3 + 0] + cosine*scratch;
                (&matrix->m_pEntry[0][0])[rowIndex * 3 + 0] = cosine*(&matrix->m_pEntry[0][0])[rowIndex * 3 + 0] - sine*scratch;
            }
            afDiag[0] = low;
            afDiag[1] = high;
            afSubd[0] = 0.0f;
            return true;
        }
        float ratio = (afDiag[1] - afDiag[0]) / (2.0f * afSubd[0]);
        float root = (float)sqrt((float)(ratio*ratio + 1.0f));
        float off = afSubd[1];
        float shifted = afDiag[2] - afDiag[0];
        if (ratio >= 0.0f)
            shifted += afSubd[0] / (ratio + root);
        else
            shifted += afSubd[0] / (ratio - root);
        if ((float)fabs(off) >= (float)fabs(shifted))
        {
            ratio = shifted/off;
            sine = 1.0f/(float)sqrt((float)(ratio*ratio+1.0));
            cosine = ratio*sine;
        }
        else
        {
            ratio = off/shifted;
            cosine = 1.0f/(float)sqrt((float)(ratio*ratio+1.0));
            sine = ratio*cosine;
        }
        for (int rowIndex = 0; rowIndex < 3; ++rowIndex)
        {
            scratch = (&matrix->m_pEntry[0][0])[rowIndex * 3 + 2];
            (&matrix->m_pEntry[0][0])[rowIndex * 3 + 2] = sine*(&matrix->m_pEntry[0][0])[rowIndex * 3 + 1] + cosine*scratch;
            (&matrix->m_pEntry[0][0])[rowIndex * 3 + 1] = cosine*(&matrix->m_pEntry[0][0])[rowIndex * 3 + 1] - sine*scratch;
        }
        float update = (afDiag[1]-afDiag[2])*sine + (2.0f*afSubd[1])*cosine;
        float coupled = cosine*afSubd[0];
        off = sine*afSubd[0];
        shifted = cosine*update-afSubd[1];
        update *= sine;
        if ((float)fabs(off) >= (float)fabs(shifted))
        {
            ratio = shifted/off;
            root = (float)sqrt((float)(ratio*ratio+1.0f));
            afSubd[1] = off*root;
            sine = 1.0f/root;
            cosine = ratio*sine;
        }
        else
        {
            ratio = off/shifted;
            root = (float)sqrt((float)(ratio*ratio+1.0f));
            afSubd[1] = shifted*root;
            cosine = 1.0f/root;
            sine = ratio*cosine;
        }
        
            scratch = matrix->m_pEntry[0][1];
            matrix->m_pEntry[0][1] = sine*matrix->m_pEntry[0][0] + cosine*scratch;
            matrix->m_pEntry[0][0] = cosine*matrix->m_pEntry[0][0] - sine*scratch;
        
            scratch = matrix->m_pEntry[1][1];
            matrix->m_pEntry[1][1] = sine*matrix->m_pEntry[1][0] + cosine*scratch;
            matrix->m_pEntry[1][0] = cosine*matrix->m_pEntry[1][0] - sine*scratch;
        
            scratch = matrix->m_pEntry[2][1];
            matrix->m_pEntry[2][1] = sine*matrix->m_pEntry[2][0] + cosine*scratch;
            matrix->m_pEntry[2][0] = cosine*matrix->m_pEntry[2][0] - sine*scratch;
        
        float middle = afDiag[1] - update;
        afDiag[2] += update;
        update = (afDiag[0]-middle)*sine + (2.0f*coupled)*cosine;
        afSubd[0] = cosine*update-coupled;
        update *= sine;
        afDiag[1] = middle+update;
        afDiag[0] -= update;
    }
    return false;
}
