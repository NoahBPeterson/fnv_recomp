#pragma once
#include "NiPoint3.h"

// PC 0x00e6c780 saves the camera-relative origin here, or ZERO when
// translation is in the view matrix. 0x011f4750/54 are its y/z fields.
extern NiPoint3 DAT_011f474c;

class NiMatrix3;
void BuildTransformMatrix(float* matrix, const NiMatrix3& rotation, const NiPoint3& translation, float scale);
