
#include "nitransform_decls.h"
#pragma optimize("gty", on)
// @fnv 0x00a68bf0
// pdb: NiAVObject::UpdateWorldLoc | NiAVObject_Xenon.obj | retail, upstream name already matches, high
void NiAVObject::UpdateWorldLoc()
{
 if (m_pkParent) {
  if ((unsigned char)(m_uFlags >> 9) & 1) m_kWorld = m_pkParent->m_kWorld;
  else m_kWorld = m_pkParent->m_kWorld * m_kLocal;
 } else m_kWorld = m_kLocal;
}
