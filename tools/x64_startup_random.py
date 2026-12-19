"""Build one copy of the matching random helpers for the native link."""


def port_random(source, path):
    if path in (
        'src/gamebryo2.2/corelibs/niparticle/nipsysemitter.cpp',
        'src/gamebryo2.2/corelibs/niparticle/nipsysspawnmodifier.cpp',
    ):
        # These helpers use the CRT sequence, not the game's BSRandom.
        # Keep them private so a name match cannot change either sequence.
        source = source.replace('RandomFloat0To1()', 'ParticleRandomUnit()')
        source = source.replace('inline float ParticleRandomUnit()', 'static inline float ParticleRandomUnit()')
        if path.endswith('/nipsysemitter.cpp'):
            # The matching recipe binds 0x00ecadb8 to the original CRT rand.
            source = source.replace('extern int __cdecl FUN_00ecadb8();\n', '')
            source = source.replace('FUN_00ecadb8()', 'std::rand()')
            source = '#include <cstdlib>\n' + source
        return source
    if path == 'src/bscore/bsrandom_h_unit.cpp':
        # This matching-only unit emits another copy of bsrandom.inl.
        # The native build emits those definitions from bsrandom.cpp.
        return source.replace('#include "bsrandom.inl"', '#include "bsrandom.h"')
    if path == 'src/bscore/bsrandom.inl':
        # Callers outside this translation unit need a single external body.
        return source.replace('inline MersenneTwister* MersenneTwister::GetRandomGenerator()',
                              'MersenneTwister* MersenneTwister::GetRandomGenerator()')
    if path != 'src/bscore/bsrandom.cpp':
        return source
    start = source.index('namespace {\n// The game\'s consumer translation units')
    end = source.index('// @fnv 0x00aa5140', start)
    source = source[:start] + source[end:]
    # The PC generator's stored words are 32-bit on both architectures.
    # Verified twist constants from 0x011ac3b0; no retail data pointer.
    source = source.replace('    unsigned int y;\n',
                            '    constexpr unsigned int twistMask[] = {0, 0x9908b0dfu};\n'
                            '    unsigned int y;\n')
    source = source.replace('DAT_011ac3b0[y & 1]', 'twistMask[y & 1]')
    return source + '''
// PC 0x00476be0: an unbounded draw uses the full 32-bit mask.
unsigned int MersenneTwister::GetRandomUInt()
{
    return GetRandomUInt(0xffffffffu);
}

// PC 0x00476b90: scale one draw before rounding to float.
float MersenneTwister::Float(float lo, float hi)
{
    const auto value = GetRandomUInt();
    const double span = static_cast<double>(hi) - static_cast<double>(lo);
    return static_cast<float>(value * span / 4294967296.0 + lo);
}
'''
