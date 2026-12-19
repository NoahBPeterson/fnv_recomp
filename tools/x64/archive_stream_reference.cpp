// Optional differential test driver. Compile against an independently built
// FNV64 fnv64_core; this file and that dependency are never in the game link.
#include "bsa_header.hpp"
#include "nif_index.hpp"
#include <cstdio>
#include <cstring>
#include <string>

int main(int argc, char** argv)
{
    const bool nif = argc == 4 && std::strcmp(argv[3], "--nif-types") == 0;
    if (argc != 3 && !nif)
        return 2;
    const auto archive = index_bsa_archive(argv[1]);
    if (!archive.valid)
    {
        std::fprintf(stderr, "%s\n", archive.error.c_str());
        return 1;
    }
    const auto* entry = find_bsa_entry(archive, argv[2]);
    if (!entry)
        return 1;
    const auto result = read_bsa_entry(argv[1], archive.info, *entry);
    if (!result.valid)
    {
        std::fprintf(stderr, "%s\n", result.error.c_str());
        return 1;
    }
    if (nif) {
        const auto index = index_nif(result.bytes);
        if (!index.error.empty()) {
            std::fprintf(stderr, "%s\n", index.error.c_str());
            return 1;
        }
        const auto scene = read_nif_node_links(result.bytes, index);
        if (!scene.error.empty() || scene.roots.size() != 1) {
            std::fprintf(stderr, "Could not read the stock NIF root: %s\n", scene.error.c_str());
            return 1;
        }
        const auto* object = scene.find(scene.roots.front());
        if (!object || &object->runtime_type() != &fnv64::bsFadeNodeType)
            return 1;
        const auto& root = static_cast<const NifFadeNode&>(*object);
        std::printf("%u\t%zu\t%zu", index.bethesdaVersion, index.blocks.size(), index.types.size());
        for (const auto& name : index.types)
            std::printf("\t%s", name.c_str());
        for (const auto& block : index.blocks)
            std::printf("\t%u", static_cast<unsigned>(block.typeIndex));
        std::puts("");
        const std::string name(index.string_at(root.nameIndex));
        // Compare the fields after the original PC loader's NiAVObject/NiNode flag fixups.
        const auto flags = (root.flags & ~(0x10u | 0x200000u)) | 0x8000eu;
        std::printf("BSFadeNode\t%u\t%s\t%u\t%u\t%u", root.node, name.c_str(), flags,
                    root.controller, root.collision);
        for (float value : root.local.translation)
            std::printf("\t%.9g", static_cast<double>(value));
        for (float value : root.local.rotation)
            std::printf("\t%.9g", static_cast<double>(value));
        std::printf("\t%.9g", static_cast<double>(root.local.scale));
        for (const auto child : root.children)
            std::printf("\t%u", child);
        std::puts("");
        return 0;
    }
    unsigned long long digest = 14695981039346656037ull;
    for (const auto byte : result.bytes)
        digest = (digest ^ byte) * 1099511628211ull;
    std::printf("%zu\t%016llx\t%s\n", result.bytes.size(), digest, entry->compressed ? "compressed" : "stored");
    return 0;
}
