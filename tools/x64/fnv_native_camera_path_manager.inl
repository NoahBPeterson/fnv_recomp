#include "fnv_native_tes_array.inl"

template class NiTArray<BGSCameraPath*, NiTMallocInterface<BGSCameraPath*>>;

CameraPathManager* DAT_011ca700 = nullptr;
BGSCameraPath* CameraPathManager::ms_pDefaultCameraPath = nullptr;

// 0x0058b770, 0x0058b7d0: member construction and destruction in type order.
CameraPathManager::CameraPathManager() : m_kCameraPathList(0, 1) {}

NiFormArray* CameraPathManager::GetPathArray() { return &PathArray; }
void CameraPathManager::AddCameraPath(BGSCameraPath* path) { m_kCameraPathList.Add(path); }

// 0x0058ba40. Explicit form cleanup is separate from array-storage cleanup.
void CameraPathManager::DestroyCameraPaths()
{
    for (unsigned i = 0, count = PathArray.GetSize(); i < count; ++i)
        delete dynamic_cast<BGSCameraPath*>(PathArray.GetFormAt(i));
    for (unsigned i = 0, count = m_kCameraPathList.GetSize(); i < count; ++i)
        delete m_kCameraPathList.GetAt(i);
    m_kCameraPathList.RemoveAll();
    ms_pDefaultCameraPath = nullptr;
    PathArray.RemoveAll();
}

namespace FnvStartup {
void CreateCameraPathManager() { DAT_011ca700 = new CameraPathManager(); }
void DestroyCameraPathManager()
{
    delete DAT_011ca700;
    DAT_011ca700 = nullptr;
}
}
