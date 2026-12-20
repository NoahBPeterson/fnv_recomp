// PC camera-relative register layout. Compiled by the DX9 unit and the
// independent Gamebryo probe, once in each binary.
#include "NiCameraOrigin.h"
#include "NiMatrix3.h"

NiPoint3 DAT_011f474c;

// @fnv 0x00b71a40
void BuildTransformMatrix(float* afOutMatrix, const NiMatrix3& r, const NiPoint3& atTranslation, float afScale)
{
    afOutMatrix[0] = r.m_pEntry[0][0] * afScale;
    afOutMatrix[1] = r.m_pEntry[1][0] * afScale;
    afOutMatrix[2] = r.m_pEntry[2][0] * afScale;
    afOutMatrix[3] = 0;
    afOutMatrix[4] = r.m_pEntry[0][1] * afScale;
    afOutMatrix[5] = r.m_pEntry[1][1] * afScale;
    afOutMatrix[6] = r.m_pEntry[2][1] * afScale;
    afOutMatrix[7] = 0;
    afOutMatrix[8] = r.m_pEntry[0][2] * afScale;
    afOutMatrix[9] = r.m_pEntry[1][2] * afScale;
    afOutMatrix[10] = r.m_pEntry[2][2] * afScale;
    afOutMatrix[11] = 0;
    afOutMatrix[12] = atTranslation.x - DAT_011f474c.x;
    afOutMatrix[13] = atTranslation.y - DAT_011f474c.y;
    afOutMatrix[14] = atTranslation.z - DAT_011f474c.z;
    afOutMatrix[15] = 1;
}
