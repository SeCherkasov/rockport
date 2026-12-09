#include "platform/native_frontend_window.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "game/time/native_real_time.h"
#include "platform/framepacing.h"
#include "platform/native_video_settings.h"

#include "core/config.h"
#include "core/log.h"
#include "platform/render.h"
#include "platform/window.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef DeviceCapabilities
#include <windowsx.h>
#include <xinput.h>
#else
#include <SDL2/SDL.h>
#endif

namespace nfs::platform::frontend {
namespace {
#ifndef _WIN32
constexpr SDL_Scancode scans[]{SDL_SCANCODE_UNKNOWN,SDL_SCANCODE_ESCAPE,
    SDL_SCANCODE_1,SDL_SCANCODE_2,SDL_SCANCODE_3,SDL_SCANCODE_4,SDL_SCANCODE_5,
    SDL_SCANCODE_6,SDL_SCANCODE_7,SDL_SCANCODE_8,SDL_SCANCODE_9,SDL_SCANCODE_0,
    SDL_SCANCODE_MINUS,SDL_SCANCODE_EQUALS,SDL_SCANCODE_BACKSPACE,SDL_SCANCODE_TAB,
    SDL_SCANCODE_Q,SDL_SCANCODE_W,SDL_SCANCODE_E,SDL_SCANCODE_R,SDL_SCANCODE_T,
    SDL_SCANCODE_Y,SDL_SCANCODE_U,SDL_SCANCODE_I,SDL_SCANCODE_O,SDL_SCANCODE_P,
    SDL_SCANCODE_LEFTBRACKET,SDL_SCANCODE_RIGHTBRACKET,SDL_SCANCODE_RETURN,SDL_SCANCODE_LCTRL,
    SDL_SCANCODE_A,SDL_SCANCODE_S,SDL_SCANCODE_D,SDL_SCANCODE_F,SDL_SCANCODE_G,SDL_SCANCODE_H,
    SDL_SCANCODE_J,SDL_SCANCODE_K,SDL_SCANCODE_L,SDL_SCANCODE_SEMICOLON,SDL_SCANCODE_APOSTROPHE,
    SDL_SCANCODE_GRAVE,SDL_SCANCODE_LSHIFT,SDL_SCANCODE_BACKSLASH,SDL_SCANCODE_Z,SDL_SCANCODE_X,
    SDL_SCANCODE_C,SDL_SCANCODE_V,SDL_SCANCODE_B,SDL_SCANCODE_N,SDL_SCANCODE_M,SDL_SCANCODE_COMMA,
    SDL_SCANCODE_PERIOD,SDL_SCANCODE_SLASH,SDL_SCANCODE_RSHIFT,SDL_SCANCODE_KP_MULTIPLY,
    SDL_SCANCODE_LALT,SDL_SCANCODE_SPACE,SDL_SCANCODE_CAPSLOCK,SDL_SCANCODE_F1,SDL_SCANCODE_F2,
    SDL_SCANCODE_F3,SDL_SCANCODE_F4,SDL_SCANCODE_F5,SDL_SCANCODE_F6,SDL_SCANCODE_F7,SDL_SCANCODE_F8,
    SDL_SCANCODE_F9,SDL_SCANCODE_F10,SDL_SCANCODE_NUMLOCKCLEAR,SDL_SCANCODE_SCROLLLOCK,
    SDL_SCANCODE_KP_7,SDL_SCANCODE_KP_8,SDL_SCANCODE_KP_9,SDL_SCANCODE_KP_MINUS,
    SDL_SCANCODE_KP_4,SDL_SCANCODE_KP_5,SDL_SCANCODE_KP_6,SDL_SCANCODE_KP_PLUS,
    SDL_SCANCODE_KP_1,SDL_SCANCODE_KP_2,SDL_SCANCODE_KP_3,SDL_SCANCODE_KP_0,SDL_SCANCODE_KP_PERIOD};
constexpr unsigned extended[][2]{{0x56,SDL_SCANCODE_NONUSBACKSLASH},{0x57,SDL_SCANCODE_F11},{0x58,SDL_SCANCODE_F12},
    {0x9c,SDL_SCANCODE_KP_ENTER},{0x9d,SDL_SCANCODE_RCTRL},{0xb5,SDL_SCANCODE_KP_DIVIDE},
    {0xb8,SDL_SCANCODE_RALT},{0xc7,SDL_SCANCODE_HOME},{0xc8,SDL_SCANCODE_UP},{0xc9,SDL_SCANCODE_PAGEUP},
    {0xcb,SDL_SCANCODE_LEFT},{0xcd,SDL_SCANCODE_RIGHT},{0xcf,SDL_SCANCODE_END},{0xd0,SDL_SCANCODE_DOWN},
    {0xd1,SDL_SCANCODE_PAGEDOWN},{0xd2,SDL_SCANCODE_INSERT},{0xd3,SDL_SCANCODE_DELETE}};
SDL_Scancode SdlScan(unsigned dik) {
    if (dik < std::size(scans)) return scans[dik];
    for (const auto& pair : extended) if (pair[0] == dik) return SDL_Scancode(pair[1]);
    return SDL_SCANCODE_UNKNOWN;
}
unsigned DikScan(SDL_Scancode scan) {
    if (scan == SDL_SCANCODE_UNKNOWN) return 0;
    for (unsigned dik = 0; dik < 256; ++dik) if (SdlScan(dik) == scan) return dik;
    return 0;
}
std::array<unsigned, 6> SdlPadReadings(SDL_GameController* pad) {
    // Same DIJOYSTATE mapping as the i686 SDL DeviceRead implementation.
    const auto stick = [pad](SDL_GameControllerAxis axis) {
        return static_cast<unsigned>(32768 + SDL_GameControllerGetAxis(pad, axis));
    };
    const auto trigger = [pad](SDL_GameControllerAxis axis) {
        const int value = std::max(0, int(SDL_GameControllerGetAxis(pad, axis)));
        return static_cast<unsigned>(static_cast<long long>(value) * 65535 / 32767);
    };
    return {stick(SDL_CONTROLLER_AXIS_LEFTX), stick(SDL_CONTROLLER_AXIS_LEFTY),
        trigger(SDL_CONTROLLER_AXIS_TRIGGERLEFT), stick(SDL_CONTROLLER_AXIS_RIGHTX),
        stick(SDL_CONTROLLER_AXIS_RIGHTY), trigger(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)};
}
input::Binding PadButton(unsigned button) {
    constexpr SDL_GameControllerButton buttons[]{SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,
        SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
        SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_START,
        SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK,SDL_CONTROLLER_BUTTON_GUIDE};
    for (unsigned i = 0; i < std::size(buttons); ++i) if (button == unsigned(buttons[i])) return {2, {0}, i};
    constexpr SDL_GameControllerButton hats[]{SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_DPAD_DOWN,SDL_CONTROLLER_BUTTON_DPAD_LEFT};
    for (unsigned i = 0; i < std::size(hats); ++i) if (button == unsigned(hats[i])) return {3, {0}, i};
    return {};
}
#endif
Key TranslateKey(unsigned key) {
#ifdef _WIN32
    switch (key) {
    case VK_UP: case 'W': return Key::Up;
    case VK_DOWN: case 'S': return Key::Down;
    case VK_LEFT: case 'A': return Key::Left;
    case VK_RIGHT: case 'D': return Key::Right;
    case VK_RETURN: case VK_SPACE: return Key::Accept;
    case VK_ESCAPE: return Key::Back;
    case VK_BACK: return Key::Erase;
    case 'Q': return Key::Quit;
    case '1': return Key::Statistics;
    case '3': return Key::Showcase;
    case '4': return Key::ViewCart;
    case '9': return Key::LeftShoulder;
    case '0': return Key::RightShoulder;
    case '2': return Key::Button4;
#else
    switch (key) {
    case SDLK_UP: case SDLK_w: return Key::Up;
    case SDLK_DOWN: case SDLK_s: return Key::Down;
    case SDLK_LEFT: case SDLK_a: return Key::Left;
    case SDLK_RIGHT: case SDLK_d: return Key::Right;
    case SDLK_RETURN: case SDLK_SPACE: return Key::Accept;
    case SDLK_ESCAPE: return Key::Back;
    case SDLK_BACKSPACE: return Key::Erase;
    case SDLK_q: return Key::Quit;
    case SDLK_1: return Key::Statistics;
    case SDLK_3: return Key::Showcase;
    case SDLK_4: return Key::ViewCart;
    case SDLK_9: return Key::LeftShoulder;
    case SDLK_0: return Key::RightShoulder;
    case SDLK_2: return Key::Button4;
#endif
    default: return Key::None;
    }
}
#ifdef _WIN32
bool ReadController(void* module,unsigned& index,std::uint64_t& nextScan,XINPUT_STATE& state) {
    using ReadState=DWORD (WINAPI*)(DWORD,XINPUT_STATE*);
    const auto read=module?reinterpret_cast<ReadState>(GetProcAddress(static_cast<HMODULE>(module),"XInputGetState")):nullptr;
    if(!read)return false;
    if(index<XUSER_MAX_COUNT){
        if(read(index,&state)==ERROR_SUCCESS)return true;
        index=XUSER_MAX_COUNT;
    }
    const auto now=GetTickCount64();
    if(now<nextScan)return false;
    nextScan=now+1000;
    for(unsigned device=0;device<XUSER_MAX_COUNT;++device)
        if(read(device,&state)==ERROR_SUCCESS){index=device;return true;}
    return false;
}
LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT message, WPARAM first, LPARAM second) {
    auto* window = reinterpret_cast<Window*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        window = static_cast<Window*>(reinterpret_cast<CREATESTRUCTA*>(second)->lpCreateParams);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    }
    if (window) {
        switch (message) {
        case WM_MOVE:
        case WM_DISPLAYCHANGE:
            RefreshNativeScreenResolutions(hwnd);break;
        case WM_SETCURSOR:
            if (LOWORD(second)==HTCLIENT && window->UsesMenuPointer()) { SetCursor(nullptr); return TRUE; }
            break;
        case WM_CLOSE: window->Queue({EventType::Quit}); return 0;
        case WM_SYSKEYDOWN:
            if (first == VK_F4) break;
            [[fallthrough]];
        case WM_KEYDOWN: {
            const bool repeat = (second & (1u << 30)) != 0;
            const unsigned dik = ((second >> 16) & 0x7f) | ((second & (1u << 24)) ? 0x80 : 0);
            if (!repeat) window->KeyDown(dik);
            const Key key = TranslateKey(static_cast<unsigned>(first));
            if (repeat && (key == Key::Back || key == Key::Accept)) return 0;
            Event event{EventType::KeyPress, key};
            event.binding = {1, {dik}, 0}; event.bindingPress = !repeat && dik != 0;
            if (key != Key::None || event.bindingPress) window->Queue(event);
            return 0;
        }
        case WM_CHAR:
            window->QueueCharacter(static_cast<std::uint32_t>(first));
            return 0;
        case WM_MOUSEWHEEL:window->GarageWheel(GET_WHEEL_DELTA_WPARAM(first));return 0;
        case WM_LBUTTONUP:window->GaragePointer(GET_X_LPARAM(second),GET_Y_LPARAM(second),false);return 0;
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
            window->GaragePointer(GET_X_LPARAM(second),GET_Y_LPARAM(second),(first&MK_LBUTTON)!=0);
            window->Queue({message == WM_MOUSEMOVE ? EventType::PointerMove : EventType::PointerPress,
                           Key::None, GET_X_LPARAM(second), GET_Y_LPARAM(second)});
            return 0;
        }
    }
    return DefWindowProcA(hwnd, message, first, second);
}
#endif
} // namespace

std::string BindingName(const input::Binding& binding) {
    if (binding.kind == 0) return "---";
    if (binding.kind == 1) {
#ifdef _WIN32
        wchar_t wide[128]{};
        const LONG code = LONG((binding.dik & 0x7fu) << 16) | ((binding.dik & 0x80u) ? (1L << 24) : 0);
        if (GetKeyNameTextW(code, wide, 128) <= 0) return "---";
        const int bytes = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
        if (bytes <= 1) return "---";
        std::string name(bytes, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide, -1, name.data(), bytes, nullptr, nullptr);
        name.pop_back(); return name;
#else
        const char* name = SDL_GetScancodeName(SdlScan(binding.dik));
        return name && *name ? name : "---";
#endif
    }
    if (binding.deviceIndex != 0) return "---";
    if (binding.kind == 2 && binding.object < 11) {
        constexpr const char* xbox[]{"A","B","X","Y","LB","RB","View","Menu","Left stick","Right stick","Guide"};
        constexpr const char* ps[]{"Cross","Circle","Square","Triangle","L1","R1","Select","Start","L3","R3","PS"};
        constexpr const char* nintendo[]{"A","B","X","Y","L","R","Minus","Plus","Left stick","Right stick","Home"};
        if (GamepadIcons() == 3) return "Button " + std::to_string(binding.object + 1);
        return (GamepadIcons() == 2 ? ps : GamepadIcons() == 4 ? nintendo : xbox)[binding.object];
    }
    if (binding.kind == 3 && binding.object < 4) {
        constexpr const char* hats[]{"D-pad Up","D-pad Right","D-pad Down","D-pad Left"};
        return hats[binding.object];
    }
    if (binding.object < 3 && binding.kind >= 4 && binding.kind <= 7) {
        const bool positive = (binding.kind & 1u) != 0;
        if (binding.object == 2) {
            if (input::native::CurrentPadDevice().combinedTriggers && binding.kind <= 5)
                return positive ? "LT" : "RT";
            return std::string(binding.kind <= 5 ? "Left trigger " : "Right trigger ") + (positive ? "+" : "-");
        }
        const char* direction = binding.object == 0 ? (positive ? "Right" : "Left") : (positive ? "Down" : "Up");
        return std::string(binding.kind <= 5 ? "Left stick " : "Right stick ") + direction;
    }
    return "---";
}

void Window::RefreshPadDevice() {
#ifdef _WIN32
    // This backend actually obtains its device from XInputGetState.
    XINPUT_STATE state{};
    gamepadConnected_ = ReadController(controllerApi_,controllerIndex_,nextControllerScan_,state);
    input::native::RegisterPadDevice(gamepadConnected_ ? "XBOX 360 For Windows (Controller)" : nullptr,
        gamepadConnected_, gamepadConnected_);
#else
    auto* pad = static_cast<SDL_GameController*>(controller_);
    gamepadConnected_ = pad && SDL_GameControllerGetAttached(pad);
    // i686 DescribeController uses SDL_GameControllerNameForIndex and exposes
    // one POV even if the physical D-pad is mapped from separate buttons.
    const char* name = gamepadConnected_ ? SDL_GameControllerName(pad) : nullptr;
    input::native::RegisterPadDevice(gamepadConnected_ ? (name ? name : "SDL Gamepad") : nullptr,
        gamepadConnected_);
#endif
}
void Window::QueuePadAxes(const std::array<float, 6>& values, bool active) {
    // CaptureDeviceReading uses DI endpoints <=0200 / >=FDFF, not the
    // gameplay deadzone. Only a new excursion to an endpoint is a press.
    constexpr float endpoint = 1.f - 1024.f / 65535.f;
    for (unsigned axis = 0; axis < values.size(); ++axis) {
        const float value = active ? values[axis] : 0;
        const int direction = value <= -endpoint ? -1 : value >= endpoint ? 1 : 0;
        const int previous = bindingAxes_[axis] <= -endpoint ? -1 : bindingAxes_[axis] >= endpoint ? 1 : 0;
        bindingAxes_[axis] = value;
        if (direction && direction != previous) {
            Event event{EventType::KeyPress, Key::None};
            event.binding = {unsigned((axis < 3 ? 4 : 6) + (direction > 0)), {0}, axis < 3 ? axis : axis - 3};
            event.bindingPress = true; events_.push_back(event);
        }
    }
}

Window::~Window() { Close(); }

void Window::QueueCharacter(std::uint32_t character) {
    if (character >= 0xd800u && character <= 0xdbffu) {
        highSurrogate_ = character;
        return;
    }
    if (character >= 0xdc00u && character <= 0xdfffu) {
        if (!highSurrogate_) return;
        character = 0x10000u + ((highSurrogate_ - 0xd800u) << 10) + character - 0xdc00u;
    }
    highSurrogate_ = 0;
    if (character < 32u || character == 127u || character > 0x10ffffu) return;
    Event event;
    event.type = EventType::TextInput;
    if (character < 0x80u) event.text.push_back(static_cast<char>(character));
    else {
        if (character >= 0x10000u) {
            event.text.push_back(static_cast<char>(0xf0u | (character >> 18)));
            event.text.push_back(static_cast<char>(0x80u | ((character >> 12) & 0x3fu)));
        } else if (character >= 0x800u)
            event.text.push_back(static_cast<char>(0xe0u | (character >> 12)));
        else event.text.push_back(static_cast<char>(0xc0u | (character >> 6)));
        if (character >= 0x800u) event.text.push_back(static_cast<char>(0x80u | ((character >> 6) & 0x3fu)));
        event.text.push_back(static_cast<char>(0x80u | (character & 0x3fu)));
    }
    Queue(event);
}

bool Window::Open(const char* title, unsigned width, unsigned height) {
    if (window_ || !width || !height) return false;
    width=ConfiguredScreenWidth();height=ConfiguredScreenHeight();
    width_ = width; height_ = height;
#ifdef _WIN32
    WNDCLASSA description{};
    description.style = CS_OWNDC;
    description.hCursor = LoadCursor(nullptr, IDC_ARROW);
    description.lpfnWndProc = WindowProcedure;
    description.hInstance = GetModuleHandleA(nullptr);
    description.hCursor = LoadCursor(nullptr, IDC_ARROW);
    description.lpszClassName = "RockportNativeFrontend";
    if (!RegisterClassA(&description) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rectangle{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    AdjustWindowRect(&rectangle, style, FALSE);
    window_ = CreateWindowExA(0, description.lpszClassName, title, style | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, rectangle.right - rectangle.left,
        rectangle.bottom - rectangle.top, nullptr, nullptr, description.hInstance, this);
    controllerApi_=LoadLibraryA("xinput1_4.dll");
    if(!controllerApi_)controllerApi_=LoadLibraryA("xinput1_3.dll");
    if(!controllerApi_)controllerApi_=LoadLibraryA("xinput9_1_0.dll");
#else
    const unsigned flags = ConfiguredRenderBackend() == RenderBackend::OpenGL ? SDL_WINDOW_OPENGL : SDL_WINDOW_VULKAN;
    window_ = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              static_cast<int>(width), static_cast<int>(height), flags | SDL_WINDOW_SHOWN);
    if (window_) SDL_StartTextInput();
    if (window_) for (int device = 0; device < SDL_NumJoysticks(); ++device) {
        if (!SDL_IsGameController(device)) continue;
        controller_ = SDL_GameControllerOpen(device);
        if (controller_) break;
    }
#endif
    if (!window_) { LogError("Native FE window creation failed"); return false; }
    RefreshPadDevice();
    RefreshNativeScreenResolutions(window_);
    if (!window::ApplyScreenMode(window_, width, height)) { Close(); return false; }
    api_ = render::CreateGraphicsApi();
    render::Presentation presentation;
    presentation.width = width; presentation.height = height;
    presentation.window = window_; presentation.depthEnabled = true;
    presentation.vsync = VSyncEnabled();
    const unsigned quality=ReadNativeAntiAliasingQuality();
    const unsigned supported=render::SupportedSampleCounts(api_,0,presentation.colourFormat)&
        render::SupportedSampleCounts(api_,0,presentation.depthFormat);
    antiAliasingSupport_=supported;SetNativeAntiAliasingSupport(supported);
    presentation.samples=NativeAntiAliasingSamples(quality,supported,ConfiguredRenderBackend()==RenderBackend::Vulkan);
    antiAliasingSamples_=presentation.samples;antiAliasingQuality_=quality;
    LogInfo("Native MSAA: saved quality=%u supported=0x%x selected samples=%u",quality,supported,presentation.samples);
    if (render::CreateDevice(api_, 0, presentation, &device_) < 0 ||
        render::CreateMaterial(device_, "fe", nullptr, &material_) < 0) {
        Close(); return false;
    }
    const float identity[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    auto* matrix = render::FindMaterialParameter(material_, "WorldViewProj");
    if (!matrix || render::MaterialSetMatrix(material_, matrix, identity) < 0) {
        Close(); return false;
    }
    // These are the original FE material's five BlendState components.
    const unsigned blend[5]{0, 0, 1,
        static_cast<unsigned>(render::gpu::BlendFactor::SourceAlpha),
        static_cast<unsigned>(render::gpu::BlendFactor::InverseSourceAlpha)};
    auto* parameter = render::FindMaterialParameter(material_, "BlendState");
    render::MaterialSetIntArray(material_, parameter, blend, 5);
    render::MaterialSetInt(material_, render::FindMaterialParameter(material_, "FEColorWriteFlag"), 15);
    return true;
}

void Window::Close() {
    if (inFrame_) { render::EndFrame(device_); inFrame_ = false; }
    time::AbortNativePresentedFrame();
    if (material_) { render::ReleaseMaterial(material_); material_ = nullptr; }
    if (maskedMaterial_) { render::ReleaseMaterial(maskedMaterial_); maskedMaterial_ = nullptr; }
    maskedFilteringLevel_=~0u;
    if (device_) { render::ReleaseObject(device_); device_ = nullptr; }
    if (api_) { render::ReleaseObject(api_); api_ = nullptr; }
    if (window_) {
        UseMenuPointer(false);
        window::RestoreScreenMode();
#ifdef _WIN32
        DestroyWindow(static_cast<HWND>(window_));
#else
        SDL_StopTextInput();
        SDL_DestroyWindow(static_cast<SDL_Window*>(window_));
#endif
        window_ = nullptr;
    }
    events_.clear();
    missingProfileCoordinatorReported_ = false;
    highSurrogate_ = 0;
#ifdef _WIN32
    if (controllerApi_) FreeLibrary(static_cast<HMODULE>(controllerApi_));
    controllerApi_ = nullptr;
    controllerIndex_=XUSER_MAX_COUNT;nextControllerScan_=0;menuButtons_=0;
#else
    if (controller_) SDL_GameControllerClose(static_cast<SDL_GameController*>(controller_));
#endif
    controller_ = nullptr;
    gamepadConnected_ = false; bindingAxes_.fill(0);
    input::native::RegisterPadDevice(nullptr, false);
    drivingInput_.Configure();
}

bool Window::Poll(Event& event) {
#ifdef _WIN32
    MSG message;
    while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) events_.push_back({EventType::Quit});
        TranslateMessage(&message); DispatchMessageA(&message);
    }
    XINPUT_STATE state{};
    gamepadConnected_ = ReadController(controllerApi_,controllerIndex_,nextControllerScan_,state);
    const WORD current = gamepadConnected_ ? state.Gamepad.wButtons : 0;
    const WORD pressed = current & ~menuButtons_;
    menuButtons_ = current;
    const bool active = window_ && GetForegroundWindow() == static_cast<HWND>(window_);
    // GarageMainScreen::DrainInputAxes 7A2310 publishes signed rates
    // while the direction is held, independently of FE button repeats.
    garagePadHeading_=active ? int(bool(current&XINPUT_GAMEPAD_DPAD_LEFT))-int(bool(current&XINPUT_GAMEPAD_DPAD_RIGHT)) : 0;
    garagePadElevation_=active ? int(bool(current&XINPUT_GAMEPAD_DPAD_UP))-int(bool(current&XINPUT_GAMEPAD_DPAD_DOWN)) : 0;
    if (pressed && active) {
        pointerFromMouse_ = false;
        struct PadKey { WORD mask; Key key; unsigned kind, object; };
        constexpr PadKey bindings[]{
            {XINPUT_GAMEPAD_A,Key::Accept,2,0},{XINPUT_GAMEPAD_B,Key::Back,2,1},
            {XINPUT_GAMEPAD_X,Key::Button4,2,2},{XINPUT_GAMEPAD_Y,Key::Statistics,2,3},
            {XINPUT_GAMEPAD_LEFT_SHOULDER,Key::LeftShoulder,2,4},{XINPUT_GAMEPAD_RIGHT_SHOULDER,Key::RightShoulder,2,5},
            {XINPUT_GAMEPAD_BACK,Key::Showcase,2,6},{XINPUT_GAMEPAD_START,Key::Accept,2,7},
            {XINPUT_GAMEPAD_LEFT_THUMB,Key::None,2,8},{XINPUT_GAMEPAD_RIGHT_THUMB,Key::None,2,9},
            {XINPUT_GAMEPAD_DPAD_UP,Key::Up,3,0},{XINPUT_GAMEPAD_DPAD_RIGHT,Key::Right,3,1},
            {XINPUT_GAMEPAD_DPAD_DOWN,Key::Down,3,2},{XINPUT_GAMEPAD_DPAD_LEFT,Key::Left,3,3}};
        for (const auto& button : bindings) if (pressed & button.mask) {
            Event event{EventType::KeyPress, button.key};
            event.binding = {button.kind, {0}, button.object}; event.bindingPress = true;
            events_.push_back(event);
        }
    }
    const auto& pad = state.Gamepad;
    QueuePadAxes({pad.sThumbLX / 32768.f, -pad.sThumbLY / 32768.f,
        (float(pad.bLeftTrigger) - pad.bRightTrigger) / 255.f,
        pad.sThumbRX / 32768.f, -pad.sThumbRY / 32768.f, 0}, active && gamepadConnected_);
#else
    SDL_Event message;
    while (SDL_PollEvent(&message)) {
        switch (message.type) {
        case SDL_DISPLAYEVENT:
            RefreshNativeScreenResolutions(window_);break;
        case SDL_WINDOWEVENT:
            if(message.window.event==SDL_WINDOWEVENT_MOVED || message.window.event==SDL_WINDOWEVENT_DISPLAY_CHANGED)
                RefreshNativeScreenResolutions(window_);
            break;
        case SDL_CONTROLLERDEVICEADDED:
            if (!controller_ && SDL_IsGameController(message.cdevice.which))
                controller_ = SDL_GameControllerOpen(message.cdevice.which);
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (controller_ && !SDL_GameControllerGetAttached(static_cast<SDL_GameController*>(controller_))) {
                SDL_GameControllerClose(static_cast<SDL_GameController*>(controller_));
                controller_ = nullptr;
            }
            break;
        case SDL_QUIT: events_.push_back({EventType::Quit}); break;
        case SDL_TEXTINPUT: {
            Event text;
            text.type = EventType::TextInput;
            text.text = message.text.text;
            events_.push_back(std::move(text));
            break;
        }
        case SDL_KEYDOWN: {
            if (!message.key.repeat) KeyDown(message.key.keysym.scancode);
            const auto key = TranslateKey(static_cast<unsigned>(message.key.keysym.sym));
            if (message.key.repeat && (key == Key::Back || key == Key::Accept)) break;
            Event event{EventType::KeyPress, key};
            event.binding = {1, {DikScan(message.key.keysym.scancode)}, 0};
            event.bindingPress = !message.key.repeat && event.binding.dik != 0;
            if (key != Key::None || event.bindingPress) events_.push_back(event);
            break;
        }
        case SDL_MOUSEWHEEL:GarageWheel(message.wheel.y*120*(message.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-1:1));break;
        case SDL_MOUSEBUTTONUP:if(message.button.button==SDL_BUTTON_LEFT)GaragePointer(message.button.x,message.button.y,false);break;
        case SDL_MOUSEMOTION:
            GaragePointer(message.motion.x,message.motion.y,(message.motion.state&SDL_BUTTON_LMASK)!=0);
            events_.push_back({EventType::PointerMove, Key::None, message.motion.x, message.motion.y}); break;
        case SDL_MOUSEBUTTONDOWN:
            if(message.button.button==SDL_BUTTON_LEFT)GaragePointer(message.button.x,message.button.y,true);
            if (message.button.button == SDL_BUTTON_LEFT)
                events_.push_back({EventType::PointerPress, Key::None, message.button.x, message.button.y});
            break;
        case SDL_CONTROLLERBUTTONDOWN: {
            // SDL broadcasts controller events to every window. Match the
            // device sampled by ReadDrivingInput and keep background windows
            // from accepting a menu choice or dismissing a dialog.
            if (!window_ ||
                !(SDL_GetWindowFlags(static_cast<SDL_Window*>(window_)) & SDL_WINDOW_INPUT_FOCUS) ||
                !controller_ || message.cbutton.which != SDL_JoystickInstanceID(
                    SDL_GameControllerGetJoystick(static_cast<SDL_GameController*>(controller_)))) break;
            pointerFromMouse_=false;
            Key key = Key::None;
            switch (message.cbutton.button) {
            case SDL_CONTROLLER_BUTTON_DPAD_UP: key = Key::Up; break;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN: key = Key::Down; break;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT: key = Key::Left; break;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: key = Key::Right; break;
            case SDL_CONTROLLER_BUTTON_A: case SDL_CONTROLLER_BUTTON_START: key = Key::Accept; break;
            case SDL_CONTROLLER_BUTTON_B: key = Key::Back; break;
            case SDL_CONTROLLER_BUTTON_BACK: key = Key::Showcase; break;
            case SDL_CONTROLLER_BUTTON_Y: key = Key::Statistics; break;
            case SDL_CONTROLLER_BUTTON_X: key = Key::Button4; break;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: key = Key::LeftShoulder; break;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: key = Key::RightShoulder; break;
            }
            Event event{EventType::KeyPress, key};
            event.binding = PadButton(message.cbutton.button);
            event.bindingPress = event.binding.kind != 0;
            if (key != Key::None || event.bindingPress) events_.push_back(event);
            break;
        }
        }
    }
    gamepadConnected_ = controller_ && SDL_GameControllerGetAttached(static_cast<SDL_GameController*>(controller_));
    if (gamepadConnected_) {
        auto* pad = static_cast<SDL_GameController*>(controller_);
        const bool active = window_ && (SDL_GetWindowFlags(static_cast<SDL_Window*>(window_)) & SDL_WINDOW_INPUT_FOCUS);
        garagePadHeading_=active ? SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_LEFT)-
                                   SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_RIGHT) : 0;
        garagePadElevation_=active ? SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_UP)-
                                     SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_DOWN) : 0;
        const auto readings = SdlPadReadings(pad);
        std::array<float, 6> axes{};
        for (unsigned i = 0; i < axes.size(); ++i)
            axes[i] = (static_cast<int>(readings[i]) - 32768) / 32768.f;
        QueuePadAxes(axes, active);
    } else {
        bindingAxes_.fill(0);
        garagePadHeading_=garagePadElevation_=0;
    }
#endif
    RefreshPadDevice();
    if (events_.empty()) return false;

    event = std::move(events_.front());
    events_.pop_front();
    if (event.type == EventType::KeyPress && event.binding.kind) {
        lastInputWasPad_ = event.binding.kind != 1;
        if (lastInputWasPad_) pointerFromMouse_ = false;
    } else if (event.type == EventType::PointerMove ||
               (event.type == EventType::PointerPress && pointerFromMouse_)) {
        lastInputWasPad_ = false;
    }
    if (event.type == EventType::PointerMove || event.type == EventType::PointerPress) {
        if (event.type == EventType::PointerMove) pointerFromMouse_=true;
        // Presentation stretches the render buffer over the actual client area.
        // The FE hit rectangles are expressed in render-buffer pixels.
        int clientWidth = 0, clientHeight = 0;
#ifdef _WIN32
        RECT client{};
        if (GetClientRect(static_cast<HWND>(window_), &client)) {
            clientWidth = client.right;
            clientHeight = client.bottom;
        }
#else
        SDL_GetWindowSize(static_cast<SDL_Window*>(window_), &clientWidth, &clientHeight);
#endif
        if (clientWidth > 0 && clientHeight > 0) {
            event.x = int(std::int64_t(event.x) * width_ / clientWidth);
            event.y = int(std::int64_t(event.y) * height_ / clientHeight);
        }
    }
    return true;
}

input::native::DrivingFrame Window::ReadDrivingInput() {
    input::native::DrivingDevices sample;
#ifdef _WIN32
    const bool active = window_ && GetForegroundWindow() == static_cast<HWND>(window_);
    if (active) {
        // DIK is the set-1 hardware scan code with bit 7 denoting E0.
        for (unsigned scan = 1; scan < sample.keys.size(); ++scan) {
            sample.pressedKeys[scan] = pressedScanCodes_[scan];
            const unsigned extended = (scan & 0x7fu) | ((scan & 0x80u) ? 0xe000u : 0u);
            const unsigned key = MapVirtualKeyW(extended, MAPVK_VSC_TO_VK_EX);
            sample.keys[scan] = key && (GetAsyncKeyState(key) & 0x8000);
        }
    }
    XINPUT_STATE state{};
    if (active && ReadController(controllerApi_,controllerIndex_,nextControllerScan_,state)) {
        sample.padConnected = true;
        const auto& pad = state.Gamepad;
        sample.axes = {pad.sThumbLX / 32768.0f, -pad.sThumbLY / 32768.0f,
            (static_cast<float>(pad.bLeftTrigger) - pad.bRightTrigger) / 255.0f};
        sample.rotation = {pad.sThumbRX / 32768.0f, -pad.sThumbRY / 32768.0f, 0};
        constexpr WORD buttons[]{XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,
            XINPUT_GAMEPAD_Y,XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,
            XINPUT_GAMEPAD_BACK,XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB};
        for (unsigned i = 0; i < std::size(buttons); ++i) sample.buttons[i] = (pad.wButtons & buttons[i]) != 0;
        constexpr WORD hats[]{XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_RIGHT,
            XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_LEFT};
        for (unsigned i = 0; i < std::size(hats); ++i) sample.hat[i] = (pad.wButtons & hats[i]) != 0;
    }
    // Preserve the established deadzone policy: cut the neutral region without
    // rescaling the slope, and use half the right-stick percentage.
    const auto deadzone = [](float& value, unsigned percent, unsigned divisor) {
        if (std::abs(value) <= static_cast<float>(percent) / divisor) value = 0;
    };
    for (unsigned axis = 0; axis < 2; ++axis) {
        deadzone(sample.axes[axis], LeftStickDeadzone(), 100);
        deadzone(sample.rotation[axis], RightStickDeadzone(), 200);
    }
#else
    const bool active = window_ && (SDL_GetWindowFlags(static_cast<SDL_Window*>(window_)) & SDL_WINDOW_INPUT_FOCUS);
    if (active) {
        int count = 0;
        const auto* keys = SDL_GetKeyboardState(&count);
        for (unsigned dik = 1; dik < sample.keys.size(); ++dik) {
            const auto scan = SdlScan(dik);
            sample.keys[dik] = scan != SDL_SCANCODE_UNKNOWN && scan < count && keys[scan];
            sample.pressedKeys[dik] = scan != SDL_SCANCODE_UNKNOWN && pressedScanCodes_[scan];
        }
    }
    if (controller_ && !SDL_GameControllerGetAttached(static_cast<SDL_GameController*>(controller_))) {
        SDL_GameControllerClose(static_cast<SDL_GameController*>(controller_)); controller_ = nullptr;
    }
    if (!controller_) {
        for (int device = 0; device < SDL_NumJoysticks(); ++device) {
            if (!SDL_IsGameController(device)) continue;
            controller_ = SDL_GameControllerOpen(device);
            if (controller_) break;
        }
    }
    if (active && controller_) {
        auto* pad = static_cast<SDL_GameController*>(controller_);
        SDL_GameControllerUpdate();
        const auto readings = SdlPadReadings(pad);
        const auto left = LeftStickDeadzone();
        const double right = RightStickDeadzone() * 0.5;
        using input::native::DrivingPadAxis;
        sample.padConnected = true;
        sample.axes = {DrivingPadAxis(readings[0], left), DrivingPadAxis(readings[1], left),
            DrivingPadAxis(readings[2])};
        sample.rotation = {DrivingPadAxis(readings[3], right), DrivingPadAxis(readings[4], right),
            DrivingPadAxis(readings[5])};
        constexpr SDL_GameControllerButton buttons[]{SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,
            SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
            SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_START,
            SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK,SDL_CONTROLLER_BUTTON_GUIDE};
        for (unsigned i = 0; i < std::size(buttons); ++i) sample.buttons[i] = SDL_GameControllerGetButton(pad, buttons[i]);
        constexpr SDL_GameControllerButton hats[]{SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
            SDL_CONTROLLER_BUTTON_DPAD_DOWN,SDL_CONTROLLER_BUTTON_DPAD_LEFT};
        for (unsigned i = 0; i < std::size(hats); ++i) sample.hat[i] = SDL_GameControllerGetButton(pad, hats[i]);
    }
#endif
    pressedScanCodes_.fill(false);
    RefreshPadDevice();
    return drivingInput_.Update(sample);
}

bool Window::ApplyPendingVideoSettings() {
    if(device_&&!inFrame_) {
        const unsigned quality=ReadNativeAntiAliasingQuality();
        const unsigned samples=NativeAntiAliasingSamples(quality,antiAliasingSupport_,ConfiguredRenderBackend()==RenderBackend::Vulkan);
        unsigned requestedWidth=ConfiguredScreenWidth(),requestedHeight=ConfiguredScreenHeight();
        if(samples!=antiAliasingSamples_ || requestedWidth!=width_ || requestedHeight!=height_) {
            // Reset publishes the current screen mode to the device too, so
            // apply the host mode first instead of swallowing its pending edit.
            if(!window::ApplyScreenMode(window_,requestedWidth,requestedHeight))return false;
            requestedWidth=ConfiguredScreenWidth();requestedHeight=ConfiguredScreenHeight();
            render::Presentation presentation;
            presentation.width=requestedWidth;presentation.height=requestedHeight;presentation.window=window_;
            presentation.samples=samples;presentation.vsync=VSyncEnabled();
            if(render::ResetDevice(device_,presentation)<0) {
                LogWarn("Native video preview failed; restoring %ux%u, quality %u",width_,height_,antiAliasingQuality_);
                if(!SaveAntiAliasingQuality(antiAliasingQuality_) || !SaveScreenResolution(width_,height_) ||
                   !window::ApplyScreenMode(window_,width_,height_))return false;
                presentation.width=width_;presentation.height=height_;
                presentation.samples=antiAliasingSamples_;
                if(render::ResetDevice(device_,presentation)<0)return false;
            } else {
                antiAliasingSamples_=samples;
                width_=requestedWidth;height_=requestedHeight;
            }
        }
        antiAliasingQuality_=ReadNativeAntiAliasingQuality();
    }
    return device_ && !inFrame_;
}

bool Window::Begin() {
#if defined(__x86_64__)
    if(device_ && !missingProfileCoordinatorReported_ &&
       ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360 &&
       render::native::ActiveGraphicsProfile(device_)!=GraphicsProfile::Xbox360 &&
       !render::native::GraphicsProfileCoordinatorRegistered(device_)) {
        // The native catalog/gamma backend is present, but the game-side
        // coordinator and its legacy owners are not linked into this path.
        // Keep the request pending: rejecting it through BeginFrame would
        // overwrite the user's saved Xbox selection with the active PC bank.
        LogWarn("Xbox360 graphics profile requested; native frontend keeps active material profile %u. "
                "The isolated native HDR/VT stage is prepared by scene owners. "
                "Missing full-profile coordinator and producers: "
                "profile texture/cubemap overlay, Attrib scene-environment bindings, "
                "global/material/weather parameters, exclusive geometry/rain owners. "
                "Xbox shader catalog and gamma backend alone are insufficient; saved selection is unchanged.",
                static_cast<unsigned>(render::native::ActiveGraphicsProfile(device_)));
        missingProfileCoordinatorReported_=true;
    }
#endif
    if (!device_ || inFrame_) return false;
    if(render::BeginFrame(device_)<0){time::AbortNativePresentedFrame();return false;}
    const unsigned rate=SelectedSimulationRate();
    if(!time::PrepareNativePresentedFrame(1.f/static_cast<float>(rate?rate:60))){
        render::EndFrame(device_);time::AbortNativePresentedFrame();return false;
    }
    inFrame_ = true;
    if(render::Clear(device_,0,nullptr,1,0xff000000u,1,0)<0){
        render::EndFrame(device_);inFrame_=false;time::AbortNativePresentedFrame();return false;
    }
    return true;
}

bool Window::Draw(std::span<const Vertex> vertices, void* texture, bool additive) {
    if (!inFrame_ || !texture || vertices.size() % 3) return false;
    std::vector<Vertex> transformed(vertices.begin(), vertices.end());
    for (auto& vertex : transformed) {
        vertex.x = vertex.x * (2.0f / width_) - 1.0f;
        vertex.y = 1.0f - vertex.y * (2.0f / height_);
    }
    render::MaterialSetTexture(material_, render::FindMaterialParameter(material_, "diffusemap"), texture);
    unsigned passes = 0;
    if (render::BeginMaterial(material_, &passes, 0) < 0) return false;
    bool okay = true;
    for (unsigned pass = 0; pass < passes && okay; ++pass) {
        if (render::BeginMaterialPass(material_, pass) < 0) { okay = false; break; }
        auto state = render::GetPipelineState(device_);
        state.depth.test = state.depth.write = false;
        state.raster.cull = render::gpu::CullMode::None;
        state.blend.enabled = true;
        state.blend.source = render::gpu::BlendFactor::SourceAlpha;
        state.blend.destination = additive ? render::gpu::BlendFactor::One : render::gpu::BlendFactor::InverseSourceAlpha;
        okay = render::SetSurfaceVertexLayout(device_, render::SurfaceVertexLayout::PositionColourUv2) >= 0 &&
            render::SetPipelineState(device_, state) >= 0 &&
            render::SubmitVertices(device_, render::gpu::Primitive::Triangles,
                static_cast<unsigned>(transformed.size()), transformed.data(), sizeof(Vertex)) >= 0;
        okay = render::EndMaterialPass(material_) >= 0 && okay;
    }
    return render::EndMaterial(material_) >= 0 && okay;
}

void Window::UseMenuPointer(bool enabled) {
    if (menuPointer_==enabled) return;
    menuPointer_=enabled;
#ifdef _WIN32
    POINT point{};
    if (GetCursorPos(&point) && WindowFromPoint(point)==static_cast<HWND>(window_))
        SendMessageA(static_cast<HWND>(window_),WM_SETCURSOR,reinterpret_cast<WPARAM>(window_),MAKELPARAM(HTCLIENT,WM_MOUSEMOVE));
#else
    SDL_ShowCursor(enabled?SDL_DISABLE:SDL_ENABLE);
#endif
}

bool Window::DrawMenuPointer(void* image,unsigned textureWidth,unsigned textureHeight) {
    UseMenuPointer(image!=nullptr);
    if (!image || !pointerFromMouse_) return true;
    int x=0,y=0,clientWidth=0,clientHeight=0;
#ifdef _WIN32
    const auto hwnd=static_cast<HWND>(window_);
    POINT point{};
    RECT area{};
    if (!GetCursorPos(&point) || WindowFromPoint(point)!=hwnd ||
        !ScreenToClient(hwnd,&point) || !GetClientRect(hwnd,&area)) return true;
    x=point.x; y=point.y; clientWidth=area.right; clientHeight=area.bottom;
#else
    const auto window=static_cast<SDL_Window*>(window_);
    if (SDL_GetMouseFocus()!=window) return true;
    SDL_GetMouseState(&x,&y);
    SDL_GetWindowSize(window,&clientWidth,&clientHeight);
#endif
    if (x<0 || y<0 || x>=clientWidth || y>=clientHeight) return true;
    // DrawPointer_56FDB0 uses the texture's authored size in FE screen units.
    const float left=float(x)*width_/clientWidth,top=float(y)*height_/clientHeight;
    const float scale=std::min(width_/640.f,height_/480.f);
    const float right=left+textureWidth*scale,bottom=top+textureHeight*scale;
    constexpr unsigned colour=0x80808080u;
    const Vertex a{left,top,0,colour,0,0},b{right,top,0,colour,1,0};
    const Vertex c{right,bottom,0,colour,1,1},d{left,bottom,0,colour,0,1};
    const Vertex vertices[]{a,b,c,a,c,d};
    return Draw(vertices,image);
}

bool Window::DrawMasked(std::span<const MaskedVertex> vertices,void* texture,void* mask) {
    if(!inFrame_||!texture||!mask||vertices.size()%3)return false;
    if(!maskedMaterial_) {
        if(render::CreateMaterial(device_,"fe_mask",nullptr,&maskedMaterial_)<0)return false;
        for(unsigned i=0;i<render::TechniqueCount(maskedMaterial_);++i){
            auto* technique=render::TechniqueAt(maskedMaterial_,i);
            if(std::string_view(render::TechniqueName(technique))=="world")
                if(render::SelectTechnique(maskedMaterial_,technique)<0)return false;
        }
        const float identity[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        render::MaterialSetMatrix(maskedMaterial_,render::FindMaterialParameter(maskedMaterial_,"WorldViewProj"),identity);
        const unsigned blend[]{0,0,1,unsigned(render::gpu::BlendFactor::SourceAlpha),unsigned(render::gpu::BlendFactor::InverseSourceAlpha)};
        render::MaterialSetIntArray(maskedMaterial_,render::FindMaterialParameter(maskedMaterial_,"BlendState"),blend,5);
        render::MaterialSetInt(maskedMaterial_,render::FindMaterialParameter(maskedMaterial_,"FEColorWriteFlag"),15);
    }
    const unsigned filtering=ReadNativeTextureFilteringLevel();
    if(maskedFilteringLevel_!=filtering) {
        render::DeviceFeatures features;
        render::AdapterInfo adapter;
        if(render::DeviceCapabilities(device_,&features)<0 || render::QueryAdapter(api_,0,&adapter)<0)return false;
        // ShaderResources::ApplyDefaults (6C5E60) initializes fe_mask's
        // sampler parameters on i686. FS15 consumes these dynamic bindings;
        // their raw zero defaults otherwise select nearest for masked maps.
        const auto sampler=NativeTextureFiltering(filtering,features,adapter.vendorId);
        for(const auto& [name,value]:{
                std::pair{"BaseMinTextureFilter",unsigned(sampler.minFilter)},
                std::pair{"BaseMagTextureFilter",unsigned(sampler.magFilter)},
                std::pair{"BaseMipTextureFilter",unsigned(sampler.mipFilter)},
                std::pair{"BaseTextureFilterParam",sampler.anisotropy}})
            if(render::MaterialSetInt(maskedMaterial_,render::FindMaterialParameter(maskedMaterial_,name),value)<0)return false;
        maskedFilteringLevel_=filtering;
    }
    std::vector<MaskedVertex> transformed(vertices.begin(),vertices.end());
    for(auto& vertex:transformed){
        vertex.point.x=vertex.point.x*(2.f/width_)-1.f;
        vertex.point.y=1.f-vertex.point.y*(2.f/height_);
    }
    render::MaterialSetTexture(maskedMaterial_,render::FindMaterialParameter(maskedMaterial_,"diffusemap"),texture);
    render::MaterialSetTexture(maskedMaterial_,render::FindMaterialParameter(maskedMaterial_,"femaskmap"),mask);
    unsigned passes=0;if(render::BeginMaterial(maskedMaterial_,&passes,0)<0)return false;
    bool okay=true;
    for(unsigned pass=0;pass<passes&&okay;++pass){
        if(render::BeginMaterialPass(maskedMaterial_,pass)<0){okay=false;break;}
        auto state=render::GetPipelineState(device_);
        state.depth.test=state.depth.write=false;state.raster.cull=render::gpu::CullMode::None;
        state.blend.enabled=true;state.blend.source=render::gpu::BlendFactor::SourceAlpha;
        state.blend.destination=render::gpu::BlendFactor::InverseSourceAlpha;
        okay=render::SetSurfaceVertexLayout(device_,render::SurfaceVertexLayout::PositionColourTwoUv2)>=0&&
            render::SetPipelineState(device_,state)>=0&&render::SubmitVertices(device_,render::gpu::Primitive::Triangles,
                unsigned(transformed.size()),transformed.data(),sizeof(MaskedVertex))>=0;
        okay=render::EndMaterialPass(maskedMaterial_)>=0&&okay;
    }
    return render::EndMaterial(maskedMaterial_)>=0&&okay;
}

bool Window::End(bool pillarbox) {
    if (!inFrame_) {time::AbortNativePresentedFrame();return false;}
    // Match the i686 end-scene mask after all splash and movie layers.
    if (pillarbox) {
        const int edge = static_cast<int>((width_ - height_ * (16.0f / 9.0f)) * 0.5f);
        if (edge > 0) {
            const int w = static_cast<int>(width_), h = static_cast<int>(height_);
            const render::gpu::Rect bars[]{{0, 0, edge, h}, {w - edge, 0, w, h}};
            if (render::Clear(device_,2,bars,1,0xff000000u,1,0)<0){
                render::EndFrame(device_);inFrame_=false;time::AbortNativePresentedFrame();return false;
            }
        }
    }
    inFrame_ = false;
    const bool presented=render::EndFrame(device_) >= 0 && render::Present(device_) >= 0;
    // FrameRenderer::PresentFrame then ePostDisplay504D00 clears725550.
    ::nfs::render::AccumulationBuffer::CompleteFlush();
    if(presented)time::CompleteNativePresentedFrame();
    else time::AbortNativePresentedFrame();
    return presented;
}
} // namespace nfs::platform::frontend
