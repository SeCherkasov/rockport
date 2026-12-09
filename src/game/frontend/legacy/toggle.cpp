#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/track_selection_screen.h"
#include "game/frontend/online/game_room_screen.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "game/frontend/screens/web_offer_screen.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/net/link/reporting_runtime.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/pm_switchtotuning.h"
#include "game/frontend/legacy/goautosave.h"
#include "game/frontend/legacy/challenge.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL ChangeToNextScreen_533560(void* self);
void NFS_THISCALL ChangeToPrevScreen_5335d0(void* self);
}  // namespace nfs::frontend
namespace nfs::net {
}  // namespace nfs::net



namespace nfs::frontend {

                                            // 0x00514cc0
void* NFS_THISCALL LookupName(void* self, const char* name);
              // 0x00516af0
unsigned FindOrFallback(unsigned key);
                   // 0x0056e300
void* NFS_THISCALL MemberFor_56e320(void* self);
                    // 0x0056ecc0
void* PayloadOf_5720b0(void* self);
                                       // 0x005720b0
int IndexOfBit_572ff0(unsigned mask);
       // 0x00592410
           // 0x005b1360
  // 0x005b8400
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
             // 0x00739a70
void* NFS_THISCALL SlotAt1c_78bcc0(void* self);

}  // namespace nfs::frontend

namespace nfs::frontend {

      // 0x00513470

}  // namespace nfs::frontend

namespace nfs::sweep13 {

                                              // 0x00796d30
void* GetSingleton_79bac0();
                                              // 0x0079bac0

}  // namespace nfs::sweep13


namespace nfs::net {

                                                // 0x00793910
void* OnceObject_7939a0();

}  // namespace nfs::net

namespace nfs::sweep52 {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// A string of the game named by its address. The original pushes the same
// imm32; nothing is folded, so this needs no barrier.
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// ---------------------------------------------------------------- the game

// The two objects every screen body in this band speaks to. 0x0091CADC is the
// message hub; 0x0091CF90 is the settings block whose flag word at +0x12C the
// handlers raise and clear.
inline void* Hub() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }

// 0x00652AD0 and 0x00652B00 are five-byte relays we have replaced. `CodeAt`
// says "the code that lives here"; `OriginalAt` on them would come back to us.
inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// The four posters. Their operands were read off the bytes: ret 0x10 over four
// stack arguments for three of them, a bare ret for the pair that takes its
// arguments cdecl.
inline void Post(unsigned key, void* target, int third, int fourth) {
    ::nfs::frontend::ScreenEventQueue::QueueForName(
        reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(Hub()), key,
        static_cast<const char*>(static_cast<const void*>(target)), third, fourth);
}

using ShowFn = void NFS_THISCALL(void*, const void*, int, int, int);
inline void Show(const void* screen, int a, int b, int c) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<ShowFn>(Hub(), screen, a, b, c);
}


}  // namespace


// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00526320. Seven words cleared from +0x04, the flag at +0x20 raised, and
// the critical section that lives at +0x08 initialised -- 0x007EC1A7 adds the
// four itself, so the `this` it is given is the object plus four.
void* NFS_THISCALL Construct_526320(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089CCB8);
    unsigned char* const body = static_cast<unsigned char*>(self) + 4;
    At<unsigned>(body, 0x0) = 0;
    At<unsigned>(body, 0x4) = 0;
    At<unsigned>(body, 0x8) = 0;
    At<unsigned>(body, 0xc) = 0;
    At<unsigned>(body, 0x10) = 0;
    At<unsigned>(body, 0x14) = 0;
    At<unsigned>(body, 0x18) = 0;
    At<unsigned>(self, 0x20) = 1;
    ::nfs::thread::SystemMutex::Initialize(body);
    return self;
}

// 0x005263E0. The same object built on a fresh 0x24-byte block.
void* Create_5263e0() {
    void* const object = Allocate(0x24u);
    if (object == nullptr) {
        return nullptr;
    }
    return Construct_526320(object);
}

// --------------------------------------------------------------------------
// The screen bodies. All of them end in one of the four posters; the two
// eight- and ten-argument ones at 0x00598970 and 0x00598BB0 are cdecl, and
// their operand lists were counted off the `add esp` that follows.

using Emit7Fn = void*(void*, const char*, int, unsigned, int, int, unsigned);

// 0x00520D60. `ret 8` and no read of ecx before it is written: stdcall.
void NFS_STDCALL Handle_520d60(void* screen, unsigned message) {
    if (message != 0xc407210u) {
        return;
    }
    void* const member = ::nfs::frontend::MemberFor_56e320(
        static_cast<unsigned char*>(Settings()) + 0x134);
    if (At<char>(member, 0) == 0) {
        ::nfs::CodeAt<Emit7Fn>(0x00598970u)(
            screen, Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, -1, -1,
            ::nfs::frontend::FindOrFallback(0x5dafd047u));
        return;
    }
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, int, int)>(0x00796ae0u)(
        ::nfs::net::OnceObject_7939a0(), member, 0, 0);
    ::nfs::CodeAt<Emit7Fn>(0x00598970u)(
        screen, Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, -1, -1,
        ::nfs::frontend::FindOrFallback(0x8aa2aa13u));
}

// 0x00523C90. `ret 8`. The counter at 0x0091CBE4 steps through 0..2 with 0x0B
// standing outside the range for "none": one key steps down and wraps 0 to
// 0x0B, the other steps up and turns anything past 2 into 0x0B.
void NFS_THISCALL Step_523c90(void* self, void* sender, unsigned key) {
    int value = reinterpret_cast<int&>(NFS_OBJ(bss_0091CBE0, .field_04_bits));
    if (key == 0x9120409eu) {
        if (value == 0) {
            value = 0xb;
        } else {
            --value;
            if (value < 0) {
                value = 0;
            } else if (value > 2) {
                value = 2;
            }
        }
    } else if (key == 0xb5971bf1u) {
        if (value == 0xb) {
            value = 0;
        } else {
            ++value;
            if (value > 2) {
                value = 0xb;
            }
        }
    }
    reinterpret_cast<int&>(NFS_OBJ(bss_0091CBE0, .field_04_bits)) = value;
    At<unsigned char>(self, 0x2a) = 1;
    using KeySlotFn = void NFS_THISCALL(void*, unsigned);
    using PlainSlotFn = void NFS_THISCALL(void*);
    (*At<KeySlotFn*>(At<void*>(self, 0x0), 0x38))(self, key);
    (*At<PlainSlotFn*>(At<void*>(self, 0x0), 0xc))(self);
    Post(0x92b703b5u, sender, -1, 0xff);
}

// 0x00525640. `ret 4` with ecx written before it is read: stdcall. The 0x10
// bytes are one scratch area used as two overlapping matchers -- the second
// starts one word into the first, which is why the words are filled in the
// order they are.
//
// The answer of 0x00572070 is NOT dropped. 0x00585980 does not look at ecx
// itself, but it does not write it either, and 0x00585820 behind it reads it
// as the table to search (`mov edi,ecx` at 0x00585828). The original puts the
// answer there for exactly that -- `mov ecx,eax` at 0x005256AF -- so it is the
// table, and it is passed on. The `push esi` before the call to 0x00572070 is
// the holder: 0x00572070 ignores its stack and returns with `ret`, and it is
// 0x00585980 that takes the word off with its own `ret 4`.
bool NFS_STDCALL Close_525640(void* holder) {
    unsigned scratch[4] = {0, 0, 0, 0};
    using WalkFn = void NFS_THISCALL(void*, unsigned*);
    scratch[0] = NFS_AT(rdata_0089B438, 0x70);
    ::nfs::CodeAt<WalkFn>(0x005b1560u)(holder, &scratch[0]);
    scratch[1] = NFS_AT(rdata_0089B438, 0x78);
    scratch[3] = reinterpret_cast<unsigned>(Global<void*>(NFS_AT(bss_0091CFA8)));
    scratch[2] =
        reinterpret_cast<unsigned>(::nfs::frontend::PayloadOf_5720b0(holder));
    ::nfs::CodeAt<WalkFn>(0x005b1560u)(holder, &scratch[1]);
    ::nfs::frontend::FEPackageManager::Current()->CloseNamed(
        static_cast<const ::nfs::frontend::FEPackage*>(holder));
    return true;
}

// 0x005289D0. `ret 0x14` on five stack arguments, and `mov BYTE PTR
// [ecx+0x45],0` on the middle way out reads ecx without ever writing it, so
// the object arrives in ecx: this is a member, not a plain stdcall handler.
// The `push 0xFF` sits above the branch and serves both posts.
void NFS_THISCALL Challenge_React(void* self, void* target, unsigned key,
                                void* payload, int, int) {
    auto* const challenge = static_cast<::nfs::frontend::Challenge*>(self);
    if (key != 0xc407210u) {
        return;
    }
    void* const settings = Settings();
    if (At<char>(settings, 0x3) == 0 &&
        Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) != 0u) {
        ::nfs::frontend::MainMenuTransition::RequestWords(NFS_AT(rdata_0089AE54), NFS_AT(rdata_0089CE1C), 0x10063u, 0, 0, 0, 0);
        return;
    }
    At<unsigned>(settings, 0x12c) |= 2u;
    challenge->field_45 = 0;
    if (payload != nullptr) {
        Post(0xc407210u, target, static_cast<int>(
                                     reinterpret_cast<unsigned>(payload)),
             0xff);
    } else {
        Post(0xc407210u, target, -4, 0xff);
    }
}

// 0x00528EC0. `ret 8`; the flag at +0x38 of the object the settings keep at
// +0x10 is toggled by `test`/`sete`, not merely set.
void NFS_THISCALL GOAutoSave_Act(void* self, unsigned key, unsigned) {
    auto* const goauto_save = static_cast<::nfs::frontend::GOAutoSave*>(self);
    if (key == 0x9120409eu || key == 0xb5971bf1u) {
        void* const owner = At<void*>(Settings(), 0x10);
        At<char>(owner, 0x38) = At<char>(owner, 0x38) == 0 ? 1 : 0;
        if (At<char>(At<void*>(Settings(), 0x10), 0x38) != 0) {
            ::nfs::frontend::MainMenuTransition::RequestWords(key, key, 0xa1u, 0, 0, 0, 0);
        }
    }
    goauto_save->field_2a = 1;
    using KeySlotFn = void NFS_THISCALL(void*, unsigned);
    using PlainSlotFn = void NFS_THISCALL(void*);
    (*At<KeySlotFn*>(At<void*>(self, 0x0), 0x38))(self, key);
    (*At<PlainSlotFn*>(At<void*>(self, 0x0), 0xc))(self);
}

// 0x00529230. `ret 4`; the object is read out of ecx on the reporting way out
// only, which is enough to make it a member.
void NFS_THISCALL Open_529230(void* self, const void* screen) {
    void* const settings = Settings();
    if (At<char>(settings, 0x4) != 0 &&
        Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) != 0u) {
        ::nfs::frontend::MainMenuTransition::RequestWords(reinterpret_cast<unsigned>(At<void*>(self, 0x10)),
                      reinterpret_cast<unsigned>(screen), 0x400b3u, 0, 0, 0,
                      0);
        return;
    }
    Show(screen, 0, 0, 0);
}

// Native ECX is the embedded scroller, exactly screen+2C.
unsigned NFS_THISCALL RefreshDeviceFooterNative_52ab90(void* self) {
    auto* const screen = reinterpret_cast<::nfs::frontend::PCControllerScreen*>(
        reinterpret_cast<unsigned>(self) - 0x2cu);
    return screen->RefreshDeviceFooter();
}
void NFS_THISCALL Refresh_52ab90(void* self) {
    RefreshDeviceFooterNative_52ab90(self);
}

// 0x0052B340. `ret 0x14`; the byte at +0x22 of the object in ecx chooses
// between announcing and detaching, and the word at 0x0091CA2C is stamped
// before either.
void NFS_THISCALL pm_SwitchToTuning_React(void* self, void* target, unsigned key, int,
                                int, int) {
    auto* const pm_switch_to_tuning = static_cast<::nfs::frontend::pm_SwitchToTuning*>(self);
    if (key != 0xc407210u) {
        return;
    }
    Global<unsigned>(NFS_AT(bss_0091CA2C)) = 0x78f1c035u;
    if (pm_switch_to_tuning->field_22 != 0) {
        using AnnounceFn = void*(void*, const char*, int, unsigned, unsigned,
                                 unsigned, unsigned);
        ::nfs::CodeAt<AnnounceFn>(0x005989b0u)(
            target, Text(NFS_AT(rdata_0089736C)), 1, 0x417b2601u, 0xb4623f67u,
            0xb4623f67u, 0xa7ee8554u);
        return;
    }
    if (target == nullptr) {
        return;
    }
    void* const owner =
        ::nfs::frontend::LookupName(Hub(), static_cast<char*>(target));
    if (owner == nullptr) {
        return;
    }
    void* const entry = ::nfs::frontend::FindByMatcher(
        owner, reinterpret_cast<const void*>(0x47ff4e7cu));
    if (entry == nullptr) {
        return;
    }
    void* const child = static_cast<::nfs::frontend::FEObject*>(entry)->FindScript(reinterpret_cast<const void*>(0xde6eff34u));
    if (child == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(entry)->MakeScriptCurrent(child, 0);
    At<unsigned>(child, 0x10) = 0;
}

// 0x005320E0. `ret 0x14` with the hub loaded into ecx from the global, so the
// object never arrives in a register: this one really is a plain handler.
void NFS_STDCALL Handle_5320e0(void* target, unsigned key, int, int, int) {
    (void)target;
    if (key != 0xc407210u) {
        return;
    }
    At<unsigned>(Settings(), 0x12c) |= 0x200u;
    Show(Text(NFS_AT(rdata_0089D9A8)), 0, 0, 0);
}

// 0x00532150. The byte is widened by `movzx` before it is stored, so the word
// at 0x0091CA3C ends up with a zero-extended byte, not a sign-extended one.
void NFS_STDCALL Handle_532150(void* target, unsigned key, int, int, int) {
    (void)target;
    if (key != 0xc407210u) {
        return;
    }
    Global<unsigned>(NFS_AT(bss_0091CA3C)) = static_cast<unsigned>(
        *(static_cast<unsigned char*>(At<void*>(Settings(), 0x10)) + 0xb0));
    Show(Text(NFS_AT(rdata_0089D9BC)), 0, 0, 0);
}

// 0x00532810. The bit index of the fourth argument is handed to the empty
// 0x0056DBA0 -- three bytes, `ret 8` -- and the ecx the original loads for it
// is never looked at, so the call carries nothing but its two words.
void NFS_STDCALL Handle_532810(void* target, unsigned key, int, unsigned mask,
                               int) {
    if (key != 0xc407210u) {
        return;
    }
    const int index = ::nfs::frontend::IndexOfBit_572ff0(mask);
    ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort(0, static_cast<unsigned>(index));
    const unsigned word = reinterpret_cast<unsigned>(target);
    ::nfs::frontend::MainMenuTransition::RequestWords(word, word, 0x413u, 0, 0, 0x7e998e5eu, 0x8867412du);
}

// The special navigation branches keep their existing behavior. The other
// messages tail-forward the original four words to the WebOffer owner.
static __attribute__((noipa)) void NFS_THISCALL HandleWebOfferNavigation(void* self, unsigned key, unsigned second,
                                unsigned third, unsigned fourth) {
    if (key == 0x911ab364u) {
        ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::ChangeToPrevScreen_5335d0)(
            Global<void*>(NFS_AT(bss_0091CA68)));
        return;
    }
    void* const holder = Global<void*>(NFS_AT(bss_0091CA68));
    if (holder == nullptr) {
        Show(Global<void*>(NFS_AT(data_008F3220)), 0, 0, 0);
        return;
    }
    At<char>(holder, 0x8) = 1;
    if (third != 0) {
        ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::ChangeToPrevScreen_5335d0)(holder);
        return;
    }
    At<char>(holder, 0x9) = 1;
    At<char>(holder, 0xa) = 0;
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::ChangeToNextScreen_533560)(holder);
}

__attribute__((naked, noipa)) void NFS_THISCALL Handle_5340f0(
    void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tcmpl $0x911ab364, %%eax\n\tje 1f\n\t"
        "cmpl $0xb19ba115, %%eax\n\tje 1f\n\tjmp %P[notify]\n\t"
        "1:\n\tjmp %P[navigation]"
        : : [notify] "i"(&nfs::frontend::WebOfferScreen::Notify),
            [navigation] "i"(&HandleWebOfferNavigation) : "memory");
}

// 0x005394B0. cdecl over three: `mov ecx,[esp+0x14]` sits under two live
// pushes and reaches the third argument, not the second, and 0x0078C380 takes
// its own word off the stack. The last step is a tail jump onto 0x00537C80
// with that third argument in ecx.
void Confirm_5394b0(void*, void* record, void* screen) {
    if (At<unsigned>(record, 0x4) != 0) {
        return;
    }
    if (At<unsigned>(record, 0xc) != 5u) {
        return;
    }
    void* const table = ::nfs::net::ReportingRuntime::Global();
    using LookupFn = void* NFS_THISCALL(void*, void*);
    void* const wanted = ::nfs::CodeAt<LookupFn>(0x0078c380u)(
        table, At<void*>(record, 0x0));
    if (::nfs::frontend::SlotAt1c_78bcc0(
            ::nfs::sweep13::GetSingleton_79bac0()) == nullptr) {
        return;
    }
    if (wanted != ::nfs::CodeAt<LookupFn>(0x0078c380u)(table, nullptr)) {
        return;
    }
    At<char>(screen, 0x11a7) = 1;
    static_cast<::nfs::frontend::OnlineGameRoomScreen*>(screen)->RequestLeave();
}

// 0x0053A5C0. `ret 0x14` and the hub loaded from the global, so this handler
// carries no object.
void NFS_STDCALL Handle_53a5c0(void* target, unsigned key, int, int, int) {
    (void)target;
    if (key != 0xc407210u) {
        return;
    }
    At<unsigned>(Settings(), 0x13c) = 0;
    At<unsigned>(Settings(), 0x12c) |= 0x400u;
    Show(Text(NFS_AT(rdata_0089B044)), 0, 0, 0);
}

// 0x0053E0E0. `ret 0x10`. Six keys are named and four of them do nothing at
// all; the original sorts them by unsigned magnitude, and distinct constants
// make the plain chain the same machine. The last step overwrites the four
// arguments in place and tail jumps into the poster.
//
// thiscall, not stdcall: the address is slot 1 of the table at 0x0089EFF8, so
// the game reaches it as a method with the screen in ecx. The body never
// writes ecx, and on the 0xE1FDE1D1 arm -- `cmp eax,0xe1fde1d1; jne 0x53e14e;
// call 0x7aade0` -- it carries it straight into 0x007AADE0, which opens on
// `mov esi,ecx; mov eax,[esi+0x10]` and answers `ret`. That call is the whole
// reason `self` exists here: declared stdcall we handed 0x007AADE0 whatever
// our own caller happened to leave in ecx. The operand of `ret` does not move
// -- `this` travels in ecx and the four message words stay on the stack, so a
// thiscall with four stack arguments still takes 0x10 off.
void NFS_THISCALL Handle_53e0e0(void* self, unsigned key, int, int, int) {
    if (key == 0x911ab364u) {
        ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, int)>(Hub(), 1);
        Post(0xcac72e3du, Global<void*>(NFS_AT(data_008F32B0)), -1, 0xff);
        return;
    }
    if (key == 0xe1fde1d1u) {
        static_cast<::nfs::frontend::TrackSelectionScreen*>(self)->PublishFields();
    }
}

// 0x005206F0. `ret 8`: the object in ecx, the target and the key on the stack.
// The flag at +0x14E of the object 0x0091CA68 names is flipped, not set --
// `test cl,cl; sete cl` -- and only for the two keys the chain compares. The
// near twin of Toggle_528EC0, which flips the flag of a different object.
void NFS_THISCALL Toggle_5206f0(void* self, void* target, unsigned key) {
    if (key == 0x9120409eu || key == 0xb5971bf1u) {
        void* const holder = Global<void*>(NFS_AT(bss_0091CA68));
        At<char>(holder, 0x14e) = At<char>(holder, 0x14e) == 0 ? 1 : 0;
    }
    Post(0x92b703b5u, target, -1, 0xff);
    using KeySlotFn = void NFS_THISCALL(void*, unsigned);
    using PlainSlotFn = void NFS_THISCALL(void*);
    (*At<KeySlotFn*>(At<void*>(self, 0x0), 0x38))(self, key);
    (*At<PlainSlotFn*>(At<void*>(self, 0x0), 0xc))(self);
}

}  // namespace nfs::sweep52

NFS_BIND_CODE(0x005206f0, nfs::sweep52::Toggle_5206f0);
NFS_DIAGNOSTIC_CODE(0x005206f0, nfs::sweep52::Toggle_5206f0);
NFS_BIND_CODE(0x00520d60, nfs::sweep52::Handle_520d60);
NFS_DIAGNOSTIC_CODE(0x00520d60, nfs::sweep52::Handle_520d60);
NFS_BIND_CODE(0x00523c90, nfs::sweep52::Step_523c90);
NFS_DIAGNOSTIC_CODE(0x00523c90, nfs::sweep52::Step_523c90);
NFS_BIND_CODE(0x00525640, nfs::sweep52::Close_525640);
NFS_DIAGNOSTIC_CODE(0x00525640, nfs::sweep52::Close_525640);
NFS_BIND_CODE(0x00526320, nfs::sweep52::Construct_526320);
NFS_DIAGNOSTIC_CODE(0x00526320, nfs::sweep52::Construct_526320);
NFS_BIND_CODE(0x005263e0, nfs::sweep52::Create_5263e0);
NFS_DIAGNOSTIC_CODE(0x005263e0, nfs::sweep52::Create_5263e0);
NFS_BIND_CODE(0x005289d0, nfs::sweep52::Challenge_React);
NFS_DIAGNOSTIC_CODE(0x005289d0, nfs::sweep52::Challenge_React);
NFS_BIND_CODE(0x00528ec0, nfs::sweep52::GOAutoSave_Act);
NFS_DIAGNOSTIC_CODE(0x00528ec0, nfs::sweep52::GOAutoSave_Act);
NFS_BIND_CODE(0x00529230, nfs::sweep52::Open_529230);
NFS_DIAGNOSTIC_CODE(0x00529230, nfs::sweep52::Open_529230);
NFS_BIND_CODE(0x0052ab90, nfs::sweep52::RefreshDeviceFooterNative_52ab90);
NFS_DIAGNOSTIC_CODE(0x0052ab90, nfs::sweep52::RefreshDeviceFooterNative_52ab90);
NFS_BIND_CODE(0x0052b340, nfs::sweep52::pm_SwitchToTuning_React);
NFS_DIAGNOSTIC_CODE(0x0052b340, nfs::sweep52::pm_SwitchToTuning_React);
NFS_BIND_CODE(0x005320e0, nfs::sweep52::Handle_5320e0);
NFS_DIAGNOSTIC_CODE(0x005320e0, nfs::sweep52::Handle_5320e0);
NFS_BIND_CODE(0x00532150, nfs::sweep52::Handle_532150);
NFS_DIAGNOSTIC_CODE(0x00532150, nfs::sweep52::Handle_532150);
NFS_BIND_CODE(0x00532810, nfs::sweep52::Handle_532810);
NFS_DIAGNOSTIC_CODE(0x00532810, nfs::sweep52::Handle_532810);
NFS_BIND_CODE(0x005340f0, nfs::sweep52::Handle_5340f0);
NFS_DIAGNOSTIC_CODE(0x005340f0, nfs::sweep52::Handle_5340f0);
NFS_BIND_CODE(0x005394b0, nfs::sweep52::Confirm_5394b0);
NFS_DIAGNOSTIC_CODE(0x005394b0, nfs::sweep52::Confirm_5394b0);
NFS_BIND_CODE(0x0053a5c0, nfs::sweep52::Handle_53a5c0);
NFS_DIAGNOSTIC_CODE(0x0053a5c0, nfs::sweep52::Handle_53a5c0);
NFS_BIND_CODE(0x0053e0e0, nfs::sweep52::Handle_53e0e0);
NFS_DIAGNOSTIC_CODE(0x0053e0e0, nfs::sweep52::Handle_53e0e0);
