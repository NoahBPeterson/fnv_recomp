// The render service is the only local-map substitute. This exercises the
// game's output handoff and real NiPointer releases, not map rendering.
#include "NiRenderedTexture.h"
#include "BSRenderedTexture.h"
#include "TESObjectCELL.h"
#include "local_map_bodies.inl"

static_assert(offsetof(BSRenderedTexture, spTexture) == 0x30 && sizeof(BSRenderedTexture) == 0x40);
static BSRenderedTexture* mapResult;
static unsigned mapRenders;

void TESObjectCELL::TakeExteriorLocalMapPicture(NiPointer<BSRenderedTexture>& result)
{
    ++mapRenders;
    result = mapResult;
}

static void CheckLocalMapHandoff()
{
    Storage<TESObjectCELL> cell;
    Storage<BSRenderedTexture> target;
    Storage<NiRenderedTexture> images[4];
    mapResult = target.get();
    mapResult->IncRefCount();
    for (unsigned i = 0; i < 4; ++i) {
        images[i].get()->IncRefCount();
        mapResult->spTexture[i] = images[i].get();
    }

    NiPointer<NiTexture> picked(images[2].get());
    cell.get()->cCellFlags = 1;
    cell.get()->GetExteriorLocalMapTexture(picked);
    assert(!picked.m_pObject && !mapRenders && mapResult->GetRefCount() == 1);
    for (auto& image : images) assert(image.get()->GetRefCount() == 2);

    cell.get()->cCellFlags = 2;
    cell.get()->GetExteriorLocalMapTexture(picked);
    assert(mapRenders == 1 && mapResult->GetRefCount() == 1);
    assert(picked.m_pObject == images[0].get());
    for (unsigned i = 0; i < 4; ++i) {
        assert(!mapResult->GetTexture(i));
        assert(images[i].get()->GetRefCount() == (i ? 1u : 2u));
    }
    cell.get()->GetExteriorLocalMapTexture(picked);
    assert(!picked.m_pObject && mapRenders == 2 && images[0].get()->GetRefCount() == 1);
    mapResult = nullptr;
    std::puts("Win32 exterior map: interior skip, retained slot zero, four releases and empty result passed");
}
