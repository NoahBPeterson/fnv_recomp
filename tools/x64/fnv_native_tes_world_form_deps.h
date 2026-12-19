#pragma once

#include <array>
#include <vector>

class BGSImpactData;
class TESFile;
class TESForm;
class TESTexture;

void LoadWorldTextureChunk(TESTexture*, TESFile*);
void SwapWorldRecordWords(void*, unsigned count);
void SwapWorldMapRecord(void*);

// Native counterpart of the WRLD impact-swap storage. The two record
// formats never contain native pointers.
class NativeWorldImpactSwap
{
public:
    bool Load(TESFile&);
    void Resolve(TESForm&);
    void Save();
    bool Differs(const NativeWorldImpactSwap&) const;

private:
    struct Entry
    {
        unsigned sourceId;
        unsigned replacementId;
        BGSImpactData* source = nullptr;
        BGSImpactData* replacement = nullptr;
    };
    std::array<std::vector<Entry>, 12> entries;
    std::array<char, 300> footstepNames{};
};
