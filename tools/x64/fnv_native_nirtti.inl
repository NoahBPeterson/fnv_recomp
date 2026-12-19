#include "NiRTTI.h"

// 0x00a7b610: store the class name and parent descriptor.
NiRTTI::NiRTTI(const char* name, const NiRTTI* base) : m_pcName(name), m_pkBaseRTTI(base) {}
