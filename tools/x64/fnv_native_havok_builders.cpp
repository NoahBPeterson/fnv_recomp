#include "fnv_native_havok_builders.h"
#include "fnv_native_havok_ref.h"

#include <mutex>
#include <stdexcept>
#include <utility>

namespace {
using namespace FnvHavok;

class BuilderEntries final : public hkReferencedObject {
public:
    void Add(int shapeType, UserBuilder builder)
    {
        if (!builder)
            throw std::invalid_argument("Havok user builder requires a callback");
        std::lock_guard<std::mutex> lock(guard_);
        entries_.push_back({shapeType, std::move(builder)});
    }

    void Dispatch(int shapeType, const UserBuildArguments& args) const
    {
        // Order and multiple callbacks for a matching type are retail
        // behavior. Snapshot so registration cannot invalidate dispatch.
        std::vector<UserBuilder> callbacks;
        {
            std::lock_guard<std::mutex> lock(guard_);
            for (const auto& entry : entries_)
                if (entry.type == shapeType)
                    callbacks.push_back(entry.builder);
        }
        for (const auto& callback : callbacks)
            callback(args);
    }

private:
    struct Entry { int type; UserBuilder builder; };
    mutable std::mutex guard_;
    std::vector<Entry> entries_;
};

BuilderEntries* shapeBuilders = nullptr;
BuilderEntries* convexRadiusBuilders = nullptr;

BuilderEntries& BuilderFor(UserBuilderKind kind)
{
    auto* instance = kind == UserBuilderKind::ShapeDisplay ? shapeBuilders :
                     kind == UserBuilderKind::ConvexRadius ? convexRadiusBuilders : nullptr;
    if (!instance)
        throw std::logic_error("Havok user-shape builder is not initialized");
    return *instance;
}
}

void FnvHavok::AddUserBuilder(UserBuilderKind kind, int shapeType, UserBuilder builder)
{
    BuilderFor(kind).Add(shapeType, std::move(builder));
}

void FnvHavok::DispatchUserBuilders(UserBuilderKind kind, int shapeType, const UserBuildArguments& args)
{
    BuilderFor(kind).Dispatch(shapeType, args);
}

hkReferencedObject* FnvHavok::CreateUserShapeDisplayBuilder() { return Own(new BuilderEntries); }
hkReferencedObject* FnvHavok::CreateUserConvexRadiusBuilder() { return Own(new BuilderEntries); }
void FnvHavok::PublishUserShapeDisplayBuilder(hkReferencedObject* node) noexcept
{
    shapeBuilders = static_cast<BuilderEntries*>(node);
}
void FnvHavok::PublishUserConvexRadiusBuilder(hkReferencedObject* node) noexcept
{
    convexRadiusBuilders = static_cast<BuilderEntries*>(node);
}
