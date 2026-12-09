#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/legacy/feimpounddata.h"
#include "game/frontend/garage/player_car_database_records.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long long NFS_THISCALL ScaledAttribute_581760(void* self);
unsigned NFS_THISCALL CountMatches_576f10(void* self, unsigned first, unsigned second);
void NFS_THISCALL RefreshImpoundState_7a34f0(void* self);
void NFS_THISCALL SubtractClamped_56d7a0(void* self, unsigned amount);
void* PostLocalisedText_598a60(void* first, void* second, void* third, void* fourth, void* fifth, unsigned hash, ...);
}  // namespace nfs::frontend



// 0x007AD490, 420 bytes, thiscall over four stack words: `mov esi,ecx` at
// 0x007AD49A and `ret 0x10` at every one of its five exits. One caller,
// 0x007C1770. Only the first of the four words is ever read -- `mov
// eax,[esp+0x4]` at 0x007AD490, before the one push -- and it is the key the
// whole body branches on. The other three are read by nobody here; the slot of
// the first is even reused as scratch for a `fild` at 0x007AD552, which is
// what the original does with an argument it has finished with.
//
// Five keys are handled, and MSVC laid them out as a binary search around
// 0xA0FC39F9 (the unsigned `ja`/`je` pair at 0x007AD49C). Any other key falls
// through to 0x007AD630 and the body does nothing at all.
//
//   0x8DEFA48B -- clear slot 0x14 of the table at 0x0091D928, step the
//     counter at [self+0x4]+2 and refresh (0x007AD4BA).
//   0x3FDC64C1 -- push the word 1 onto the object 0x00516E10 answers, take bit
//     0 out of [0x0091CF90]+0x12C and put bit 8 in, and open the screen
//     'MainMenu_Sub.fng'. The original reaches 0x00525940 by a tail `jmp`
//     after writing its own four incoming argument slots (0x007AD508); both
//     sides are thiscall with four words, so an ordinary call carries the same
//     stack.
//   0xA0FC39F9 -- clear [self+0x4]+2, set [self+0x4] to zero, then ask
//     0x00581760 about [self+0x8] and take that answer *through the
//     coprocessor*: its low word is converted as unsigned (`fild` with the
//     conditional `fadd ds:0x891214` at 0x007AD55C) and truncated back by
//     0x007C4B80, which is `_ftol`. Only eax of its edx:eax answer is used.
//     The result goes to 0x0056D7A0 on [0x0091CF90]+0x10+0xA8.
//   0xE845BC1C -- the same clear and set, then slot 0x15 of 0x0091D928
//     (0x007AD598).
//   0xE0B38195 -- a refusal chain: nothing happens if 0x005811A0 on
//     [0x0091CF90]+0x10+0x414 answers one or more, and nothing happens if
//     0x00576F10 counts one or more matches of slot 0x15. Otherwise bit 11 is
//     put into the word at [0x0091CF90]+0x10+0xAC and written back one word
//     further on -- into +0xAC of the base plus 0xA8, that is +0xAC again,
//     which is how the original writes it (`add eax,0xa8` at 0x007AD605 and
//     `mov [eax+0x4],ecx` at 0x007AD61C reach +0xAC) -- and 'GameOver.fng' is
//     posted through 0x00598A60 with six words.
//
// Four of the five arms end with 0x007A34F0 on the object; the fifth, the
// screen one, does not.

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


// 0x00576C90 and 0x00576F10: thiscall, `ret 0x8` each. Replaced by
// nfs::frontend::ClearSlot_576c90 and CountMatches_576f10, hence CodeAt.
using SlotFn = void* NFS_THISCALL(void* self, unsigned first, unsigned second);
using CountFn = unsigned NFS_THISCALL(void* self, unsigned first,
                                      unsigned second);

// 0x007A34F0: thiscall, no stack words. Replaced by
// nfs::frontend::RefreshImpoundState_7a34f0, hence CodeAt.
using RefreshFn = void NFS_THISCALL(void* self);

// 0x00516E10: cdecl, no arguments at all -- `mov eax,ds:0x91cae0; ret`. The
// `push 0x1` in front of the call at 0x007AD4DE is not its argument but the
// one 0x00516E30 takes. Replaced by FEManager::Current.
using GlobalFn = void*();

// 0x00516E30: thiscall, `ret 0x4`. Replaced by nfs::frontend::Push18_516e30.
using PushFn = void* NFS_THISCALL(void* self, void* value);

// 0x00525940: thiscall, `ret 0x10`. Replaced by
// nfs::frontend::OpenScreen_525940, hence CodeAt.
using OpenScreenFn = void NFS_THISCALL(void* self, const char* name,
                                       void* payload, void* extra, char quiet);

// 0x00581760: thiscall, no stack words; its answer is edx:eax and only eax is
// used here. Replaced by nfs::frontend::ScaledAttribute_581760, hence CodeAt.
using ScaledFn = long long NFS_THISCALL(void* self);

// 0x0056D7A0: thiscall, `ret 0x4`. Replaced by
// nfs::frontend::SubtractClamped_56d7a0, hence CodeAt.
using SubtractFn = void NFS_THISCALL(void* self, unsigned amount);


// 0x00598A60: cdecl, six words here. Replaced by
// nfs::frontend::PostLocalisedText_598a60, hence CodeAt.
using PostFn = void*(void* first, void* second, void* third, void* fourth,
                     void* fifth, unsigned hash, ...);

constexpr auto kSlotTable = [] { return ::nfs::frontend::CareerMarkerRecordAddress(); };
constexpr auto kShell = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kRegistry = NFS_DATA_LOCATION(publishedFrontendController);

// Two document names the original pushes by address -- 0x007AD520 and
// 0x007AD622. Both pointers outlive the call: the screen opener parks its
// name in the game's own table at 0x0091CAE8
// (`mov DWORD PTR [eax*4+0x91cae8],edi` at 0x00525962), and the dialog
// carries its own into a descriptor that is copied into 0x008F5128 whole.
// Written as literals of ours, it is the address of our .rdata that stands
// there afterwards.
constexpr auto kMainMenuSub = NFS_DATA_LOCATION(rdata_0089D1F0);
constexpr auto kGameOver = NFS_DATA_LOCATION(rdata_0089F86C);

inline const char* Literal(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}

inline void* Step(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The pointer held by the menu controller addresses a career record.
// The embedded impound data starts two bytes into that same record.
void ClearImpoundTransition(void* controller) {
    auto& record = At<PlayerCarCareerRow* volatile>(controller, 4);
    FEImpoundData::ClearTransition(
        static_cast<FEImpoundData*>(Step(record, 2)));
    static_cast<volatile PlayerCarCareerRow*>(record)->unk_0c = 0;
}

}  // namespace

void NFS_THISCALL HandleMenuEvent_7ad490(void* self, unsigned key, unsigned,
                                         unsigned, unsigned) {
    switch (key) {
        case 0x8defa48bu: {
            ::nfs::frontend::MarkerRecordBank(
                ::nfs::OpaqueAt<void>(NFS_LOCATION_ADDRESS(kSlotTable))).Clear(0x14u, 0u);
            ::nfs::frontend::FEImpoundData::Advance(
                static_cast<FEImpoundData*>(Step(At<void*>(self, 0x4), 0x2)));
            ::nfs::Named<RefreshFn>(&::nfs::frontend::RefreshImpoundState_7a34f0)(self);
            return;
        }

        case 0x3fdc64c1u: {
            ::nfs::frontend::FEManager::Current()->SetGarageType(1);
            At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kShell)), 0x12c) &= 0xfffffffeu;
            At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kShell)), 0x12c) |= 0x100u;
            ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
                Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), Literal(NFS_LOCATION_ADDRESS(kMainMenuSub)), nullptr,
                nullptr, 0);
            return;
        }

        case 0xa0fc39f9u: {
            ClearImpoundTransition(self);

            const int scaled = static_cast<int>(
                ::nfs::Named<ScaledFn>(&::nfs::frontend::ScaledAttribute_581760)(At<void*>(self, 0x8)));
            const int amount =
                ::nfs::math::IntegerConversion::ToInt32(static_cast<unsigned>(scaled));

            ::nfs::Named<SubtractFn>(&::nfs::frontend::SubtractClamped_56d7a0)(
                Step(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kShell)), 0x10), 0xa8),
                static_cast<unsigned>(amount));
            ::nfs::Named<RefreshFn>(&::nfs::frontend::RefreshImpoundState_7a34f0)(self);
            return;
        }

        case 0xe845bc1cu: {
            ClearImpoundTransition(self);
            ::nfs::frontend::MarkerRecordBank(
                ::nfs::OpaqueAt<void>(NFS_LOCATION_ADDRESS(kSlotTable))).Clear(0x15u, 0u);
            ::nfs::Named<RefreshFn>(&::nfs::frontend::RefreshImpoundState_7a34f0)(self);
            return;
        }

        case 0xe0b38195u: {
            if (static_cast<FEPlayerCarDB*>(
                    Step(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kShell)), 0x10), 0x414))->CountIdleCareerRows() >= 1) {
                return;
            }
            if (static_cast<int>(::nfs::Named<CountFn>(&::nfs::frontend::CountMatches_576f10)(
                    ::nfs::OpaqueAt<void>(NFS_LOCATION_ADDRESS(kSlotTable)), 0x15u, 0u)) > 0) {
                return;
            }

            unsigned char* const owner =
                static_cast<unsigned char*>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kShell)),
                                                      0x10));
            const unsigned raised = At<unsigned>(owner, 0xac) | 0x800u;
            At<unsigned>(owner + 0xa8, 0x4) = raised;

            ::nfs::Named<PostFn>(&::nfs::frontend::PostLocalisedText_598a60)(
                At<void*>(self, 0x14),
                const_cast<char*>(Literal(NFS_LOCATION_ADDRESS(kGameOver))),
                reinterpret_cast<void*>(1),
                reinterpret_cast<void*>(0x417b2601u),
                reinterpret_cast<void*>(0x3fdc64c1u), 0x164bed94u);
            return;
        }

        default:
            return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ad490, nfs::frontend::HandleMenuEvent_7ad490);
NFS_DIAGNOSTIC_CODE(0x007ad490, nfs::frontend::HandleMenuEvent_7ad490);
