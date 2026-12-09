#pragma once

#include <cstdint>
#include <deque>
#include <span>
#include <string>
#include "game/input/native_driving_input.h"

namespace nfs::platform::render { struct Material; }

namespace nfs::platform::frontend {

enum class Key { None, Up, Down, Left, Right, Accept, Back, Erase, Quit, Statistics, Button4, Showcase, ViewCart, LeftShoulder, RightShoulder };
enum class EventType { KeyPress, PointerMove, PointerPress, Quit, TextInput };
struct Event {
    EventType type = EventType::Quit;
    Key key = Key::None;
    int x = 0, y = 0;
    std::string text{};
    // The same physical press also carries its remappable DI binding. An
    // owner capturing a binding consumes this event before FE translation.
    input::Binding binding{};
    bool bindingPress = false;
};
std::string BindingName(const input::Binding&);
// FE's PositionColourUv2 layout, with pixel-space positions at this boundary.
struct Vertex { float x, y, z; std::uint32_t colour; float u, v; };
static_assert(sizeof(Vertex) == 24);
struct MaskedVertex { Vertex point; float maskU, maskV; };
static_assert(sizeof(MaskedVertex) == 32);

class Window {
public:
    ~Window();
    bool Open(const char* title, unsigned width = 1280, unsigned height = 960);
    void Close();
    bool Poll(Event& event);
    bool HasGamepad() const { return gamepadConnected_; }
    bool LastInputWasPad() const { return lastInputWasPad_; }
    bool ConfigureDrivingInput(std::span<const std::uint8_t> profile = {}) {
        pressedScanCodes_.fill(false);
        RefreshPadDevice();
        return drivingInput_.Configure(profile);
    }
    void KeyDown(unsigned scan) {
        if (scan < pressedScanCodes_.size()) pressedScanCodes_[scan] = true;
    }
    // Sample once per outer frame after draining Poll; no synthetic FE key repeats.
    input::native::DrivingFrame ReadDrivingInput();
    // Apply device resets before preparing size-dependent resources for the frame.
    bool ApplyPendingVideoSettings();
    bool Begin();
    bool Draw(std::span<const Vertex> vertices, void* texture, bool additive = false);
    bool DrawMasked(std::span<const MaskedVertex>, void* texture, void* mask);
    bool DrawMenuPointer(void* image, unsigned textureWidth, unsigned textureHeight);
    void UseMenuPointer(bool enabled);
    bool UsesMenuPointer() const { return menuPointer_; }
    bool End(bool pillarbox = false);
    void* Device() const { return device_; }
    unsigned Width() const { return width_; }
    unsigned Height() const { return height_; }
    void Queue(const Event& event) { events_.push_back(event); }
    void QueueCharacter(std::uint32_t utf16);
    void GaragePointer(int x,int y,bool held) {
        if(held && garageHeld_){garageDx_+=x-garageX_;garageDy_+=y-garageY_;}
        garageX_=x;garageY_=y;garageHeld_=held;
    }
    void GarageWheel(int delta) {garageWheel_+=delta;if(pointerFromMouse_ && delta) lastInputWasPad_=false;}
    std::array<int,3> TakeGarageInput() {
        const bool usePointer=garageHeld_ || garageDx_ || garageDy_;
        const std::array<int,3> delta{usePointer ? garageDx_ : garagePadHeading_,
            usePointer ? garageDy_ : garagePadElevation_,garageWheel_};
        garageDx_=garageDy_=garageWheel_=0;return delta;
    }
    Window() = default;
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
private:
    int garageX_=0,garageY_=0,garageDx_=0,garageDy_=0,garageWheel_=0;
    int garagePadHeading_=0,garagePadElevation_=0;
    bool garageHeld_=false;
    void RefreshPadDevice();
    void QueuePadAxes(const std::array<float, 6>&, bool active);
    void* window_ = nullptr;
    void* device_ = nullptr;
    void* api_ = nullptr;
    render::Material* material_ = nullptr;
    render::Material* maskedMaterial_ = nullptr;
    unsigned maskedFilteringLevel_=~0u;
    unsigned width_ = 0, height_ = 0;
    unsigned antiAliasingSupport_=1,antiAliasingSamples_=1,antiAliasingQuality_=0;
    bool inFrame_ = false;
    bool menuPointer_ = false, pointerFromMouse_ = true;
    bool lastInputWasPad_ = false;
    bool missingProfileCoordinatorReported_ = false;
    std::uint32_t highSurrogate_ = 0;
    std::deque<Event> events_;
    input::native::DrivingInput drivingInput_;
    std::array<bool, 512> pressedScanCodes_{};
    void* controller_ = nullptr;
    void* controllerApi_ = nullptr;
    bool gamepadConnected_ = false;
    std::array<float, 6> bindingAxes_{};
#ifdef _WIN32
    unsigned controllerIndex_=4;
    std::uint64_t nextControllerScan_=0;
    std::uint16_t menuButtons_=0;
#endif
};
} // namespace nfs::platform::frontend
