#include "game/net/sessions/online_manager_storage.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/language/package_text.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/link/network_link_runtime.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/frontend/language/language_services.h"
#include "game/runtime/process_state.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/online_connection_flow.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL MenuScreen_CheckKeyboard(void* self, unsigned key);
bool RaiseInGameDialog_549460(unsigned message);
unsigned NFS_THISCALL ChainHead_516ac0(void* self);
void NFS_THISCALL AnnounceFour_572ed0(void* self);
void Reset_5124e0();
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
void* PostLocalisedRecord_598c00(void* first, void* second, void* third, void* fourth, void* fifth, void* sixth, void* seventh, void* eighth, void* tenth, unsigned hash, ...);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
void* NFS_THISCALL LobbyChat_GetReceivedInvite(void* self, const char* name, unsigned key);
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);
}  // namespace nfs::race
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl
namespace nfs::str {
int Compare(const char* left, const char* right);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep04 {
void NFS_THISCALL ReleaseLocked_78fdd0(void* self);
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::sweep17 {
int SendMessage_838360(void* self, void* key, unsigned kind, void* done, void* context);
}  // namespace nfs::sweep17
namespace nfs::sweep22 {
bool NFS_THISCALL NotAFixedScreen_5864b0(void* self);
}  // namespace nfs::sweep22
namespace nfs::sweep48 {
void NFS_THISCALL PopModal_5425d0(void* self);
}  // namespace nfs::sweep48



// 0x005A4820, 2034 bytes, thiscall, `ret 0x10` at 0x005A500F -- `this` in ecx
// (`mov ebx,ecx` at 0x005A483E, parked at [esp+0xc] on entry and read back at
// 0x005A4FD7 and 0x005A4FB6) and four stack words, all four of which are
// handed on unchanged to the base handler. No answer. Two callers,
// 0x005A8B00 and 0x005A8BA0.
//
// The MSVC exception frame -- `push 0xffffffff; push 0x87375E; mov eax,fs:0`
// at 0x005A4820 and the state word at [esp+0x50] written 1, 0 and -1 at
// 0x005A4954, 0x005A4971 and 0x005A4988 -- is not reproduced; the module is
// built -fno-exceptions and that word is unwind bookkeeping, not a local.
//
// The body is a screen's message handler. It first offers the message to
// 0x0059B2C0 (0x005A4845) and when that says it took it, the function leaves
// through 0x005A4FFF without touching the base at all. Otherwise a
// binary-search chain over eleven message keys (0x005A4852..0x005A4D25 --
// comparisons, not a jump table) picks an arm, and every arm but two ends by
// falling into 0x005A4FE2, where the object's own vtable slot +0x4 is called
// with the four incoming words (`mov eax,[ebx]; call [eax+0x4]`, a double
// dereference, so a real vtable with the object in ecx). The two exceptions
// take the 0x005A4FFD exit, which pops and returns without the base call:
// arm 0x9803F6E2 when self->0x18->0x20 is nought (0x005A4AAF) and arm
// 0xE92E4847 on each of its three screen-name matches (0x005A4D3A,
// 0x005A4D55, 0x005A4D70).
//
// The arms, in the order the chain tests them:
//
//   0x62799A4C (0x005A489C) -- announce a record, but only when the screen is
//       the head of the chain and the first entry carrying a field 0x20 at
//       once (0x005A48E0, 0x005A48E8), the mode word at 0x00925E90 is three
//       (0x005A48B9), the screen is not a fixed one (0x005A48C8) and
//       self->0x18->0x28 is set (0x005A48D5). Ten words go to 0x00598C00
//       (`add esp,0x28` at 0x005A4920).
//   0x2C0E485A (0x005A4928) -- when 0x009B0FA0 has something pending, set its
//       flag and build a 0x10-byte block; joins 0x005A4979.
//   0x12B277AA (0x005A495E) -- reset and build the same block; joins too.
//       0x005A4979 hands a non-null block to 0x0062FE40 with 1 and nought.
//   0x971391A2 (0x005A4995) -- needs bit 3 or bit 6 of world->0x12C
//       (0x005A49A3, 0x005A49AB). The counter at 0x008F32BC then splits three
//       ways off one `test eax,eax`: above nought publishes it with '%s %d'
//       (0x005A49FA), below nought only selects the child with 1
//       (0x005A4A76, reached by the `jne` at 0x005A4A07), and nought resets
//       the counter to -1 and pops the screen stack unless the current screen
//       is one of three named ones (0x005A4A19, 0x005A4A34, 0x005A4A4F).
//   0x9757A0C0 (0x005A4ABA) -- 0x00572ED0 on the screen.
//   0x9803F6E2 (0x005A4AA7) -- leave without the base when self->0x18->0x20 is
//       nought, otherwise do nothing and let the base run.
//   0xA94D69F2 (0x005A4AC6) -- reset, pop the stack, pop the modal, and hand
//       the screen name to 0x00533460.
//   0xC98356BA (0x005A4B2A) -- count the pending screen down (0x005A4B4E) and
//       emit 0xE92E4847 at zero (0x005A4B76); then, when the online mode is
//       at least two and 0x009B42A4 says the service is up, close whatever
//       0x0078B720 answers; then raise the in-game dialog when the pair of
//       flags at 0x0091CA58 and 0x0091CA60 allows it.
//   0xC519BFC0 (0x005A4BDC) -- open the messenger once, when no dialog is up
//       and enough time has passed. The test at 0x005A4C05 is
//       `fild; fmul ds:0x890984; fcomp ds:0x8F42C0; fnstsw; test ah,0x41;
//       jne`: C3 and C0 are both clear only for "greater", so the falling
//       path is a strict `>` and an unordered compare jumps away with it,
//       which is what C++ `>` does. There is no `fst` or `fstp` anywhere in
//       the sequence, so the product is never rounded and the first operand
//       is widened rather than a volatile slot being used. The int the
//       original converts is written into [esp+0x10] (0x005A4C01) -- the same
//       slot that parks `this` -- which is safe there because the arm reaches
//       the tail through ebx and never reads the slot again.
//   0xBE34E004 (0x005A4C87) -- `0x009257EC = 1`.
//   0xCAC20C24 (0x005A4C96) -- bit 6 of world->0x12C picks the LAN server
//       list (three fields of the block at world+0x134 are set first) over
//       the EA login screen.
//   0xF764CBE7 (0x005A4D16) -- `0x008F48E8 = 5`.
//   0xE92E4847 (0x005A4D25) -- join a game; see JoinGame below.
//
// Two calls are the MSVC pattern where a word pushed for an outer call is
// left standing across an inner cdecl call and read by it in place. At
// 0x005A49DD the counter is pushed, 0x0056BC10 is called with its own word
// and `add esp,0x4` cleans only that one, so the counter is the last argument
// of 0x005252D0 (`add esp,0x14`, five words). At 0x005A4FAC the constant
// 0x331F4F58 is pushed once and serves both as 0x0056BC10's argument and as
// the word past 0x00598970's seven named ones -- that call cleans eight
// (`add esp,0x20` at 0x005A4FD4) and 0x00598970 starts its va_list at that
// very slot (`lea eax,[esp+0x20]` at 0x00598978), so the constant is passed
// on as the one variable argument. Transcribed with both words.
//
// 0x00652B00 is called here as cdecl with one stack word (`push edx;
// call 0x652B00; add esp,0x4` at 0x005A4EA3), and its target 0x007C7250
// reads [ebp+0x8] and returns bare, which agrees; ::nfs::memory::runtime::ReleaseUnspecified
// is declared the same way.
//
// One more thing the original does that C++ cannot: `xor bl,bl` at 0x005A4DC3
// and `mov bl,0x1` at 0x005A4E1F use the low byte of the register holding
// `this` as the "a matching entry was seen" flag, which is why `this` has to
// be fetched back out of its slot at 0x005A4FD7. Written here as a plain
// bool; the object is never lost in the first place.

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

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class Fn>
Fn* VirtualAt(void* object, unsigned slot) {
    void* const table = *static_cast<void**>(object);
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(table) + slot);
}

// 0x0059B2C0: the message offered to the screen's own handler first. thiscall,
// `ret 0x4`. Ours, hence CodeAt.
using HandleFn = bool NFS_THISCALL(void* self, unsigned key);

// 0x00516AC0: the head of the screen chain. thiscall, no stack words. Ours.
using ChainHeadFn = unsigned NFS_THISCALL(void* self);

// 0x00516A90: the first entry of that chain carrying a field 0x20. thiscall,
// no stack words. Ours, behind NFS_KEEP_EDX_THISCALL_R.
using FirstWithFieldFn = void* NFS_THISCALL(const void* self);

// 0x005864B0: the screen is not one of the fixed ones. thiscall, no stack
// words. Ours.
using NotFixedFn = bool NFS_THISCALL(void* self);

// 0x00598C00: a localised record announced. cdecl, variadic, ten named words.
// Ours.
using PostRecordFn = void*(void* first, void* second, void* third,
                           void* fourth, void* fifth, void* sixth,
                           void* seventh, void* eighth, void* tenth,
                           unsigned hash, ...);

// 0x00735620: something pending on that object. thiscall, no stack words.
// Ours.
using PendingFn = unsigned NFS_THISCALL(void* self);

// OnlineManager::CompleteRace owns participant settlement and state changes.

// 0x00627400: the bump allocator. cdecl, one word. Ours.
using AllocFn = void*(unsigned size);


// 0x005124E0: the screen state reset. cdecl, no words. Ours.
using ResetFn = void();

// 0x00524920: a child of a widget selected by key. cdecl, four words. Ours.
using SelectChildFn = void(const char* screen, const void* key,
                           const void* childKey, char alsoClear);

// 0x0056BC10: a hash looked up in the string table, or a fallback. cdecl, one
// word. Ours.

// 0x005252D0: a formatted line posted to a widget. cdecl, variadic. Still the
// game's own.
using PostFn = void*(void* screen, unsigned key, const char* format, ...);

// 0x005AF1C0: the upper-cased hash of a name. cdecl, one word. Ours.
using HashFn = unsigned(const char* text);

// 0x005258B0: screens popped off the stack. thiscall, `ret 0x4`. Ours.
using PopScreensFn = void NFS_THISCALL(void* self, int count);

// 0x00572ED0: thiscall, no stack words. Ours.
using AnnounceFn = void NFS_THISCALL(void* self);

// 0x005425D0: the modal popped. thiscall, no stack words. Ours.
using PopModalFn = void NFS_THISCALL(void* self);

// 0x00533460: cdecl, one word -- the body reads no incoming slot, but the
// caller pushes and cleans one. Still the game's own.
using ScreenTakeFn = void(void* screen);


// 0x0078B260: the service's availability. thiscall, no stack words. Ours.
using AvailabilityFn = int NFS_THISCALL(void* self);

// 0x00794F80 and 0x0079A9E0 and 0x0079BAC0: singletons. cdecl, no words. Ours.
using SingletonFn = void*();


// 0x00549460: the in-game dialog raised. cdecl, one word. Ours.
using RaiseDialogFn = bool(unsigned message);

// 0x00516AF0: a screen looked up by name. thiscall, `ret 0x4`. Ours.

// 0x005257F0 and 0x00525940: a screen opened. thiscall, `ret 0x10`. Both ours.
using OpenScreenFn = void NFS_THISCALL(void* self, unsigned char* name,
                                       void* payload, void* extra, char quiet);


// 0x00794790: the once-object. cdecl, no words. Ours.
using OnceFn = void*();

// 0x0078FDD0: that object released. thiscall, no stack words. Ours.
using ReleaseFn = void NFS_THISCALL(void* self);

// 0x0045D3A0: how far a node stands from the head of a ring; with a null node
// it answers the length. thiscall, `ret 0x4`. Ours.
using RingPositionFn = unsigned NFS_THISCALL(const void* self,
                                             const void* node);

// 0x00790370: the n-th node of the ring at +0x10. thiscall, `ret 0x4`. Ours,
// as nfs::net::ElementAt<0x10u>.
using ElementAtFn = void* NFS_THISCALL(void* self, int position);

// 0x00460D20 and 0x00460C70: bStrCmp and bStrCpy. cdecl, two words each. Both
// ours.
using CompareFn = int(const char* left, const char* right);
using CopyFn = char*(char* destination, const char* source);

// 0x0078C730: the singleton at 0x009B4C08. cdecl, no words. Ours.
using OwnerSingletonFn = void*();

// 0x00838360: a message sent through that owner. cdecl, five words. Ours.
using SendMessageFn = int(void* self, void* key, unsigned kind, void* done,
                          void* context);

// 0x00652B00: `jmp 0x007C7250`, the deallocator. Called here cdecl with one
// word, which is what 0x007C7250 reads. Ours, hence CodeAt -- see the note in
// the head comment about the declaration.

// 0x007902F0: the ring entry matching a name and a key. thiscall, `ret 0x8`.
// Ours.
using FindByKeyAndNameFn = void* NFS_THISCALL(void* self, const char* name,
                                              unsigned key);

// 0x0083A670 and 0x0083B210: a named value found in a text and copied out.
// cdecl, two and four words. Both ours.

// 0x00798380: thiscall, `ret 0xc`. Still the game's own.
using AnnounceEntryFn = void NFS_THISCALL(void* self, void* first,
                                          void* second, void* third);

// 0x0079EE50: the join started. thiscall, `ret 0x10`. Still the game's own.
using JoinFn = void* NFS_THISCALL(void* self, const char* name,
                                  const char* password, void* callback,
                                  void* context);

// 0x0059B0A0: the answer of that join handed back to the screen. thiscall,
// `ret 0x4`. Still the game's own.
using TakeAnswerFn = void NFS_THISCALL(void* self, void* answer);

// 0x00598970: cdecl, variadic, seven named words -- its va_list starts at the
// eighth (`lea eax,[esp+0x20]` at 0x00598978). Still the game's own.
using PostChoiceFn = void(void* screen, const char* text, int first,
                          unsigned second, int third, int fourth,
                          unsigned format, ...);

// The vtable slot +0x4 the tail calls, with the four incoming words.
using BaseFn = void NFS_THISCALL(void* self, unsigned key, void* second,
                                 void* third, void* fourth);

// 0x005A489C.
void AnnounceChainHead(void* self) {
    void* const chainHead = reinterpret_cast<void*>(
        ::nfs::Named<ChainHeadFn>(&::nfs::frontend::ChainHead_516ac0)(NFS_OBJ(publishedFrontendController)));
    void* const firstWithField =
        ::nfs::CodeAt<FirstWithFieldFn>(0x00516a90u)(NFS_OBJ(publishedFrontendController));
    void* const node = At<void*>(self, 0x18);

    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 3) {
        return;
    }
    if (!::nfs::Named<NotFixedFn>(&::nfs::sweep22::NotAFixedScreen_5864b0)(self)) {
        return;
    }
    if (At<unsigned char>(node, 0x28) == 0u) {
        return;
    }
    if (node != firstWithField) {
        return;
    }
    if (firstWithField != chainHead) {
        return;
    }

    ::nfs::Named<PostRecordFn>(&::nfs::frontend::PostLocalisedRecord_598c00)(
        At<void*>(self, 0x10), const_cast<char*>(Text(NFS_AT(sharedZeroSentinel))),
        reinterpret_cast<void*>(3u), reinterpret_cast<void*>(0x70e01038u),
        reinterpret_cast<void*>(0x417b25e4u),
        reinterpret_cast<void*>(0xbe34e004u),
        reinterpret_cast<void*>(0x34dc1bcfu),
        reinterpret_cast<void*>(0x34dc1bcfu), reinterpret_cast<void*>(1u),
        0x075cac3bu);
}

// 0x005A4979, the tail both block-building arms join.
void StartBlock(void* block) {
    if (block != nullptr) {
        ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(block, 1, 0);
    }
}

// 0x005A4995.
void PublishPendingCount(void* self) {
    const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
    if ((flags & 0x8u) == 0u && (flags & 0x40u) == 0u) {
        return;
    }

    const int count = Global<int>(NFS_AT(data_008F32BC));
    if (count > 0) {
        ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
            At<const char*>(self, 0x10),
            reinterpret_cast<const void*>(0xb977eeb0u),
            reinterpret_cast<const void*>(0x02c856edu), 0);
        ::nfs::frontend::FormatPackageText(
            At<void*>(self, 0x10), 0xb977eeb0u, Text(NFS_AT(rdata_008A27A0)),
            ::nfs::frontend::FindOrFallback(0x250d0152u),
            Global<int>(NFS_AT(data_008F32BC)));
        return;
    }

    if (count < 0) {
        ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectChildByKey_524920)(
            At<const char*>(self, 0x10),
            reinterpret_cast<const void*>(0xb977eeb0u),
            reinterpret_cast<const void*>(0x0016a259u), 1);
        return;
    }

    Global<int>(NFS_AT(data_008F32BC)) = -1;

    if (At<unsigned>(At<void*>(self, 0x18), 0x10) ==
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089B2C8)))) {
        return;
    }
    if (At<unsigned>(At<void*>(self, 0x18), 0x10) ==
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_00897414)))) {
        return;
    }
    if (At<unsigned>(At<void*>(self, 0x18), 0x10) ==
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089AE20)))) {
        return;
    }

    ::nfs::frontend::ScreenPackageStack::PopAs<PopScreensFn>(NFS_OBJ(publishedFrontendController), 1);
}

// 0x005A4B2A.
void CountPendingScreenDown(void* self) {
    if (Global<int>(NFS_AT(data_008F48E8)) >= 0 &&
        reinterpret_cast<void*>(::nfs::Named<ChainHeadFn>(&::nfs::frontend::ChainHead_516ac0)(
            NFS_OBJ(publishedFrontendController))) == At<void*>(self, 0x18)) {
        int remaining = Global<int>(NFS_AT(data_008F48E8));
        if (remaining > 0) {
            --remaining;
            Global<int>(NFS_AT(data_008F48E8)) = remaining;
        }
        if (remaining == 0) {
            Global<int>(NFS_AT(data_008F48E8)) = -1;
            PostScreenEvent(
                NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0xe92e4847u),
                At<const char*>(self, 0x10), 0xff);
        }
    }

    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) >= 2 &&
        ::nfs::Named<AvailabilityFn>(&::nfs::net::Availability_78b260)(
            reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress())) != 0) {
        auto* const queue = ::nfs::net::LobbyCore::RequestQueue(
            ::nfs::net::LobbyCore::Global());
        if (queue != nullptr) {
            ::nfs::net::SessionRequestQueue::ResetReason(queue, 0);
        }
    }

    if (Global<char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) != 1) {
        return;
    }
    if (::nfs::frontend::ActiveInGameDialogSlot() != nullptr) {
        return;
    }
    ::nfs::Named<RaiseDialogFn>(&::nfs::frontend::RaiseInGameDialog_549460)(0u);
}

// 0x005A4BDC.
void OpenMessengerOnce(void* self, void* third) {
    if (ScreenPackageStack::FindCurrentPackage(Text(NFS_AT(rdata_0089E580))) != nullptr) {
        return;
    }

    const int elapsed = NFS_OBJ(publishedWallClockTicks) - Global<int>(NFS_AT(bss_0091CC24));
    if (!(static_cast<long double>(elapsed) * Global<const float>(NFS_AT(sharedQuarterMillisecond)) >
          Global<const float>(NFS_AT(data_008F42C0)))) {
        return;
    }

    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) < 2) {
        return;
    }
    if (At<char>(self, 0xc) == 0) {
        return;
    }
    if (ScreenPackageStack::FindCurrentPackage(Text(NFS_AT(rdata_0089E580))) != nullptr) {
        return;
    }
    if (Global<char>(NFS_AT(bss_0091D260)) != 0) {
        return;
    }

    ::nfs::frontend::ScreenPackageStack::PushAs<OpenScreenFn>(
        NFS_OBJ(publishedFrontendController),
        reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089DDF4)), nullptr, third, 0);
    Global<char>(NFS_AT(bss_0091D260)) = 1;
}

// 0x005A4C96.
void OpenLanOrLogin(void* self) {
    ::nfs::net::NetworkLinkRuntime::StopLobbyServices();
    ::nfs::Named<ReleaseFn>(&::nfs::sweep04::ReleaseLocked_78fdd0)(::nfs::Named<OnceFn>(&::nfs::net::OnceObject_794790)());

    void* const world = NFS_OBJ(bss_0091CF90, .field_00);
    if ((At<unsigned>(world, 0x12c) & 0x40u) != 0u) {
        unsigned char* const block = static_cast<unsigned char*>(world) + 0x134;
        At<int>(block, 0x6c) = At<int>(world, 0x19c);
        At<int>(block, 0x68) = 0;
        At<int>(block, 0x48) = 0;
        ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
            NFS_OBJ(publishedFrontendController),
            reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089AE38)), nullptr, nullptr, 0);
        return;
    }

    // Read the unused package word before the active flow, as the native caller does.
    (void)*reinterpret_cast<void* const volatile*>(static_cast<unsigned char*>(self) + 0x10);
    auto* const flow = *reinterpret_cast<OnlineConnectionFlow* volatile*>(NFS_AT(bss_0091CA68));
    flow->OpenStage(Text(NFS_AT(rdata_0089AF20)));
}

// 0x005A4DDC..0x005A4E3D: the ring walked for the entry whose name at +0xC
// matches the buffer at 0x0091C39C. Answers false where the original goes to
// 0x005A4FAC -- an empty ring or no match at all. Both the head test and the
// foot of the loop ask for the length afresh, as the original does at
// 0x005A4DE7 and 0x005A4E2C.
bool FindOwnerKey(unsigned* ownerKey) {
    int index = 0;
    if (static_cast<int>(::nfs::Named<RingPositionFn>(&::nfs::stl::RingPositionOf)(
            static_cast<unsigned char*>(
                ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)()) + 0x10,
            nullptr)) <= 0) {
        return false;
    }

    bool matched = false;
    for (;;) {
        void* const entry = ::nfs::CodeAt<ElementAtFn>(0x00790370u)(
            ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), index);
        if (entry == nullptr) {
            break;
        }
        if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                static_cast<const char*>(entry) + 0xc,
                Text(NFS_AT(bss_0091C39C))) == 0) {
            *ownerKey = At<unsigned>(entry, 0x8);
            matched = true;
        }
        ++index;
        if (index >= static_cast<int>(::nfs::Named<RingPositionFn>(&::nfs::stl::RingPositionOf)(
                static_cast<unsigned char*>(
                    ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)()) + 0x10,
                nullptr))) {
            break;
        }
    }
    return matched;
}

// 0x005A4E42: the pending record carries both the name and the password.
void TakeFromPendingRecord(char* gameName, char* password) {
    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        gameName,
        static_cast<const char*>(NFS_OBJ(bss_0091CACC)) + 0x4c);
    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        password,
        static_cast<const char*>(NFS_OBJ(bss_0091CACC)) + 0xec);

    if (At<char>(NFS_OBJ(bss_0091CACC), 0x110) == 1) {
        ::nfs::Named<SendMessageFn>(&::nfs::sweep17::SendMessage_838360)(
            At<void*>(::nfs::Named<OwnerSingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8),
            reinterpret_cast<void*>(NFS_AT(bss_0091C39C)), 0u, nullptr, nullptr);
    }

    ::nfs::memory::runtime::Release(NFS_OBJ(bss_0091CACC));
    NFS_OBJ(bss_0091CACC) = nullptr;
}

// 0x005A4EB8: no pending record, so the pair is read out of the entry the
// walk found.
void TakeFromRingEntry(char* gameName, char* password, unsigned ownerKey) {
    void* const owner = ::nfs::Named<FindByKeyAndNameFn>(&::nfs::net::LobbyChat_GetReceivedInvite)(
        ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), Text(NFS_AT(bss_0091C39C)), ownerKey);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(
            At<const char*>(owner, 0x20), Text(NFS_AT(rdata_008A2784))),
        gameName, 0x24, Text(NFS_AT(rdata_008A2790)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(
            At<const char*>(owner, 0x20), Text(NFS_AT(rdata_0089E994))),
        password, 0xd, Text(NFS_AT(sharedZeroSentinel)));

    ::nfs::CodeAt<AnnounceEntryFn>(0x00798380u)(
        ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(),
        static_cast<unsigned char*>(owner) + 0xc, At<void*>(owner, 0x8),
        nullptr);
}

// 0x005A4F2E: the password is written into both fields of the lobby block --
// the original reads [esp+0x14], the password buffer, at 0x005A4F34,
// 0x005A4F55 and 0x005A4F73, never the name buffer -- and the byte at +0x10
// says whether there is one at all.
void JoinWithCredentials(void* self, char* gameName, char* password) {
    unsigned char* const lobby =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;

    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        reinterpret_cast<char*>(lobby + 0x11),
        password[0] != '\0' ? password : Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        reinterpret_cast<char*>(lobby + 0x1e),
        password[0] != '\0' ? password : Text(NFS_AT(sharedZeroSentinel)));
    lobby[0x10] = password[0] != '\0' ? 1u : 0u;

    void* const answer = ::nfs::CodeAt<JoinFn>(0x0079ee50u)(
        ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)(), gameName, password,
        CodeAddress<void*>(0x0059b110u), self);
    ::nfs::CodeAt<TakeAnswerFn>(0x0059b0a0u)(self, answer);
}

// Arm 0xE92E4847. Answers false where the original leaves through 0x005A4FFD
// without the base call.
bool JoinGame(void* self) {
    if (At<unsigned>(At<void*>(self, 0x18), 0x10) ==
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089B2C8)))) {
        return false;
    }
    if (At<unsigned>(At<void*>(self, 0x18), 0x10) ==
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_00897414)))) {
        return false;
    }
    if (At<unsigned>(At<void*>(self, 0x18), 0x10) ==
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089DDF4)))) {
        return false;
    }

    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) >= 2) {
        // 0x005A4D89..0x005A4DD1: both buffers cleared a word at a time, the
        // two runs interleaved. Their sizes come from the stores themselves --
        // 0x24 bytes of name from [esp+0x24] to [esp+0x47] and 0xD of
        // password from [esp+0x14] to [esp+0x20].
        char gameName[0x24];
        char password[0xd];

        gameName[0] = '\0';
        ::nfs::StoreWord(gameName, 0x1, 0u);
        ::nfs::StoreWord(gameName, 0x5, 0u);
        ::nfs::StoreWord(gameName, 0x9, 0u);
        ::nfs::StoreWord(gameName, 0xd, 0u);
        ::nfs::StoreWord(gameName, 0x11, 0u);
        ::nfs::StoreWord(gameName, 0x15, 0u);
        ::nfs::StoreWord(gameName, 0x19, 0u);
        ::nfs::StoreWord(gameName, 0x1d, 0u);
        const unsigned short zeroPair = 0u;
        __builtin_memcpy(gameName + 0x21, &zeroPair, sizeof zeroPair);
        gameName[0x23] = '\0';

        password[0] = '\0';
        ::nfs::StoreWord(password, 0x1, 0u);
        ::nfs::StoreWord(password, 0x5, 0u);
        ::nfs::StoreWord(password, 0x9, 0u);

        unsigned ownerKey = 0u;
        void* record = NFS_OBJ(bss_0091CACC);
        bool found = true;
        if (record != nullptr) {
            ownerKey = At<unsigned>(record, 0x4);
        } else {
            found = FindOwnerKey(&ownerKey);
            if (found) {
                record = NFS_OBJ(bss_0091CACC);
            }
        }

        if (found) {
            if (record != nullptr) {
                TakeFromPendingRecord(gameName, password);
            } else {
                TakeFromRingEntry(gameName, password, ownerKey);
            }
            JoinWithCredentials(self, gameName, password);
        } else {
            // 0x005A4FAC.
            ::nfs::CodeAt<PostChoiceFn>(0x00598970u)(
                At<void*>(self, 0x10), Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, -1,
                -1, ::nfs::frontend::FindOrFallback(0x331f4f58u),
                0x331f4f58u);
        }
    }

    // 0x005A4FDB, reached by every path of this arm that does not leave early.
    Global<char>(NFS_AT(bss_0091D261)) = 0;
    return true;
}

}  // namespace

void NFS_THISCALL DispatchScreenMessage_5a4820(void* self, unsigned key,
                                               void* second, void* third,
                                               void* fourth) {
    if (::nfs::Named<HandleFn>(&::nfs::frontend::MenuScreen_CheckKeyboard)(self, key)) {
        return;
    }

    switch (key) {
    case 0x62799a4cu:
        AnnounceChainHead(self);
        break;

    case 0x2c0e485au:
        if (::nfs::Named<PendingFn>(&::nfs::race::Pending_735620)(
                reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))) == 0u) {
            break;
        }
        reinterpret_cast<::nfs::net::OnlineManager*>(NFS_AT(onlineManagerStorage))->CompleteRace(1);
        StartBlock(::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x10u));
        break;

    case 0x12b277aau:
        ::nfs::Named<ResetFn>(&::nfs::frontend::Reset_5124e0)();
        StartBlock(::nfs::Named<AllocFn>(&::nfs::memory::BumpAllocate)(0x10u));
        break;

    case 0x971391a2u:
        PublishPendingCount(self);
        break;

    case 0x9757a0c0u:
        ::nfs::Named<AnnounceFn>(&::nfs::frontend::AnnounceFour_572ed0)(self);
        break;

    case 0x9803f6e2u:
        if (At<void*>(At<void*>(self, 0x18), 0x20) == nullptr) {
            return;
        }
        break;

    case 0xa94d69f2u:
        ::nfs::Named<ResetFn>(&::nfs::frontend::Reset_5124e0)();
        ::nfs::frontend::ScreenPackageStack::PopAs<PopScreensFn>(NFS_OBJ(publishedFrontendController), 0);
        ::nfs::Named<PopModalFn>(&::nfs::sweep48::PopModal_5425d0)(NFS_OBJ(publishedFrontendController));
        ::nfs::CodeAt<ScreenTakeFn>(0x00533460u)(At<void*>(self, 0x10));
        break;

    case 0xc98356bau:
        CountPendingScreenDown(self);
        break;

    case 0xc519bfc0u:
        OpenMessengerOnce(self, third);
        break;

    case 0xbe34e004u:
        ::nfs::game::ProcessState::RequestQuit();
        break;

    case 0xcac20c24u:
        OpenLanOrLogin(self);
        break;

    case 0xf764cbe7u:
        Global<int>(NFS_AT(data_008F48E8)) = 5;
        break;

    case 0xe92e4847u:
        if (!JoinGame(self)) {
            return;
        }
        break;

    default:
        break;
    }

    VirtualAt<BaseFn>(self, 0x4)(self, key, second, third, fourth);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a4820, nfs::frontend::DispatchScreenMessage_5a4820);
NFS_DIAGNOSTIC_CODE(0x005a4820, nfs::frontend::DispatchScreenMessage_5a4820);
