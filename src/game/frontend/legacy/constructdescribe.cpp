#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/text/game_language.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/input/controller.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/eracesheeton.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
void DescribeBinding_627ff0(char* text, int size, int kind, void* record);
}  // namespace nfs::init
namespace nfs::str {
}  // namespace nfs::str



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
constexpr auto kEngine621cc0 = NFS_DATA_LOCATION(publishedFrontendController);

// 0x00542670: cdecl, three stack words, answers in al.
using Allowed624360Fn = bool(int first, int second, int third);
// 0x00573020 FEngMapJoyportToJoyParam: cdecl, one stack word.
using JoyParam624360Fn = int(int port);
// 0x005257F0 cFEng::QueuePackagePush: thiscall, ret 0x10.
using PushPackage624360Fn = void NFS_THISCALL(void* engine,
                                              const char* name, int value,
                                              int joy, int extra);
// 0x00460CA0 bStrNCpy: cdecl, three stack words.
using StrNCpy627c40Fn = char*(char* to, const char* from, int size);

// 0x0056BB20 GetCurrentLanguage: cdecl, no stack words.
using Language628230Fn = unsigned ();
// 0x00627FF0 and 0x006280C0: cdecl, four stack words (text, size, kind,
// table slot).
using Format628230Fn = void(char* text, int size, int kind, void* slot);

}  // namespace

// 0x00624360, 179 bytes. Event constructor: size word +0x04 = 0x10,
// vtable 0x008A7268, the value +0x08. Unless the value is 2, it goes on
// only when 0x00542670(0, 1, 0) agrees and the byte at 0x0091D3D8 is
// clear. Then stores the byte +0xB0 of the object at [[0x0091CF90]+0x10]
// into 0x0091CA3C, maps the joy port (the signed byte +0x0C of the same
// holder) and queues the package 0x0089EE90 with the value when it is
// positive, or 0x0089EB30 with 1. The SEH frame is not reproduced.
// thiscall, ret 0x4; answers self.
void* NFS_THISCALL Construct_624360(void* self, int value) {
    auto* const event = static_cast<::nfs::frontend::ERaceSheetOn*>(self);
    event->field_4 = 0x10;
    event->field_0 = NFS_AT(rdata_008A7258, 0x10);
    event->field_8 = value;
    if (value != 2) {
        if (!::nfs::CodeAt<Allowed624360Fn>(0x00542670u)(0, 1, 0)) {
            return self;
        }
        if (::nfs::frontend::CurrentPursuitData().inPursuit != 0) {
            return self;
        }
    }
    void* holder = NFS_OBJ(bss_0091CF90, .field_00);
    NFS_OBJ(bss_0091CA3C) =
        At<unsigned char>(At<void*>(holder, 0x10), 0xb0);
    const int joy = ::nfs::CodeAt<JoyParam624360Fn>(0x00573020u)(
        At<signed char>(holder, 0xc));
    const int stored = event->field_8;
    if (stored > 0) {
        ::nfs::frontend::ScreenPackageStack::PushAs<PushPackage624360Fn>(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089EE90)), stored, joy, 0);
    } else {
        ::nfs::frontend::ScreenPackageStack::PushAs<PushPackage624360Fn>(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine621cc0)),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089EB30)), 1, joy, 0);
    }
    return self;
}

// 0x00628230, 164 bytes. Picks a slot of the 0x34-byte row `index` of
// the table at 0x0091F41C: for kind 1 column (flag == 0) and, when the
// language is 12 or 5, the 0x00627FF0 printer; for any other kind column
// 2 or 3 as the flag is set or not. An empty slot copies 0x0089E094 into
// the 0x104-byte text instead. cdecl, bare ret.
void Describe_628230(char* text, int kind, int index,
                     unsigned char flag) {
    bool special = false;
    int column;
    if (kind == 1) {
        column = flag != 0 ? 0 : 1;
        if (::nfs::text::GameLanguage::Current() == 0xc ||
            ::nfs::text::GameLanguage::Current() == 5) {
            special = true;
        }
    } else {
        column = flag != 0 ? 2 : 3;
    }
    unsigned char* const slot = ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_0091F41C)) +
                                index * 0x34 + column * 0xc;
    if (At<unsigned>(slot, 0) == 0) {
        ::nfs::CodeAt<StrNCpy627c40Fn>(0x00460ca0u)(
            text, reinterpret_cast<const char*>(NFS_AT(rdata_0089E08C, 0x8)), 0x104);
        return;
    }
    if (special) {
        ::nfs::Named<Format628230Fn>(&::nfs::init::DescribeBinding_627ff0)(text, 0x104, kind, slot);
    } else {
        ::nfs::CodeAt<Format628230Fn>(0x006280c0u)(text, 0x104, kind, slot);
        if (kind != 1) ::nfs::input::controller::DescribeBinding(text);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00624360, nfs::frontend::Construct_624360);
NFS_DIAGNOSTIC_CODE(0x00624360, nfs::frontend::Construct_624360);
NFS_BIND_CODE(0x00628230, nfs::frontend::Describe_628230);
NFS_DIAGNOSTIC_CODE(0x00628230, nfs::frontend::Describe_628230);
