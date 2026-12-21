// Compile twice: a reader that cannot see Probe's lifetime methods and an
// owner that uses the normal Gamebryo inline bodies. Both use the same class.
#ifdef TEST_READ_ONLY
#define FNV64_NIPOINTER_INLINE_READS
#define FNV64_NIPOINTER_COMPARE_DECLS
#else
#define FNV64_NIPOINTER_INLINE_BODIES
#endif
#include "NiPointer.h"

class Probe;
static_assert(sizeof(NiPointer<Probe>) == sizeof(Probe*));
Probe* convert(const NiPointer<Probe>&);
Probe* arrow(const NiPointer<Probe>&);

#ifdef TEST_READ_ONLY
Probe* convert(const NiPointer<Probe>& p) { return p; }
Probe* arrow(const NiPointer<Probe>& p) { return p.operator->(); }
#else
#include <cassert>

class Probe
{
public:
    int holds = 0;
    int releases = 0;
    void IncRefCount() { ++holds; }
    void DecRefCount() { ++releases; }
};

int main()
{
    Probe a, b;
    {
        NiPointer<Probe> p;
        assert(!convert(p) && !arrow(p));
        p = &a;
        assert(convert(p) == &a && arrow(p) == &a);
        assert(a.holds == 1 && a.releases == 0);
        p = &b;
        assert(convert(p) == &b && arrow(p) == &b);
        assert(a.holds == 1 && a.releases == 1);
        assert(b.holds == 1 && b.releases == 0);
    }
    assert(b.holds == 1 && b.releases == 1);
}
#endif
