#include "game/render/original_data/screenshot_request_slot.h"
#include "game/frontend/original_data/window_and_text_slots.h"
#include "game/frontend/legacy/window_paint_storage.h"
#include "game/frontend/text/text_input_tracker.h"
#include "platform/imports.h"
#include "game/runtime/process_state.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "core/hook.h"
#include "core/config.h"
#include "platform/window.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/text/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void AdvanceCursor_6c2470(int step);
void PublishSettingsToRegistry_6c1f10();
}  // namespace nfs::frontend
namespace nfs::sweep29 {
void HandleTextKey_6d24e0(char code);
}  // namespace nfs::sweep29



// 0x006DB6C0, 700 bytes, stdcall, `ret 0x10` -- the window procedure. One
// caller in the image, 0x006E69F0, which registers it; the rest of its traffic
// comes from USER32.
//
// The four words are the ones the API names: the window at [esp+0x10], the
// message at [esp+0x14] (taken into esi at 0x006DB6C2, before the third push,
// so it reads as [esp+0x10] there), the first parameter at [esp+0x18] and the
// second at [esp+0x1C], all measured from esp after the three register pushes.
//
// The dispatch is three jump tables, read out of the image rather than
// guessed:
//   0x006DB97C with its byte index at 0x006DB990 covers messages 2..0xF, and
//     only 0x2, 0x5, 0x6 and 0xF go anywhere.
//   0x006DB9A0 with its index at 0x006DB9B8 covers the first parameter of
//     0x100 over 0x23..0x7B, and only 0x23, 0x24, 0x25, 0x27 and 0x7B go
//     anywhere.
//   0x006DBA14 with its index at 0x006DBA28 covers messages 0x112..0x204, and
//     only 0x112, 0x201, 0x202 and 0x204 go anywhere.
// Everything else, and every arm that does not return by itself, ends at
// 0x006DB95D -- DefWindowProcA with the four words as they came in.
//
// Eight of the calls are imports, taken through their own slots: BeginPaint
// 0x00890324, EndPaint 0x00890328, PostMessageA 0x0089032C, IsIconic
// 0x00890330, PostQuitMessage 0x00890334, SetCapture 0x00890338,
// ReleaseCapture 0x0089033C, DefWindowProcA 0x00890340.
//
// `neg eax; sbb eax,eax; inc eax` at 0x006DB7A2 is IsIconic's answer turned
// round: one when it said zero.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The paint structure the two paint calls share.
constexpr auto kPaintStruct = [] { return ::nfs::frontend::WindowPaintStorageAddress(); };

// The globals the arms leave their answers in.
constexpr auto kFocusState = NFS_DATA_LOCATION(bss_00982C50);   // last reported focus
constexpr auto kVisible = NFS_DATA_LOCATION(frontendWindowActive);      // not iconic / activated
constexpr auto kControlHeld = NFS_DATA_LOCATION(bss_00982C48);  // VK_CONTROL is down
constexpr auto kCapture = NFS_DATA_LOCATION(screenshotRequested);      // VK_F12
constexpr auto kStep = NFS_DATA_LOCATION(lineEditorCapacity);         // the page step
constexpr auto kLastChar = NFS_DATA_LOCATION(bss_00982C2D);     // the last character
// The object the focus arm steps.
constexpr auto kSession = NFS_DATA_LOCATION(bss_00911FA8);

// The import slots, called through the slot as the original calls them.
constexpr unsigned kBeginPaint = 0x00890324u;
constexpr unsigned kEndPaint = 0x00890328u;
constexpr unsigned kPostMessage = 0x0089032cu;
constexpr unsigned kIsIconic = 0x00890330u;
constexpr unsigned kPostQuit = 0x00890334u;
constexpr unsigned kSetCapture = 0x00890338u;
constexpr unsigned kReleaseCapture = 0x0089033cu;
constexpr unsigned kDefProc = 0x00890340u;

using PaintFn = void* NFS_STDCALL(void* window, void* paint);
using PostMessageFn = int NFS_STDCALL(void* window, unsigned message,
                                      unsigned first, long second);
using IsIconicFn = int NFS_STDCALL(void* window);
using PostQuitFn = void NFS_STDCALL(int code);
using CaptureFn = void* NFS_STDCALL(void* window);
using ReleaseCaptureFn = int NFS_STDCALL();
using DefProcFn = long NFS_STDCALL(void* window, unsigned message,
                                   unsigned first, long second);

// 0x004D0610: thiscall, one stack word, `ret 0x4`. Still the original's; the
// word is a float, handed over as its bits.
using StepSessionFn = void NFS_THISCALL(void* self, unsigned step);
// 0x006C2470: cdecl, one stack word. Ours: nfs::frontend::AdvanceCursor_6c2470.
using AdvanceFn = void(int step);
// 0x006D24E0: cdecl, one stack word. Ours: nfs::sweep29::HandleTextKey_6d24e0.
using TextKeyFn = void(char code);
// 0x006C1F10: cdecl, no arguments. Ours:
// nfs::frontend::PublishSettingsToRegistry_6c1f10.
using SaveFn = void();

}  // namespace

long NFS_STDCALL WindowProcedure_6db6c0(void* window, unsigned message,
                                        unsigned first, long second) {
    switch (message) {
        case 0x20: {  // WM_SETCURSOR: hide only over our client area.
            if (::nfs::ConfiguredScreenMode() == ::nfs::ScreenMode::Borderless &&
                (static_cast<unsigned>(second) & 0xffffu) == 1u) {
                ::nfs::platform::window::SetPointer(nullptr);
                return 1;
            }
            break;
        }
        case 0x2: {  // WM_DESTROY
            ::nfs::Named<SaveFn>(&::nfs::frontend::PublishSettingsToRegistry_6c1f10)();
            Global<PostQuitFn*>(NFS_IMPORT_AT(PostQuitMessage))(0);
            return 0;
        }

        case 0x5: {  // WM_SIZE
            Global<PostMessageFn*>(NFS_IMPORT_AT(PostMessageA))(window, 0xfu, 0u, 0);
            Global<unsigned>(NFS_LOCATION_ADDRESS(kVisible)) =
                Global<IsIconicFn*>(NFS_IMPORT_AT(IsIconic))(window) == 0 ? 1u : 0u;
            return 0;
        }

        case 0x6: {  // WM_ACTIVATE
            const unsigned char lost =
                static_cast<unsigned short>(first) == 0u ? 1u : 0u;
            if (Global<void*>(NFS_LOCATION_ADDRESS(kSession)) == nullptr) {
                break;
            }
            if (lost == Global<unsigned char>(NFS_LOCATION_ADDRESS(kFocusState))) {
                break;
            }
            ::nfs::audio::SoundChannelFlags::Apply(
                lost, 0x10, reinterpret_cast<void*>(NFS_AT(rdata_008AFEC0)));  // "LostFocus"
            if (lost != 0u) {
                ::nfs::CodeAt<StepSessionFn>(0x004d0610u)(
                    Global<void*>(NFS_LOCATION_ADDRESS(kSession)), 0x3dcccccdu);  // 0.1f
            }
            Global<unsigned char>(NFS_LOCATION_ADDRESS(kFocusState)) = lost;
            break;
        }

        case 0xf: {  // WM_PAINT
            Global<PaintFn*>(NFS_IMPORT_AT(BeginPaint))(
                window, reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPaintStruct)));
            Global<PaintFn*>(NFS_IMPORT_AT(EndPaint))(
                window, reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPaintStruct)));
            break;
        }

        case 0x10: {  // WM_CLOSE
            ::nfs::game::ProcessState::RequestQuitOnce();
            return 0;
        }

        case 0x1c: {  // WM_ACTIVATEAPP
            Global<unsigned>(NFS_LOCATION_ADDRESS(kVisible)) = first;
            break;
        }

        case 0x100: {  // WM_KEYDOWN
            switch (first) {
                case 0x23:  // VK_END
                    ::nfs::Named<AdvanceFn>(&::nfs::frontend::AdvanceCursor_6c2470)(
                        Global<int>(NFS_LOCATION_ADDRESS(kStep)));
                    break;
                case 0x24: {  // VK_HOME
                    const int step = Global<int>(NFS_LOCATION_ADDRESS(kStep));
                    ::nfs::Named<AdvanceFn>(&::nfs::frontend::AdvanceCursor_6c2470)(-step);
                    break;
                }
                case 0x25:  // VK_LEFT
                    ::nfs::Named<AdvanceFn>(&::nfs::frontend::AdvanceCursor_6c2470)(-1);
                    break;
                case 0x27:  // VK_RIGHT
                    ::nfs::Named<AdvanceFn>(&::nfs::frontend::AdvanceCursor_6c2470)(1);
                    break;
                case 0x7b:  // VK_F12
                    Global<unsigned>(NFS_LOCATION_ADDRESS(kCapture)) = 1u;
                    break;
                default:
                    break;
            }
            if (first == 0x11u) {  // VK_CONTROL
                Global<unsigned>(NFS_LOCATION_ADDRESS(kControlHeld)) = 1u;
            }
            break;
        }

        case 0x101: {  // WM_KEYUP
            if (first == 0x11u) {
                Global<unsigned>(NFS_LOCATION_ADDRESS(kControlHeld)) = 0u;
            }
            break;
        }

        case 0x102: {  // WM_CHAR
            TextInputTracker::DispatchCharacter(__builtin_bit_cast(int, first));
            Global<unsigned char>(NFS_LOCATION_ADDRESS(kLastChar)) =
                static_cast<unsigned char>(first);
            ::nfs::Named<TextKeyFn>(&::nfs::sweep29::HandleTextKey_6d24e0)(static_cast<char>(first));
            break;
        }

        case 0x112: {  // WM_SYSCOMMAND
            if (first == 0xf140u || first == 0xf170u) {
                return 0;  // SC_SCREENSAVE and SC_MONITORPOWER
            }
            break;
        }

        case 0x201:    // WM_LBUTTONDOWN
        case 0x204: {  // WM_RBUTTONDOWN
            Global<CaptureFn*>(NFS_IMPORT_AT(SetCapture))(window);
            break;
        }

        case 0x202:    // WM_LBUTTONUP
        case 0x205: {  // WM_RBUTTONUP
            Global<ReleaseCaptureFn*>(NFS_IMPORT_AT(ReleaseCapture))();
            break;
        }

        case 0x20a:    // WM_MOUSEWHEEL
        case 0x30f: {  // WM_QUERYNEWPALETTE
            return 0;
        }

        case 0x311: {  // WM_PALETTECHANGED
            if (window != reinterpret_cast<void*>(first)) {
                return 0;
            }
            break;
        }

        default:
            break;
    }

    return Global<DefProcFn*>(NFS_IMPORT_AT(DefWindowProcA))(window, message, first, second);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006db6c0, nfs::frontend::WindowProcedure_6db6c0);
NFS_DIAGNOSTIC_CODE(0x006db6c0, nfs::frontend::WindowProcedure_6db6c0);
