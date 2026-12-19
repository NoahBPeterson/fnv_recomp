#pragma once

// Key bindings are four byte arrays, not an array of pointers. The PC save
// format packs rows 0, 1 and 3 into six hex digits with two leading zeros.
namespace FnvInput {
struct Bindings {
    static constexpr unsigned Count = 28;
    unsigned char keys[4 * Count]{};

    void Defaults(int device, bool joystick);
    bool Bind(unsigned action, unsigned device, unsigned char key);
    unsigned Get(unsigned action) const;
    void Set(unsigned action, unsigned packed);
    bool Load(const char* filename);
    bool Save(const char* filename) const;
};
static_assert(sizeof(Bindings) == 112, "four control maps");

class Controls;
Controls* Instance() noexcept;
void Create(void* instance, void* window);
bool RecreateMouse(void* window, bool nonExclusive);
bool MouseNonExclusive();
void Poll();
void ClearActions();
void ResetOnActivation();
bool Key(int key, int query);
bool Mouse(int button, int query);
int Action(int action, int query);
bool Bind(unsigned action, unsigned device, unsigned char key);
unsigned char Binding(unsigned action, unsigned device);
void Unbind(unsigned action, unsigned device);
void EnableRumble(bool enabled);
int MouseButtonCount();
void DisableController(bool disabled);
bool ControllerDisabled();
bool ControllerAvailable();
bool RefreshControllerConnection();
void ResetBindings(int device);
void SetControllerOption(bool disabled);
bool RumblePreference();
void SetRumblePreference(bool enabled);
int DeviceCount(int device);
int JoystickButtonCount(unsigned index);
int JoystickHatCount(unsigned index);
bool JoystickButton(unsigned index, unsigned key, int query);
int JoystickHat(unsigned index, unsigned hat);
int ControllerAxis(int axis);
void Load();
void Save();
void Destroy() noexcept;
}
