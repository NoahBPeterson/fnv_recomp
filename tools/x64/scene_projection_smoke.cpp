#include "fnv_scene_projection.h"
#include <cstdio>
#include <limits>

namespace {
bool Close(float a, float b) { return std::fabs(a - b) < 0.00001f; }
}

int main()
{
    static_assert(sizeof(void*) == 8, "AMD64 test");
    static_assert(sizeof(NiFrustum) == 28, "frustum contains no native pointers");
    NiFrustum world{}, menu{}, standard{};
    using FnvStartup::BuildSceneFrustum;
    if (!BuildSceneFrustum(world, 75.0f, 5.0f, 10240.0f, 1920.0f, 1080.0f, false) ||
        !BuildSceneFrustum(menu, 75.0f, 5.0f, 20480.0f, 1920.0f, 1080.0f, true) ||
        !BuildSceneFrustum(standard, 75.0f, 5.0f, 10240.0f, 640.0f, 480.0f, false))
        return 1;
    if (!Close(standard.right, menu.right) || !Close(standard.top, world.top) ||
        !Close(world.right, 1.02310265f) || !Close(world.top, 0.57549524f) ||
        !Close(menu.top, 0.43162143f) || !Close(world.left, -world.right) ||
        !Close(menu.bottom, -menu.top) || world.nearPlane != 5.0f || world.farPlane != 10240.0f ||
        menu.farPlane != 20480.0f || world.ortho || menu.ortho)
        return 2;
    NiFrustum invalid = world;
    if (BuildSceneFrustum(invalid, 180.0f, 5.0f, 10240.0f, 640.0f, 480.0f, false) ||
        BuildSceneFrustum(invalid, 75.0f, 5.0f, 4.0f, 640.0f, 480.0f, false) ||
        BuildSceneFrustum(invalid, 75.0f, 5.0f, 10240.0f, 0.0f, 480.0f, false) ||
        BuildSceneFrustum(invalid, 75.0f, 5.0f, 10240.0f, 640.0f, std::numeric_limits<float>::infinity(), false) ||
        invalid.farPlane != world.farPlane || invalid.right != world.right)
        return 3;
    std::puts("Scene projection: original 4:3/world/menu aspect rules and invalid inputs passed.");
    return 0;
}
