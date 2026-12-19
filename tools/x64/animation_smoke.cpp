#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "BSSimpleList.h"
#include "fnv_bsa_hash.h"
#include "fnv_file_finder.h"
#include "fnv_native_animation.h"
#include "fnv_animation_paths.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nirefobject.inl"

void ArchiveManager_Init(bool, const char*, const char*, unsigned);
void ArchiveManager_SetInvalidation(bool, const char*);
void SetRetainStringAndOffsetTables(int, int, int);
void ClearArchiveTables();
bool CheckWorldLoading(const char* archivePath);

namespace {
using namespace FnvStartup;
using Names = std::vector<std::string>;
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "Animation check failed at %d: %s\n", __LINE__, #condition); return 1; \
} } while (0)

void Touch(const std::filesystem::path& path)
{
    auto file = "Data/Meshes" / path;
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file) << "test";
}

Names Take(AnimationFiles* list)
{
    std::unique_ptr<AnimationFiles, decltype(&FreeAnimationList)> owner(list, &FreeAnimationList);
    Names names;
    while (list && list->m_item)
    {
        names.push_back(BsaNormalize(list->m_item));
        delete[] list->m_item;
        list->RemoveHead();
    }
    return names;
}

Names Read(const char* model, int group, bool base = false)
{
    return Take(BuildKFFileList(model, true, base, group));
}

// Include separators so two different sequences cannot produce the same
// byte stream just by splitting a filename at a different position.
std::uint32_t OrderedDigest(const Names& names)
{
    std::uint32_t hash = 2166136261u;
    for (const auto& name : names)
    {
        for (unsigned char byte : name)
            hash = (hash ^ byte) * 16777619u;
        hash *= 16777619u;
    }
    return hash;
}
}

int main(int argc, char** argv)
{
    constexpr auto first = "Player/First/Skeleton.nif";
    constexpr auto model = "Player/Model/Body.nif";
    CHECK(AnimationSectionName(nullptr, 5).empty());
    CHECK(AnimationSectionName("Idle", 6).empty());
    CHECK(AnimationSectionName("Dir_A\\Sub\\Idle", 5) == "\\IdleUp");
    CHECK(AnimationSectionName("Dir_A\\Sub\\Idle_1_Slow", 6) == "\\IdleDown_1_Slow");
    CHECK(AnimationSectionName("Dir_A\\Sub\\Idle_1_Slow", 4) == "\\Idle_1_Slow");
    CHECK(AnimationSectionName(("Root\\" + std::string(300, 'a')).c_str(), 6) ==
          "\\" + std::string(300, 'a') + "Down");
    CHECK(InitializeFileFinder(".", 0, false));
    ArchiveManager_Init(false, "", "", 0x200000);
    CreateIdleAnimationManager();
    CHECK(!BuildKFFileList(nullptr, true, false, 0));
    CHECK(!BuildKFFileList("bare.nif", true, false, 0));
    CHECK(!BuildKFFileList("../out/test.nif", true, false, 0));
    CHECK(!BuildKFFileList("C:\\player\\test.nif", true, false, 0));
    CHECK(!BuildKFFileList((std::string(260, 'X') + "/test.nif").c_str(), true, false, 0));
    CHECK(!BuildKFFileList(first, true, false, 13));
    PreloadPlayerAnimations(nullptr, nullptr);

    for (auto file : {"Idle.kF", "paSnEaK1HPpose.KF", "1HPLeft.kf", "Fly2HAJump.kf",
                      "Locomotion/Walk.kf", "Locomotion/Hurt/Limp.KF", "Locomotion/Toddler/Small.kf",
                      "Locomotion/Female/A.kf", "Locomotion/Male/B.kf", "Fake.kf.bak", "IdleAnims/Skip.kf"})
        Touch(std::filesystem::path("Player/First") / file);
    Touch("Player/Model/Locomotion/Child/Grow.kf");
    Touch("Player/Model/Locomotion/Child/1HPGrow.kf");
    Touch("Player/Model/Locomotion/Child/Swim1LMpose.kf");
    const int context = FnvMemory::Context();
    PreloadPlayerAnimations(first, model);
    CHECK(FnvMemory::Context() == context);
    CHECK(Read(first, 0).size() == 3);
    CHECK(Read(first, 4) == Names{"player\\first\\pasneak1hppose.kf"});
    CHECK(Read(first, 4, true).size() == 4);
    CHECK(Read(first, 6) == Names{"player\\first\\fly2hajump.kf"});
    CHECK(Read(first, 12).size() == 5);
    CHECK(Read("Player/First/Locomotion/Hurt/IdleAnims", 0).size() == 1);
    CHECK(Read("Player/Model/Locomotion/Child/IdleAnims", 11) ==
          Names{"player\\model\\locomotion\\child\\swim1lmpose.kf"});

    const auto female = Take(PlayerAnimationList(first, true, true));
    CHECK(female.size() == 7 && female[0] == "player\\first\\locomotion\\female\\a.kf" &&
          female[1] == "player\\first\\locomotion\\toddler\\small.kf");
    auto* pending = PlayerAnimationList(first, false, false);
    Touch("Player/First/New.kf");
    PreloadPlayerAnimations("PLAYER\\FIRST\\skeleton.NIF", model);
    CHECK(Read(first, 0).size() == 3);
    RebuildAnimationLists();
    CHECK(Read(first, 0).size() == 4);
    DestroyIdleAnimationManager();
    auto male = Take(pending);
    CHECK(male.size() == 6 && male[0] == "player\\first\\locomotion\\male\\b.kf");
    CreateIdleAnimationManager();
    CHECK(Read(first, 4).size() == 6);
    CHECK(Read(first, 4).size() == 1);
    DestroyIdleAnimationManager();
    std::puts("Animation cache: paths, groups, independent queue, rebuild and shutdown passed.");
    CHECK(CheckWorldLoading(nullptr));

    if (argc == 2)
    {
        const auto archive = std::filesystem::path(argv[1]) / "Data/Fallout - Meshes.bsa";
        ArchiveManager_Init(true, "", "", 0x200000);
        SetRetainStringAndOffsetTables(1, 1, 1);
        CHECK(MountArchiveFile(archive.string().c_str()));
        const char* skeleton = "Characters\\_1stPerson\\Skeleton.NIF";
        const auto names = FindAnimationFiles("Characters\\_1stPerson");
        CHECK(!names.empty());
        CHECK(CheckWorldLoading(names.front().c_str()));
        CHECK(FindAnimationFiles("Player\\First").empty());
        CreateIdleAnimationManager();
        PreloadPlayerAnimations(skeleton, nullptr);
        auto all = Read(skeleton, 12);
        CHECK(all.size() >= names.size());
        for (const auto& file : names)
            CHECK(std::count(all.begin(), all.end(), BsaNormalize(file)) == 1);
        Touch(names.front());
        Touch("Characters/_1stPerson/LooseOnly.kf");
        ArchiveManager_SetInvalidation(true, "");
        RebuildAnimationLists();
        const auto merged = Read(skeleton, 12);
        CHECK(merged.size() == all.size() + 1);
        CHECK(std::count(merged.begin(), merged.end(), BsaNormalize(names.front())) == 1);
        CHECK(std::count(merged.begin(), merged.end(), "characters\\_1stperson\\looseonly.kf") == 1);
        std::printf("Meshes BSA: %zu first-person files; %zu with locomotion; %zu after loose merge.\n",
                    names.size(), all.size(), merged.size());
        std::printf("Ordered filename hashes: %08x / %08x\n", OrderedDigest(all), OrderedDigest(merged));
        DestroyIdleAnimationManager();
        ClearArchiveTables();
        CHECK(NiRefObject::ms_lObjectCount == 0);
    }
    return 0;
}
