#pragma once

class TESObjectREFR;
class Script;
class ScriptLocals;

struct ExtractParameter
{
    const char* name;
    unsigned int type;
    bool optional;
};

// PC 005ACCB0 reads output pointers according to the command descriptors.
// Type 1 writes an int, even for commands that only inspect the low byte.
bool __cdecl Script_ParseParameters(const ExtractParameter* parameters, const char* data, unsigned int* offset,
                                    TESObjectREFR* reference, TESObjectREFR* container,
                                    Script* script, ScriptLocals* locals, ...);
