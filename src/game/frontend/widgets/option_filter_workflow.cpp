#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/packages/fepackage.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widescreen.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool PointInBounds_54e760(float x, float y, void* object);
using PointInBounds_54e760Fn = bool(float x, float y, void* object);
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted);
void NFS_THISCALL SetValue_79c7d0(void* self, int value, unsigned char flag);
void NFS_THISCALL StepListPointer_5a5540(void* self);
void SelectAttachedByKey_515e90(const char* name, const void* key);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
}  // namespace nfs::frontend
namespace nfs::str {
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::net {
}
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::sweep52 {
bool Sync_5360a0();
}  // namespace nfs::sweep52

// 0x00554DF0: keep the public caption[32] alive for the whole frame.
// Pointer counters are read vertically first and rounded through volatile F32
// slots; the four tab tests share one rounded pair (original 0x00554F00).
// Widget callbacks may change the gate and selected pane: retain late reads.
// Settled-time comparisons stay wide; wheel ==, > and < tests remain distinct.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

constexpr auto kScreens = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kHalfHeight = [] { return NFS_ADDR(::nfs::frontend::FrontendReferenceHalfHeight()); };
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);   // 0.0f
constexpr auto kScale = NFS_DATA_LOCATION(sharedQuarterMillisecond);  // 0.00025f
constexpr auto kDelay = NFS_DATA_LOCATION(data_008F42C0);  // 0.75f
constexpr auto kTicks = NFS_DATA_LOCATION(publishedWallClockTicks);
constexpr auto kStamp = NFS_DATA_LOCATION(bss_0091D4A8);
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);      // ""
constexpr auto kHighlight = NFS_DATA_LOCATION(rdata_0089EC68);  // "High_Light_%d"
constexpr auto kFilters = NFS_DATA_LOCATION(rdata_0089EC54);    // "UI_OLFilters.fng"

// 0x0054E890: the same question with the pointer read inside and the gate byte
// 0x00987F71 in front of it. cdecl over one word, replaced by
// nfs::frontend::CheckCounters<1>.
using CheckFn = unsigned char(void* widget);

// 0x00586CA0: where in the list the given child stands. thiscall, `ret 0x4`.
using IndexFn = unsigned NFS_THISCALL(void* self, const void* wanted);

// 0x005A5540 and 0x00589900: one step of the list pointer and one of the drag.
// thiscall, nothing on the stack, bare `ret`.
using StepFn = void NFS_THISCALL(void* self);

// 0x00515E20 and 0x005AF1C0: format into a fixed buffer, and the hash of the
// upper-cased text. Both cdecl.
using FormatFn = int (char* out, unsigned size, const char* format, ...);
using HashFn = unsigned(const char* text);

// 0x00516AF0 and 0x005B8550: the screen by name, and the widget under it by
// key. Both thiscall, `ret 0x4`.


// 0x00524920: select a child of a named screen. cdecl over four words.
using SelectChildFn = void(const char* screen, const void* key,
                           const void* childKey, char alsoClear);

// 0x00515E90: select whatever is attached to the named screen. cdecl over two
// words.
using SelectAttachedFn = void(const char* name, const void* key);

// 0x005360A0: our replacement answers a flag and takes nothing -- the original
// is thiscall with `this` in ecx and never reads it.
using SyncFn = bool();

// 0x00525940: put a screen up. thiscall, `ret 0x10`.
using OpenFn = void NFS_THISCALL(void* self, const char* name, void* payload,
                                 void* extra, char quiet);

// 0x0079BAC0 and 0x0079C7D0: the settings owner and one of its five filter
// flags. The second is not ours: thiscall, `ret 0x8`.
using SingletonFn = void*();
using PublishFn = void NFS_THISCALL(void* owner, int index,
                                    unsigned char value);

// 0x005865E0: the delayed announcement. Not ours: thiscall, `ret 0x14`.
using AnnounceFn = void NFS_THISCALL(void* self, unsigned key, unsigned flag,
                                     const char* first, const char* second,
                                     unsigned kind);

// The two counters turned into floats, in the order the original reads them:
// the vertical one first. Both go out through a slot because at 0x00554F00 the
// original writes them with `fstp DWORD` and reads them straight back.
struct Pointer {
    float x;
    float y;
};

Pointer ReadPointer() {
    volatile float y = static_cast<long double>(input::CursorState::Global().y) -
                       Global<float>(NFS_LOCATION_ADDRESS(kHalfHeight));
    volatile float x = static_cast<long double>(input::CursorState::Global().x) -
                       ::nfs::frontend::widescreen::HudHalfWidth();
    const Pointer at = {x, y};
    return at;
}

bool Hit(const Pointer& at, void* widget) {
    return ::nfs::Named<::nfs::frontend::PointInBounds_54e760Fn>(&::nfs::frontend::PointInBounds_54e760)(at.x, at.y, widget) != 0u;
}

bool Hit(void* widget) {
    const Pointer at = ReadPointer();
    return Hit(at, widget);
}

bool Counters(void* widget) {
    return ::nfs::CodeAt<CheckFn>(0x0054e890u)(widget) != 0u;
}

const char* ScreenName(void* self) {
    return At<const char*>(self, 0x10);
}

// The lookup the original writes out nine times over: the screen this object
// names, and the widget of the given key under it. Every failure on the way
// leaves a null.
void* Widget(void* self, unsigned key) {
    const char* const name = ScreenName(self);
    if (name == nullptr) {
        return nullptr;
    }
    void* const screen =
        ScreenPackageStack::FindCurrentPackage(name);
    if (screen == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(screen)->FindObjectByHash(key);
}

// The entry of the key is made current and its word at +0x10 cleared. The
// original spells this out at every site; it is one shape and one guard.
void MakeCurrent(void* node, unsigned key) {
    void* const entry = static_cast<FEObject*>(node)->FindScript(
        reinterpret_cast<const void*>(key));
    if (entry == nullptr) {
        return;
    }
    static_cast<FEObject*>(node)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0u;
}

void Tell(unsigned key, const char* name) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kScreens))), key,
        name, -1, 0xff);
}

// One of the five filter switches. They differ in four numbers and nothing
// else: the widget that answers the pointer, the widget that carries the two
// entries, the byte of `this` that holds the state, and the index the settings
// owner knows it by.
void ToggleFilter(void* self, unsigned boundsKey, unsigned entryKey,
                  unsigned flagOffset, int index) {
    void* const bounds = Widget(self, boundsKey);
    void* const entry = Widget(self, entryKey);

    bool pressed = false;
    if (input::CursorState::Global().buttons[0].pressed != 0u) {
        pressed = Hit(bounds);
    }
    if (!pressed && !Counters(entry)) {
        return;
    }

    unsigned char& flag = At<unsigned char>(self, flagOffset);
    if (entry != nullptr) {
        MakeCurrent(entry, flag != 0u ? 0x172143bfu : 0xc721e3ecu);
    }

    const unsigned char now = (flag == 0u) ? 1u : 0u;
    flag = now;
    ::nfs::Named<PublishFn>(&::nfs::frontend::SetValue_79c7d0)(
        ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)(), index, now);
}

// One of the three announcements that are held back until the screen has been
// still for 0.75 of whatever 0x00890984 scales the tick difference into. The
// first of them is armed by the pointer, the other two by 0x0054E890; the wait
// is the same for all three, and when it has not run out the original does not
// merely skip the announcement, it leaves the function.
bool AnnounceWhenSettled(void* self, unsigned key, bool byPointer) {
    void* const widget = Widget(self, key);
    if (byPointer) {
        if (input::CursorState::Global().buttons[0].pressed == 0u) {
            return false;
        }
        if (!Hit(widget)) {
            return false;
        }
    } else if (!Counters(widget)) {
        return false;
    }

    const int since =
        static_cast<int>(Global<unsigned>(NFS_LOCATION_ADDRESS(kTicks)) - Global<unsigned>(NFS_LOCATION_ADDRESS(kStamp)));
    const long double waited =
        static_cast<long double>(since) * Global<float>(NFS_LOCATION_ADDRESS(kScale));
    if (waited < Global<float>(NFS_LOCATION_ADDRESS(kDelay))) {
        return true;
    }

    ::nfs::CodeAt<AnnounceFn>(0x005865e0u)(self, key, 0u, Text(NFS_LOCATION_ADDRESS(kEmpty)),
                                               Text(NFS_LOCATION_ADDRESS(kEmpty)), 0x20u);
    return false;
}

// Publish stored navigation before testing the wheel against fresh zero reads.
void ApplySessionNavigation(void* self) {
    const int answer = At<int>(self, 0x254);
    if (answer == -1) {
        Tell(0x72619778u, ScreenName(self));
    } else if (answer == 1) {
        Tell(0x911c0a4bu, ScreenName(self));
    }

    const long double wheel = static_cast<long double>(input::CursorState::Global().wheel);
    if (wheel == Global<float>(NFS_LOCATION_ADDRESS(kZero))) {
        return;
    }
    if (wheel > Global<float>(NFS_LOCATION_ADDRESS(kZero))) {
        Tell(0x72619778u, ScreenName(self));
        return;
    }
    if (wheel < Global<float>(NFS_LOCATION_ADDRESS(kZero))) {
        Tell(0x911c0a4bu, ScreenName(self));
    }
}

// 0x00516AF0 cFEng::FindPackage: thiscall, `ret 0x4`.
// 0x005B8550 FEPackage::FindObjectByHash: thiscall, `ret 0x4`.
// 0x005B1360 FEObject::FindScript: thiscall, `ret 0x4`.
// 0x005B8400 FEObject::SetScript: thiscall, `ret 0x8`.

// Find the selected script, make it current, then clear its progress.
// A null package, object or script ends the walk.
[[gnu::always_inline]] inline void RestartPositionScript(
    const char* package, unsigned objectHash, unsigned scriptHash) {
    if (package == nullptr) {
        return;
    }
    void* const found = ScreenPackageStack::FindCurrentPackage(package);
    if (found == nullptr) {
        return;
    }
    void* const object =
        static_cast<FEPackage*>(found)->FindObjectByHash(objectHash);
    if (object == nullptr) {
        return;
    }
    void* const script =
        static_cast<FEObject*>(object)->FindScript(
            reinterpret_cast<const void*>(scriptHash));
    if (script == nullptr) {
        return;
    }
    static_cast<FEObject*>(object)->MakeScriptCurrent(script, 0);
    At<unsigned>(script, 0x10) = 0;
}

}  // namespace

void NFS_THISCALL OptionScrollScreen::UpdateSessionFilters(OptionScrollScreen* self) {
    auto* const obj = static_cast<::nfs::frontend::OptionScrollScreen*>(self);
    void* const list = Field(self, 0x2c);
    const unsigned held =
        ::nfs::Named<IndexFn>(&::nfs::frontend::IndexOf_586ca0)(list, obj->field_50);
    ::nfs::Named<StepFn>(&::nfs::frontend::StepListPointer_5a5540)(list);
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(Field(self, 0x1fc))->UpdatePointer();

    char caption[0x20];
    ::nfs::ZeroWordsBlock(caption, 8);

    const unsigned shown =
        ::nfs::Named<IndexFn>(&::nfs::frontend::IndexOf_586ca0)(list, At<void*>(list, 0x24));
    ::nfs::CodeAt<FormatFn>(0x00515e20u)(caption, sizeof caption,
                                         Text(NFS_LOCATION_ADDRESS(kHighlight)), shown);
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(caption);

    void* const highlight = Widget(self, key);
    if (input::CursorState::Global().buttons[0].pressed != 0u && Hit(highlight) && held == shown) {
        obj->field_1a4 = 0u;
        Tell(0x0c407210u, ScreenName(self));
    }

    // The four tabs share one reading of the pointer, and each of them both
    // moves the mark at +0x1EC and says which tab it is at +0x1A4.
    const Pointer at = ReadPointer();
    void* const before = obj->field_1ec;
    if (Hit(at, At<void*>(self, 0x1cc))) {
        obj->field_1a4 = 1u;
        obj->field_1ec = obj->field_1dc;
    } else if (Hit(at, obj->field_1d0)) {
        obj->field_1ec = obj->field_1e0;
        obj->field_1a4 = 0u;
    } else if (Hit(at, obj->field_1d4)) {
        obj->field_1ec = obj->field_1e4;
        obj->field_1a4 = 2u;
    } else if (Hit(at, obj->field_1d8)) {
        obj->field_1a4 = 3u;
        obj->field_1ec = obj->field_1e8;
    }

    if (obj->field_1ec != before) {
        if (before != nullptr) {
            MakeCurrent(before, 0x7ab5521au);
        }
        void* const now = obj->field_1ec;
        if (now != nullptr) {
            MakeCurrent(now, 0x249db7b7u);
        }
        ::nfs::Named<SelectAttachedFn>(&::nfs::frontend::SelectAttachedByKey_515e90)(
            ScreenName(self), At<void*>(obj->field_1ec, 0x10));
    }

    if (input::CursorState::Global().buttons[0].pressed == 0u) {
        ApplySessionNavigation(self);
        return;
    }

    // Six arms, and only the last two leave. The first asks the pointer, the
    // other five ask 0x0054E890, which asks the same gate byte again.
    if (Hit(At<void*>(self, 0x1cc))) {
        ::nfs::Named<SyncFn>(&::nfs::sweep52::Sync_5360a0)();
    } else if (Counters(obj->field_1d0)) {
        ::nfs::frontend::OptionScrollScreen::RefreshSessionJoinPrompt(obj);
    } else if (Counters(obj->field_1d4)) {
        ::nfs::frontend::OptionScrollScreen::WithdrawSessionNotice(obj);
    } else if (Counters(obj->field_1d8)) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenFn>(Global<void*>(NFS_LOCATION_ADDRESS(kScreens)),
                                           Text(NFS_LOCATION_ADDRESS(kFilters)), nullptr, nullptr, 0);
    } else if (Counters(obj->field_1f4)) {
        Tell(0x72619778u, ScreenName(self));
        ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
            ScreenName(self), reinterpret_cast<const void*>(0x444969fdu),
            reinterpret_cast<const void*>(0x0280164fu), 1);
        return;
    } else if (Counters(obj->field_1f8)) {
        Tell(0x911c0a4bu, ScreenName(self));
        ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
            ScreenName(self), reinterpret_cast<const void*>(0x444969feu),
            reinterpret_cast<const void*>(0x0280164fu), 1);
        return;
    }

    ToggleFilter(self, 0x6e351c30u, 0x31e62b1au, 0x1c4, 1);
    ToggleFilter(self, 0x5b80b337u, 0x601eab61u, 0x1c5, 2);
    ToggleFilter(self, 0x8e3e2242u, 0xbbb3f6acu, 0x1c6, 3);
    ToggleFilter(self, 0x17c1230au, 0x3ef66d74u, 0x1c7, 0);
    ToggleFilter(self, 0xaaa423abu, 0x9979a2d5u, 0x1c8, 4);

    if (AnnounceWhenSettled(self, 0x028c0ab0u, true)) {
        return;
    }
    if (AnnounceWhenSettled(self, 0xcb3b8831u, false)) {
        return;
    }
    if (AnnounceWhenSettled(self, 0x3a0d5aa0u, false)) {
        return;
    }

    ApplySessionNavigation(self);
}

// 0x00537560: clamp and publish the selected position script; keep text local.
using Format537560Fn = int(char* destination, int size, const char* format,
                           ...);
using Hash537560Fn = unsigned(const char* text);

void NFS_THISCALL OptionScrollScreen::PublishSessionPosition(OptionScrollScreen* self) {
    if (At<int>(self, 0x264) < 1) {
        At<int>(self, 0x264) = 1;
    }
    if (At<int>(self, 0x264) > 3) {
        At<int>(self, 0x264) = 3;
    }
    char text[8];
    ::nfs::Named<Format537560Fn>(&::nfs::str::FormatIgnoringSize)(
        text, 8, reinterpret_cast<const char*>(NFS_AT(rdata_0089C32C)),
        At<int>(self, 0x264));
    const char* const package = At<const char*>(self, 0x10);
    const unsigned hash = ::nfs::Named<Hash537560Fn>(&::nfs::str::HashUpperUnsigned)(text);
    RestartPositionScript(package, 0x9321399cu, hash);
}

// 0x00536310: start the session search and publish its retained dialog.
using Instance536310Fn = void*();
using Set536310Fn = void NFS_THISCALL(void* part, int value);
using Dialog536310Fn = void*(void* owner, const void* style, int kind,
                             unsigned first, unsigned second,
                             const char* text);

int NFS_THISCALL OptionScrollScreen::StartSessionSearch(OptionScrollScreen* self) {
    auto* const obj = static_cast<::nfs::frontend::OptionScrollScreen*>(self);
    void* const state = NFS_OBJ(bss_0091CF90, .field_00);
    if (At<int>(state, 0x19c) != 2) {
        return -1;
    }
    if (((At<unsigned>(state, 0x12c) >> 6) & 1u) != 0) {
        At<unsigned char>(state, 0x141) = 0;
    }
    void* const service = ::nfs::Named<Instance536310Fn>(&::nfs::sweep13::GetSingleton_79bac0)();
    if (::nfs::net::RegistryRuntimePrefix::SendRoomSearch(
            static_cast<::nfs::net::RegistryRuntimePrefix*>(service), reinterpret_cast<void*>(NFS_AT(bss_0091CBE0)),
            CodeAddress<void*>(0x00522210u), self) < 0) {
        return -1;
    }
    ::nfs::CodeAt<Set536310Fn>(0x0056e300u)(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134, 3);
    void* const owner = obj->field_10;
    const char* const text =
        ::nfs::frontend::language::LookupText(0x65fda335u);
    obj->field_1a0 = ::nfs::CodeAt<Dialog536310Fn>(0x00598a30u)(
        owner, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1, 0x1a294dadu,
        0x00ca4ce1u, text);
    return 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00554df0, nfs::frontend::OptionScrollScreen::UpdateSessionFilters);
NFS_DIAGNOSTIC_CODE(0x00554df0, nfs::frontend::OptionScrollScreen::UpdateSessionFilters);
NFS_BIND_CODE(0x00537560, nfs::frontend::OptionScrollScreen::PublishSessionPosition);
NFS_DIAGNOSTIC_CODE(0x00537560, nfs::frontend::OptionScrollScreen::PublishSessionPosition);
NFS_BIND_CODE(0x00536310, nfs::frontend::OptionScrollScreen::StartSessionSearch);
NFS_DIAGNOSTIC_CODE(0x00536310, nfs::frontend::OptionScrollScreen::StartSessionSearch);
