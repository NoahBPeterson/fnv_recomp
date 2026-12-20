#pragma once

#include <cstdlib>
#include "NiTimeController.h"

// The PC base has a pure target-test slot. Tests of unrelated base
// operations must not turn an unexpected call into an accepted target.
template<class Base = NiTimeController>
struct ControllerFixture : Base
{
    using Base::Base;
    bool TargetIsRequiredType() const override { std::abort(); }
};
