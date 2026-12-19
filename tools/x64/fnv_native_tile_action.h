#pragma once

#include "Tile.h"
#include <unordered_map>
#include <vector>

// Slots read by the expression evaluator. A numeric action has no reference,
// even if its float bits happen to look like an address.
struct NativeTileAction {
    virtual float GetFloat() const = 0;
    virtual Tile::Value* GetReference() const = 0;
    int operation;
    NativeTileAction* next = nullptr;

    explicit NativeTileAction(int op) : operation(op) {}
protected:
    ~NativeTileAction() = default;
};

// PC 011f3358. Track every reference so destroying a source can detach all
// the actions, including repeated references to the same value.
namespace FnvTile {
struct RefAction final : NativeTileAction {
    Tile::Value* source;
    Tile::Value* dependent;
    RefAction(int op, Tile::Value* from, Tile::Value* to)
        : NativeTileAction(op), source(from), dependent(to) {}
    float GetFloat() const override { return source ? source->fValue : 0.0f; }
    Tile::Value* GetReference() const override { return source; }
};

using Reactions = std::unordered_map<Tile::Value*, std::vector<RefAction*>>;
inline Reactions& ReactionsBySource()
{
    static Reactions reactions;
    return reactions;
}
}
