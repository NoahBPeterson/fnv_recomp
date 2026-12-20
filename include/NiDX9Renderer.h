#pragma once

#include "NiRenderer.h"
#include "NiPoint3.h"
#include "Ni2DBuffer.h"
#include "NiSkinPartition.h"
#include "NiTPointerList.h"

struct IDirect3DDevice9;
class NiD3DShaderInterface;
class NiD3DGeometryGroupManager;
class NiDX9RenderState;
class NiDX9LightManager;
class NiDX9VertexBufferManager;
class NiVector4;
class NiTexture;
class NiGeometryData;
class NiGeometryBufferData;
class NiGeometryGroup;
class NiMaterialProperty;
class NiDynamicEffect;
class NiSkinPartition;
class NiSkinInstance;
class NiTransform;
class NiPixelData;
class NiSourceTexture;
class NiRenderedTexture;
struct Geometry;
struct Flags;
struct Shape;
struct Color;
struct Mesh;
struct Batch;
struct LocalTransform;
struct Bound;
template <class T> class NiRect;

class NiDX9Renderer : public NiRenderer
{
public:
    void RegisterD3DShader(NiD3DShaderInterface* shader);
    void ReleaseD3DShader(NiD3DShaderInterface* shader);
    void PurgeD3DShader(NiD3DShaderInterface* shader);
    void PurgeAllD3DShaders();
    NiDX9VertexBufferManager* GetVertexBufferManager() const;
    void CalculateBoneMatrices(NiSkinInstance* skin, const NiTransform& world,
                               bool transpose, unsigned rows, bool palettized);
    unsigned int GetMaxStreams() const;
    bool UsesSoftwareVertexProcessing() const;

    // Slots 36-74: NiRenderer interface overrides (NiRenderer.h).
    virtual bool SetDefaultProgramCache(NiFragmentMaterial* pkMaterial, bool bAutoWriteToDisk, bool bWriteDebugFile,
                                        bool bLoad, bool bNoNewProgramCreation, const char* pcWorkingDir); // 36
    virtual void Unk_25(void); // 37 (0x00e6ee00, 3 args)
    virtual void Unk_26(void); // 38 (0x00e695c0, 1 arg)
    virtual const char* GetDriverInfo() const; // 39
    virtual unsigned int GetFlags() const; // 40
    virtual void SetDepthClear(const float fZClear); // 41
    virtual float GetDepthClear() const; // 42
    // Gamebryo: SetBackgroundColor(const NiColor&), SetBackgroundColor(const NiColorA&), GetBackgroundColor(NiColorA&);
    // VC9 lays the overload group out in reverse, so the NiColorA setter is slot 43.
    virtual void SetBackgroundColor(const NiColor& kColor); // 44
    virtual void SetBackgroundColor(NiVector4* inARGB); // 43 (NiColorA)
    virtual void GetBackgroundColor(NiVector4* outARGB); // 45 (NiColorA)
    virtual void SetStencilClear(unsigned int uiClear); // 46
    virtual unsigned int GetStencilClear() const; // 47
    virtual bool ValidateRenderTargetGroup(NiRenderTargetGroup* pkTarget); // 48
    virtual bool IsDepthBufferCompatible(Ni2DBuffer* pkBuffer, NiDepthStencilBuffer* pkDSBuffer); // 49
    virtual NiRenderTargetGroup* GetDefaultRT(); // 50 GetDefaultRenderTargetGroup
    virtual NiRenderTargetGroup* GetCurrentRT(); // 51 GetCurrentRenderTargetGroup
    virtual NiDepthStencilBuffer* GetDefaultDepthStencilBuffer() const; // 52
    virtual Ni2DBuffer* GetDefaultBackBuffer() const; // 53
    virtual unsigned int GetMaxBuffersPerRenderTargetGroup() const; // 54
    virtual bool GetIndependentBufferBitDepths() const; // 55
    virtual bool PrecacheTexture(NiTexture* pkIm, bool bForceLoad, bool bLocked); // 56
    virtual bool SetMipmapSkipLevel(unsigned int uiSkip); // 57
    virtual unsigned int GetMipmapSkipLevel() const; // 58
    virtual bool PrecacheGeometry(NiGeometry* pkGeometry, unsigned int uiBonesPerPartition,
                                  unsigned int uiBonesPerVertex, NiD3DShaderDeclaration* pkShaderDeclaration); // 59
    virtual void PurgeGeometryData(NiGeometryData* pkData); // 60
    virtual void PurgeMaterial(NiMaterialProperty* pkMaterial); // 61
    virtual void PurgeEffect(NiDynamicEffect* pkEffect); // 62
    virtual void PurgeScreenTexture(NiScreenTexture* pkScreenTexture); // 63
    virtual void PurgeSkinPartitionRendererData(NiSkinPartition* pkSkinPartition); // 64
    virtual void PurgeSkinInstance(NiSkinInstance* pkSkinInstance); // 65
    virtual bool PurgeTexture(NiTexture* pkTexture); // 66
    virtual bool PurgeAllTextures(bool bPurgeLocked); // 67
    virtual NiPixelData* TakeScreenShot(const NiRect<unsigned int>* pkScreenRect,
                                        const NiRenderTargetGroup* pkTarget); // 68
    virtual bool FastCopy(const Ni2DBuffer* pkSrc, Ni2DBuffer* pkDest, const NiRect<unsigned int>* pkSrcRect,
                          unsigned int uiDestX, unsigned int uiDestY); // 69
    virtual bool Copy(const Ni2DBuffer* pkSrc, Ni2DBuffer* pkDest, NiRect<unsigned int>* pkSrcRect,
                      NiRect<unsigned int>* pkDestRect, unsigned int copyFilter); // 70
    virtual bool GetLeftRightSwap() const; // 71
    virtual bool SetLeftRightSwap(bool bSwap); // 72
    virtual float GetMaxFogValue() const; // 73
    virtual void SetMaxFogValue(float fFogVal); // 74
    virtual void Unk_4B(unsigned int size);
    virtual void Unk_4C(unsigned int arg0, unsigned int arg1);
    virtual void Unk_4D(unsigned int arg0, unsigned int arg1);
    virtual void Unk_4E(void* buf);
    virtual void CreateSourceTexture(NiSourceTexture* texture);
    virtual bool CreateRenderedTexture(NiRenderedTexture* texture,
                                               Ni2DBuffer::MultiSamplePreference preference);

    virtual void vf81();
    virtual void vf82();
    virtual void vf83();
    virtual void vf84();
    virtual void vf85();
    virtual void vf86();
    virtual void vf87();
    virtual void vf88();
    virtual void vf89();
    virtual void vf90();
    virtual void vf91();
    virtual void vf92();
    virtual void vf93();
    virtual void vf94();
    virtual void vf95();
    virtual void vf96();
    virtual void vf97();
    virtual void vf98();
    virtual void SetupCamera(const NiPoint3& position, const NiPoint3& direction, const NiPoint3& up,
                             const NiPoint3& right, const NiFrustum& frustum, const NiRect<float>& viewport); // 99
    virtual void SetupScreenSpaceCamera(const NiRect<float>* viewport); // 100
    virtual void vf101();
    virtual void vf102();
    virtual void vf103();
    virtual void vf104();
    virtual void vf105();
    virtual void vf106();
    virtual void vf107();
    virtual void vf108();
    virtual void vf109();
    virtual void vf110();
    virtual void vf111();
    virtual void vf112();
    virtual void vf113();
    virtual void vf114();

    unsigned int __thiscall NiDX9Renderer_GetMaxBuffersPerRenderTargetGroup();
    void DrawPartition(NiGeometryBufferData*, const NiSkinPartition::Partition*, NiGeometryData*);
    bool NiDX9Renderer_IsHardwareSkinned(void* geometry, int flag);
    bool NiDX9Renderer_IsHardwareSkinned(void* geometry, void* shader);
    void DrawStrip(void* geometry, unsigned int geometryData, unsigned int skinInstance,
                   void* transform, void* bound);
    void DrawStrip(Geometry* geometry, Flags* flags, Shape* shape, void* context, Color* color);
    void DrawMesh(void* geometry, unsigned int geometryData, unsigned int skinInstance,
                  void* transform, void* bound, unsigned int flags);
    void DrawMesh(Mesh* mesh, unsigned int geometryData, unsigned int skinInstance,
                  void* transform, void* bound, Batch* batch);
    void DrawMesh(int geometry, int geometryData, int skinInstance,
                  LocalTransform* transform, Bound* bound, void* batch);

    unsigned char _undescribed_280[8];
    IDirect3DDevice9* pD3DDevice;
    unsigned char _undescribed_28C[828];
    int eDevType;
    unsigned char _undescribed_5CC[20];
    unsigned char aucBackgroundColor[4];
    float fDepthClear;
    unsigned int uiStencilClear;
    unsigned int uiFlags;
    unsigned char _undescribed_5F0[0x44];
    NiPoint3 cameraRight;     // 0x634
    NiPoint3 cameraUp;        // 0x640
    NiPoint3 screenRight;     // 0x64c
    NiPoint3 screenUp;        // 0x658
    unsigned char _undescribed_664[0x20];
    float cameraNear;         // 0x684
    float cameraDepthRange;   // 0x688
    unsigned char _undescribed_68C[0x70];
    bool m_deviceLost = false; // 0x6fc
    unsigned char _undescribed_6FD[0x187];
    NiRenderTargetGroup* pDefaultRenderTargetGroup;
    NiRenderTargetGroup* pCurrentRenderTargetGroup;
    unsigned char _undescribed_88C[20];
    unsigned int uiMaxBuffersPerRenderTargetGroup;
    bool bIndependentBufferBitDepths;
    unsigned char _undescribed_8A5[7];
    NiD3DGeometryGroupManager* pGeometryGroupManager;
    // PC 0xe73557..0xe73575 creates groups in UNSHARED, DYNAMIC order.
    NiGeometryGroup* pUnsharedGeometryGroup = nullptr;
    NiGeometryGroup* pDynamicGeometryGroup = nullptr;
    NiDX9RenderState* pRenderState;
    unsigned char _undescribed_8BC[12];
    NiDX9LightManager* pLightManager;
    unsigned char _undescribed_8CC[0x40];
    NiTPointerList<NiD3DShaderInterface*> m_kShaderList{}; // PC +90C, borrowed entries
    unsigned char _undescribed_918[0x68];
    float kD3DView[16];
    float kD3DProj[16];
    float kD3DViewProj[16];
    float kD3DInvView[16];
    unsigned char _undescribed_A80[0x50];
    bool bVerticalDisplay;
    unsigned char _undescribed_AD1[175];

private:
    // Keep the D3D9 SDK declarations out of the original renderer unit.
    void ApplyCameraView();
    void ApplyCameraProjection();
    void UpdateViewProjection();
    void ApplyCameraViewport(const NiRect<float>* viewport, unsigned width, unsigned height);
    void SetCameraRange(float nearPlane, float farPlane);
};
