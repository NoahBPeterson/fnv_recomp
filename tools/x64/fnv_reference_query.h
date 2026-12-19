#pragma once
class TESObjectREFR;
namespace FnvArea {
using Visitor = bool (__cdecl*)(TESObjectREFR*, void*);
void Around(TESObjectREFR* origin, float radius, Visitor callback, void* context);
}
