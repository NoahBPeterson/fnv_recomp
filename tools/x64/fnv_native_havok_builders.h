#pragma once

#include "hkReferencedObject.h"

#include <functional>
#include <vector>

namespace FnvHavok {
enum class UserBuilderKind { ShapeDisplay, ConvexRadius };

// The two display receivers are still private to their matching units.
// RegisterUserBuilder binds a single exact signature at the boundary and
// reconstructs it before invoking the callback. No narrowing to a DWORD.
struct UserBuildArguments {
    const void* shape;
    const void* transform;
    void* output;
    void* receiver;
};

using UserBuilder = std::function<void(const UserBuildArguments&)>;
void AddUserBuilder(UserBuilderKind, int shapeType, UserBuilder);
void DispatchUserBuilders(UserBuilderKind, int shapeType, const UserBuildArguments&);

template<class Shape, class Transform, class Output, class Receiver>
void RegisterUserBuilder(UserBuilderKind kind, int shapeType,
                         void (*callback)(const Shape*, const Transform*, Output*, Receiver*))
{
    if (!callback) {
        AddUserBuilder(kind, shapeType, {});
        return;
    }
    AddUserBuilder(kind, shapeType, [callback](const UserBuildArguments& args) {
        callback(static_cast<const Shape*>(args.shape), static_cast<const Transform*>(args.transform),
                 static_cast<Output*>(args.output), static_cast<Receiver*>(args.receiver));
    });
}

hkReferencedObject* CreateUserShapeDisplayBuilder();
hkReferencedObject* CreateUserConvexRadiusBuilder();
void PublishUserShapeDisplayBuilder(hkReferencedObject*) noexcept;
void PublishUserConvexRadiusBuilder(hkReferencedObject*) noexcept;
}
