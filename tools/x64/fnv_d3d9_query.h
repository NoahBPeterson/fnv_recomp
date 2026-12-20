#pragma once

#include <d3d9.h>

// BSOcclusionQuery contains one COM pointer (PC 0x00c4ecf0). Keep
// creation, Issue, GetData and Release typed at the native console boundary.
class RenderQuery {
public:
    explicit RenderQuery(IDirect3DDevice9* device) noexcept
    {
        if (device)
            device->CreateQuery(D3DQUERYTYPE_OCCLUSION, &query);
    }
    ~RenderQuery()
    {
        if (query)
            query->Release();
    }
    RenderQuery(const RenderQuery&) = delete;
    RenderQuery& operator=(const RenderQuery&) = delete;
    bool Valid() const noexcept { return query != nullptr; }
    HRESULT Begin() noexcept { return query ? query->Issue(D3DISSUE_BEGIN) : D3DERR_INVALIDCALL; }
    HRESULT End() noexcept { return query ? query->Issue(D3DISSUE_END) : D3DERR_INVALIDCALL; }
    // Preserve S_FALSE (pending) separately from both S_OK and device errors.
    HRESULT GetData(unsigned int& samples, bool flush) noexcept
    {
        return query ? query->GetData(&samples, sizeof(samples), flush ? D3DGETDATA_FLUSH : 0) : D3DERR_INVALIDCALL;
    }
    bool GetResult(unsigned int& samples, bool flush) noexcept
    {
        return GetData(samples, flush) == S_OK;
    }

private:
    IDirect3DQuery9* query = nullptr;
};
