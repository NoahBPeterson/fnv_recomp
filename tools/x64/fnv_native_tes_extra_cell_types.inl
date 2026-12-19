// These entries only hold non-owning pointers.
#include "ExtraCellWaterType.h"

ExtraCellImageSpace::~ExtraCellImageSpace() = default;
ExtraCellWaterType::ExtraCellWaterType() : BSExtraData(3), pWater(nullptr) {}
