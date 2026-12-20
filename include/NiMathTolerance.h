#pragma once

// The PC compares against the exact widened float at 01017cf8. A double
// literal 1e-6 would instead raise the threshold by a small amount.
namespace FnvMath
{
    constexpr float zeroTolerance = 1.0e-6f; // 010959f4
    constexpr double wideZeroTolerance = static_cast<double>(zeroTolerance);
}
