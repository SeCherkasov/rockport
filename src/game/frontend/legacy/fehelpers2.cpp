#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/career/rap_sheet_milestones.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/settings/option_records.h"
#include "game/render/device/render_settings_policy.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/volevelofdetail.h"
#include "game/frontend/legacy/class_0089d784.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

namespace nfs::math {
long double SineOfRadians(float radians);;
using SineOfRadiansFn = long double(float radians);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int IndexOfBit_572ff0(unsigned mask);
unsigned NFS_STDCALL TokenFor_56e090(unsigned index);
}  // namespace nfs::frontend
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
void* NFS_THISCALL SetCallbacks_790970(void* self, void* callback, void* context);
}  // namespace nfs::sweep13



// Act, AddItem, Construct, Destroy and others, zFe.obj.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


}  // namespace

// 0x0051B870, 99 bytes. Hands the second argument to 0x00574BC0, then sets
// the word at +0x04 of the settings block (pointer at 0x0091CA20) to the
// float at +0x84 truncated by _ftol, marks +0x2A and calls vtable slot 0x38
// with the second argument. When that changed the settings word, queues
// message 0x026DED57 through 0x00516BE0 on the object at 0x0091CADC with the
// first argument as the package name, -1 and 0xFF. thiscall, `ret 0x8`.
using Slot51b870Fn = void NFS_THISCALL(void* self, void* data);

void NFS_THISCALL Act_51b870(void* self, const char* name, void* data) {
    auto* const lod = static_cast<::nfs::frontend::VOLevelOfDetail*>(self);
    static_cast<FESliderWidget*>(self)->AcceptIfMatched(data);
    void* const settings = NFS_OBJ(bss_0091CA20);
    const int before = At<int>(settings, 0x4);
    const int selected = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(lod->field_84));
    At<int>(settings, 0x4) = selected;
    if (before != selected) {
        // A quality selection updates the editable record immediately. Commit
        // must copy that record, including any subsequent manual adjustments.
        auto* const draft = At<DisplaySettings*>(settings, 0);
        render::RenderSettingsPolicy::ApplyTierDefaultsToDraft(*draft, static_cast<unsigned>(selected));
    }
    lod->field_2a = 1;
    Slot<Slot51b870Fn>(self, 0x38)(self, data);
    if (before != At<int>(NFS_OBJ(bss_0091CA20), 0x4)) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x026ded57u, name, -1, 0xff);
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0051D330, 104 bytes. Constructor: base 0x005881C0 (thiscall,
// `ret 0x8`) with two nulls, vtable 0x0089C244, the argument kept at
// +0x11C, then bStrNCpy (0x00460CA0, cdecl) copies up to 0x104 bytes of
// the text at 0x00890978 into +0x18. FuncInfo 0x008D086C, no try blocks.
// Thiscall, `ret 0x4`, eax = this.
using Ctor51d330BaseFn = void NFS_THISCALL(void* self, void* first,
                                           void* second);
using Ctor51d330CopyFn = char*(char* dst, const char* src, unsigned count);

void* NFS_THISCALL Construct_51d330(void* self, unsigned argument) {
    ::nfs::CodeAt<Ctor51d330BaseFn>(0x005881c0u)(self, nullptr, nullptr);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089B890, 0x9b4);
    At<unsigned>(self, 0x11c) = argument;
    ::nfs::CodeAt<Ctor51d330CopyFn>(0x00460ca0u)(
        static_cast<char*>(self) + 0x18,
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 0x104u);
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
unsigned NFS_THISCALL StoreLayout_51d590(void* self) {
    return static_cast<PCControllerScreen*>(self)->CommitBindings();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0051F3C0, 140 bytes. Appends a 0x20-byte item (operator new relay
// 0x00652AD0, cdecl): base 0x005881C0 (thiscall, `ret 0x8`) with the token
// for 5 (0x0056E090, `ret 0x4`, does not read the profile left in ecx) and
// 0xF3B3D8DC, +0x18 cleared, vtable 0x0089C3B0, the argument at +0x1C;
// the item, or null, is linked into the list at +0x2C (0x0059BD30,
// thiscall, `ret 0x4`). FuncInfo 0x008D09A8, no try blocks. Thiscall,
// `ret 0x4`.
using Add51f3c0TokenFn = unsigned NFS_STDCALL(unsigned index);
using Add51f3c0CtorFn = void NFS_THISCALL(void* self, unsigned first,
                                          unsigned second);

void NFS_THISCALL AddItem_51f3c0(void* self, unsigned value) {
    auto* item = static_cast<MilestoneRow*>(::nfs::memory::runtime::Allocate(0x20u));
    if (item != nullptr) {
        const unsigned token = ::nfs::Named<Add51f3c0TokenFn>(&::nfs::frontend::TokenFor_56e090)(5);
        ::nfs::CodeAt<Add51f3c0CtorFn>(0x005881c0u)(item, token, 0xf3b3d8dcu);
        item->milestone = nullptr;
        item->table = reinterpret_cast<const MilestoneRowTable*>(NFS_AT(rdata_0089C3A4, 0xc));
        item->speedTrap = reinterpret_cast<void*>(value);
    } else {
        item = nullptr;
    }
    reinterpret_cast<ArrayScroller*>(static_cast<unsigned char*>(self) + 0x2c)->AppendDatum(item);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0051F730, 116 bytes. Unless the byte at +0x34 is set, pulses the width
// scale of the element at +0x3C: the integer at 0x00925B14 times the float at
// 0x00890984 is rounded into the argument of 0x0045DBD0 (sine, answer wide in
// st(0)), and the sine times 0x0089C408 plus 0x0089C408 is rounded into the
// new first scale word. The second word is kept: 0x00515520 reads both, and
// 0x005155E0 writes the new one with the old second, passed as a raw word.
// The counter at +0x38 steps and wraps from 0x21 back to 1. thiscall, no
// stack words, `ret`.
using Sine51f730Fn = long double(float radians);
using Extent51f730Fn = void(void* element, float* across, unsigned* down);
using SetPair51f730Fn = void(void* element, float across, unsigned down);

void NFS_THISCALL Pulse_51f730(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089D784*>(self);
    if (obj->field_34 != 0) {
        return;
    }
    volatile float angle = static_cast<long double>(NFS_OBJ(publishedWallClockTicks)) *
                           NFS_OBJ(sharedQuarterMillisecond);
    const long double sine = ::nfs::Named<::nfs::math::SineOfRadiansFn>(&::nfs::math::SineOfRadians)(angle);
    volatile float scale = sine * NFS_OBJ(rdata_0089C408) +
                           NFS_OBJ(rdata_0089C408);
    void* const element = obj->field_3c;
    float across;
    unsigned down;
    ::nfs::CodeAt<Extent51f730Fn>(0x00515520u)(element, &across, &down);
    ::nfs::CodeAt<SetPair51f730Fn>(0x005155e0u)(element, scale, down);
    const int count = obj->field_38 + 1;
    obj->field_38 = count;
    if (count > 0x20) {
        obj->field_38 = 1;
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0051FF10, 98 bytes. Slot 1 of the table at 0x0089C428. On message
// 0x0C407210 (the second word) the fourth word, a joystick bit mask, is
// turned into a port by 0x00572FF0 and handed with 0 to 0x0056DBA0 on the
// database at 0x0091CF90 (two words, `ret 0x8`), and a two-button dialog is
// posted through 0x00598BB0 (cdecl, variadic, ten words here) for the first
// word with the string 0xEB694C0C from 0x0056BC10. thiscall, `ret 0x14`.
using Port51ff10Fn = int(unsigned mask);
using SetPort51ff10Fn = void NFS_THISCALL(void* self, int player, int port);
using Dialog51ff10Fn = void*(void* owner, const void* text, unsigned flag,
                             unsigned first, unsigned second, unsigned third,
                             unsigned fourth, unsigned fifth, unsigned sixth,
                             const char* body, ...);

void NFS_THISCALL Notify_51ff10(void* self, void* owner, unsigned message,
                                unsigned, unsigned mask, unsigned) {
    (void)self;
    if (message != 0x0c407210u) {
        return;
    }
    const int port = ::nfs::Named<Port51ff10Fn>(&::nfs::frontend::IndexOfBit_572ff0)(mask);
    ::nfs::CodeAt<SetPort51ff10Fn>(0x0056dba0u)(NFS_OBJ(bss_0091CF90, .field_00), 0,
                                                port);
    const char* const body =
        ::nfs::frontend::language::LookupText(0xeb694c0cu);
    ::nfs::CodeAt<Dialog51ff10Fn>(0x00598bb0u)(
        owner, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1u, 0x70e01038u,
        0x417b25e4u, 0xd05fc3a3u, 0x34dc1bcfu, 0x34dc1bcfu, 1u, body);
}

}  // namespace nfs::frontend

namespace nfs::sweep07 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::sweep07

// Already ours, reached by name (see string/string.cpp).
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
}  // namespace nfs::str

namespace nfs::sweep07 {
// 0x00520AF0 / 0x00520C20. A named constructor: calls the shared init at
// 0x00589600 (id=0x10) and discards its return value -- `self` itself is
// used for every following write, exactly as records.cpp's Construct_*
// family already does for the same callee. Writes the vtable, then copies
// `name` (or the shared default string at 0x00890978 when null) into +0x4c,
// 0x9b bytes. The two copies differ only in the vtable literal. The SEH
// frame the original wraps this in (push -1/handler, fs:0 juggling, and the
// `mov DWORD PTR [esp+0x14],0x0` exception-state store) is not reproduced:
// the module is built -fno-exceptions.
using InitNamedFn = void* NFS_THISCALL(void* self, unsigned id,
                                       const char* name, unsigned extra,
                                       unsigned flag);

template <auto Vtable>
void* NFS_THISCALL Construct(void* self, const char* name, unsigned extra,
                             unsigned flag) {
    ::nfs::CodeAt<InitNamedFn>(0x00589600u)(self, 0x10u, name, extra, flag);
    At<unsigned>(self, 0x00) = Vtable.Address();
    const char* const src =
        (name != nullptr) ? name : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    nfs::str::CopyN(static_cast<char*>(self) + 0x4c, src, 0x9bu);
    return self;
}

}  // namespace nfs::sweep07

namespace nfs::frontend {
}  // namespace nfs::frontend


NFS_BIND_CODE(0x0051b870, nfs::frontend::Act_51b870);
NFS_DIAGNOSTIC_CODE(0x0051b870, nfs::frontend::Act_51b870);
NFS_BIND_CODE(0x0051d330, nfs::frontend::Construct_51d330);
NFS_DIAGNOSTIC_CODE(0x0051d330, nfs::frontend::Construct_51d330);
NFS_BIND_CODE(0x0051d590, nfs::frontend::StoreLayout_51d590);
NFS_DIAGNOSTIC_CODE(0x0051d590, nfs::frontend::StoreLayout_51d590);
NFS_BIND_CODE(0x0051f3c0, nfs::frontend::AddItem_51f3c0);
NFS_DIAGNOSTIC_CODE(0x0051f3c0, nfs::frontend::AddItem_51f3c0);
NFS_BIND_CODE(0x0051f730, nfs::frontend::Pulse_51f730);
NFS_DIAGNOSTIC_CODE(0x0051f730, nfs::frontend::Pulse_51f730);
NFS_BIND_CODE(0x0051ff10, nfs::frontend::Notify_51ff10);
NFS_DIAGNOSTIC_CODE(0x0051ff10, nfs::frontend::Notify_51ff10);
NFS_BIND_CODE(0x00520af0, nfs::sweep07::Construct<NFS_COPY_LOCATION(rdata_0089C5F4, 0x38)>);
NFS_DIAGNOSTIC_CODE(0x00520af0, nfs::sweep07::Construct<NFS_COPY_LOCATION(rdata_0089C5F4, 0x38)>);
NFS_BIND_CODE(0x00520c20, nfs::sweep07::Construct<NFS_COPY_LOCATION(rdata_0089C5F4, 0x70)>);
NFS_DIAGNOSTIC_CODE(0x00520c20, nfs::sweep07::Construct<NFS_COPY_LOCATION(rdata_0089C5F4, 0x70)>);
