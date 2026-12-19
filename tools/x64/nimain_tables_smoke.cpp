// Link the actual NiMain trig and shader-table initializers, not test copies.
#include <cmath>
#include <cstdio>

extern float DAT_011f52e0[512], DAT_011f4ae0[512];
extern unsigned char DAT_011f5fb4[], DAT_011f6000, DAT_011f6001;
extern unsigned short DAT_011f5f7c[];
extern unsigned DAT_011f5fc4[], DAT_011f5f90[];
void InitTrigTables();
void NiShaderConstantMapEntry__SDMInit();

int main()
{
    for (unsigned iteration = 0; iteration < 2; ++iteration) {
        InitTrigTables();
        NiShaderConstantMapEntry__SDMInit();
        if (!DAT_011f6000 || !DAT_011f6001)
            return 1;
        for (unsigned i = 0; i < 14; ++i)
            if (DAT_011f5fb4[i] != i || DAT_011f5fc4[i] != i)
                return 2;
        for (unsigned i = 0; i < 9; ++i)
            if (DAT_011f5f7c[i] != i * 256 || DAT_011f5f90[i] != i)
                return 3;
        for (unsigned i = 0; i < 512; ++i) {
            const double angle = i * std::acos(-1.0) / 256;
            // Repeated float angle additions in the PC routine accumulate
            // a small drift. Compare to the ideal circle within that drift.
            if (!(std::abs(DAT_011f52e0[i] - std::sin(angle)) < 0.00003 &&
                  std::abs(DAT_011f4ae0[i] - std::cos(angle)) < 0.00003))
                return 4;
        }
        DAT_011f52e0[128] = DAT_011f4ae0[256] = 0;
        DAT_011f5fc4[8] = DAT_011f5f7c[5] = 0;
        DAT_011f6000 = DAT_011f6001 = 0;
    }
    std::printf("%zu-bit: 512 trig pairs, 14 shader attributes, 9 object mappings and reinitialization passed.\n",
                sizeof(void*) * 8);
}
