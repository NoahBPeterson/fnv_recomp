// x86 camera ABI test. No window, graphics hardware or running game.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "fnv_x64.h"
#include "fnv_dx9_render_state.h"
#include "fnv_dx9_default_view.h"
#include "NiRenderer.h"
#include "NiDX9Renderer.h"
#include "NiRenderTargetGroup.h"
#include "NiCamera.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "renderer_camera_bodies.inl"

#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 with assertions enabled
#endif

namespace
{
NiRenderer* renderer;
NiCamera* camera;
const NiRect<float>* requested;
unsigned cameras, screens;

// __fastcall consumes ECX as this and ignores EDX; all other arguments
// must arrive on the stack in the original __thiscall order.
void __fastcall recordCamera(NiRenderer* self, void*, const NiPoint3& position,
                             const NiPoint3& direction, const NiPoint3& up,
                             const NiPoint3& right, const NiFrustum& frustum,
                             const NiRect<float>& viewport)
{
    assert(self == renderer);
    assert(&position == &camera->m_kWorld.m_Translate);
    assert(position.x == 21 && position.y == 22 && position.z == 23);
    assert(direction.x == 1 && direction.y == 4 && direction.z == 7);
    assert(up.x == 2 && up.y == 5 && up.z == 8);
    assert(right.x == 3 && right.y == 6 && right.z == 9);
    assert(&frustum == &camera->m_kViewFrustum);
    assert(&viewport == &camera->m_kPort);
    ++cameras;
}

void __fastcall recordScreen(NiRenderer* self, void*, const NiRect<float>* viewport)
{
    assert(self == renderer && requested == viewport);
    ++screens;
}
}

// Record only the two external endpoints: the current target and D3D device.
// Dispatch goes through the game's camera wrappers and actual DX9 bodies.
namespace
{
D3DMATRIX viewSent, projSent;
D3DVIEWPORT9 vpSent;
unsigned handled;
unsigned dimensions;
IDirect3DDevice9* observedDevice;
NiRenderTargetGroup* observedGroup;

HRESULT __stdcall setTransform(IDirect3DDevice9* self, D3DTRANSFORMSTATETYPE state, const D3DMATRIX* data)
{
    assert(self == observedDevice);
    if (handled == 0)
    {
        assert(state == D3DTS_VIEW);
        viewSent = *data;
    }
    else
    {
        assert(handled == 1 && state == D3DTS_PROJECTION);
        projSent = *data;
    }
    ++handled;
    return S_OK;
}

HRESULT __stdcall setViewport(IDirect3DDevice9* self, const D3DVIEWPORT9* viewport)
{
    assert(self == observedDevice && handled == 2 && dimensions == 2);
    vpSent = *viewport;
    ++handled;
    return S_OK;
}

unsigned __fastcall width(NiRenderTargetGroup* self, void*, unsigned index)
{
    assert(self == observedGroup && !index && !dimensions);
    ++dimensions;
    return 640;
}

unsigned __fastcall height(NiRenderTargetGroup* self, void*, unsigned index)
{
    assert(self == observedGroup && !index && dimensions == 1);
    ++dimensions;
    return 480;
}

void __fastcall dxCamera(NiDX9Renderer* self, void*, const NiPoint3& position, const NiPoint3& direction,
                         const NiPoint3& up, const NiPoint3& right, const NiFrustum& f, const NiRect<float>& port)
{
    self->NiDX9Renderer::SetupCamera(position, direction, up, right, f, port);
}

void __fastcall dxScreen(NiDX9Renderer* self, void*, const NiRect<float>* port)
{
    self->NiDX9Renderer::SetupScreenSpaceCamera(port);
}

void checkDX9()
{
    alignas(NiDX9Renderer) unsigned char record[sizeof(NiDX9Renderer)]{};
    alignas(NiRenderTargetGroup) unsigned char target[sizeof(NiRenderTargetGroup)]{};
    auto* dx = reinterpret_cast<NiDX9Renderer*>(record);
    void* methods[101]{};
    methods[99] = reinterpret_cast<void*>(dxCamera);
    methods[100] = reinterpret_cast<void*>(dxScreen);
    void** table = methods;
    std::memcpy(record, &table, sizeof(table));

    void* deviceSlots[48]{};
    deviceSlots[44] = reinterpret_cast<void*>(setTransform);
    deviceSlots[47] = reinterpret_cast<void*>(setViewport);
    void** device = deviceSlots;
    observedDevice = reinterpret_cast<IDirect3DDevice9*>(&device);
    FnvStartup::DX9RenderState state(*observedDevice);
    dx->pRenderState = &state;
    dx->pD3DDevice = observedDevice;
    void* targetSlots[37]{};
    targetSlots[35] = reinterpret_cast<void*>(width);
    targetSlots[36] = reinterpret_cast<void*>(height);
    table = targetSlots;
    std::memcpy(target, &table, sizeof(table));
    observedGroup = reinterpret_cast<NiRenderTargetGroup*>(target);
    dx->pCurrentRenderTargetGroup = observedGroup;
    dx->m_eFrameState = 1;
    dx->m_bRenderTargetGroupActive = true;

    auto& f = camera->m_kViewFrustum;
    f.left = -1;
    f.right = 3;
    f.bottom = -4;
    f.top = 2;
    f.nearPlane = 2;
    f.farPlane = 10;
    f.ortho = false;
    const float basis[] = {1,0,0,0,1,0,0,0,1};
    std::memcpy(camera->m_kWorld.m_Rotate.m_pEntry, basis, sizeof(basis));
    camera->m_kPort = {0.25f, 0.75f, 0.75f, 0.25f};
    assert(!dx->NiDX9Renderer::GetLeftRightSwap());
    dx->SetCurrentCamera(camera);
    assert(handled == 3 && viewSent._13 == 1 && viewSent._22 == 1 && viewSent._31 == 1);
    assert(viewSent._41 == 0 && viewSent._42 == 0 && viewSent._43 == 0);
    assert(DAT_011f474c.x == 21 && DAT_011f474c.y == 22 && DAT_011f474c.z == 23);
    assert(projSent._11 == 0.5f && projSent._31 == -0.5f && projSent._32 == 1.0f / 3);
    assert(projSent._33 == 1.25f && projSent._34 == 1 && projSent._43 == -2.5f && projSent._44 == 0);
    assert(vpSent.X == 160 && vpSent.Y == 120 && vpSent.Width == 320 && vpSent.Height == 240);
    assert(vpSent.MinZ == 0 && vpSent.MaxZ == 1);
    assert(dx->kD3DViewProj[0] == -0.5f && dx->kD3DViewProj[8] == 0.5f);
    assert(dx->cameraNear == 2 && dx->cameraDepthRange == 8 && dx->cameraRight.z == 1 && dx->screenUp.y == 1);
    assert(state.GetCameraRange().nearPlane == 2 && state.GetCameraRange().farPlane == 10 && state.GetCameraRange().depth == 8);

    f.ortho = true;
    assert(dx->NiDX9Renderer::SetLeftRightSwap(true) && dx->NiDX9Renderer::GetLeftRightSwap());
    handled = dimensions = 0;
    dx->SetCurrentCamera(camera);
    assert(handled == 3 && projSent._11 == -0.5f && projSent._41 == 0.5f && projSent._42 == 1.0f / 3);
    assert(projSent._33 == 0.125f && projSent._34 == 0 && projSent._43 == -0.25f && projSent._44 == 1);
    assert(dx->NiDX9Renderer::SetLeftRightSwap(false));
    float saved[16];
    std::memcpy(saved, dx->kD3DViewProj, sizeof(saved));
    handled = dimensions = 0;
    dx->SetScreenSpaceCameraData(nullptr);
    assert(handled == 3 && vpSent.X == 0 && vpSent.Y == 0 && vpSent.Width == 640 && vpSent.Height == 480);
    assert(viewSent._22 == -1 && viewSent._41 == -0.5f && viewSent._42 == 0.5f && viewSent._43 == 1);
    assert(dx->kD3DInvView[12] == 0.5f && dx->kD3DInvView[14] == -1);
    assert(dx->cameraRight.x == 1 && dx->screenUp.y == -1 && dx->cameraDepthRange == 9999);
    assert(projSent._41 == -1.0f/640 && projSent._42 == 1.0f/480 && projSent._43 == -1.0f/9999);
    assert(!std::memcmp(saved, dx->kD3DViewProj, sizeof(saved)) && DAT_011f474c.x == 21);
    assert(state.GetCameraRange().nearPlane == 1 && state.GetCameraRange().farPlane == 10000);
    handled = dimensions = 0;
    dx->SetScreenSpaceCameraData(&camera->m_kPort);
    assert(handled == 3 && vpSent.X == 160 && vpSent.Y == 120 && vpSent.Width == 320 && vpSent.Height == 240);

    // Water clip normal +Z becomes +X. For height=3 and camera.z=23,
    // plane=(1,0,0,20), perspective corner=(2,0,1,0.1).
    f.ortho = false;
    DAT_0126efd1 = 1;
    DAT_0126efd4 = 3;
    handled = dimensions = 0;
    dx->SetCurrentCamera(camera);
    assert(handled == 3 && viewSent._41 == -23 && viewSent._42 == -22 && viewSent._43 == -21);
    assert(dx->kD3DInvView[12] == 21 && dx->kD3DInvView[13] == 22 && dx->kD3DInvView[14] == 23);
    assert(DAT_011f474c.x == 0 && DAT_011f474c.y == 0 && DAT_011f474c.z == 0);
    assert(projSent._13 == 0.25f && projSent._23 == 0 && projSent._33 == 0 && projSent._43 == 5);
    DAT_011a9604 = false;
    handled = dimensions = 0;
    dx->SetCurrentCamera(camera);
    assert(handled == 3 && viewSent._41 == 0 && DAT_011f474c.z == 23);
    assert(std::fabs(projSent._13 - 1.0f / 1.7f) < 1e-6f);
    assert(std::fabs(projSent._43 + 3.0f / 1.7f) < 1e-6f);

    dx->m_deviceLost = true;
    handled = dimensions = 0;
    dx->SetCurrentCamera(camera);
    dx->SetScreenSpaceCameraData(nullptr);
    assert(!handled && !dimensions && state.GetCameraRange().nearPlane == 2);
}
}

int main()
{
    // Synthetic records at the PC offsets, with no live renderer or scene.
    alignas(NiRenderer) unsigned char device[sizeof(NiRenderer)]{};
    alignas(NiCamera) unsigned char view[sizeof(NiCamera)]{};
    renderer = reinterpret_cast<NiRenderer*>(device);
    camera = reinterpret_cast<NiCamera*>(view);
    void* slots[101]{};
    slots[99] = reinterpret_cast<void*>(recordCamera);
    slots[100] = reinterpret_cast<void*>(recordScreen);
    void** table = slots;
    std::memcpy(device, &table, sizeof(table));
    const float axes[] = {1,2,3,4,5,6,7,8,9};
    const float eye[] = {21,22,23};
    std::memcpy(view + 0x68, axes, sizeof(axes));
    std::memcpy(view + 0x8c, eye, sizeof(eye));
    NiRect<float> port{};
    for (int frame = -1; frame <= 3; ++frame)
    {
        for (int active = 0; active < 2; ++active)
        {
            renderer->m_eFrameState = frame;
            renderer->m_bRenderTargetGroupActive = active != 0;
            const unsigned dispatch = active && (frame == 1 || frame == 2);
            cameras = screens = 0;
            renderer->SetCurrentCamera(camera);
            assert(cameras == dispatch && screens == 0);
            requested = &port;
            renderer->SetScreenSpaceCameraData(&port);
            assert(screens == dispatch);
            requested = nullptr;
            renderer->SetScreenSpaceCameraData(nullptr);
            assert(screens == dispatch * 2 && cameras == dispatch);
        }
    }
    checkDX9();
    std::puts("Win32 camera dispatch passed: frame/target gates, world axes, DX9 matrices, viewports, water clipping, device loss");
}
