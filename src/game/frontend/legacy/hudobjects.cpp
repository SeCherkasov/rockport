#include "core/original_data/shared/shared_numeric_constants.h"
#include <bit>
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/sim/world.h"
#include "game/frontend/packages/fepackage.h"
#include "game/race/parameters/race_parameters.h"
#include "game/file/archives/chunk_loader.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/minimap.h"
#include "game/frontend/messages/raceovermessage.h"
#include "game/frontend/widgets/nitrousgauge.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);
}  // namespace nfs::frontend



// A run of small members from the 0x00566980..0x00568C50 stretch: the HUD-side
// objects the game keeps one table of records in, plus the countdown and the
// chop bookkeeping that sit next to them in the image.
//
// They are gathered here by neighbourhood rather than by subsystem. What they
// share is shape: a store guarded by a comparison, a walk over a fixed-stride
// array of records held by `this`, a float read out of .rdata, and a handful of
// announcements pushed through the two registry calls the file already has.
//
// Three things needed reading rather than guessing. The first compare in
// 0x005683A0 and both in 0x005689C0 go through `fnstsw`, where the meaning is
// carried by the parity of the condition bits and not by the bits themselves;
// each is spelled out where it is used. The local slot of 0x00568330 is the one
// `push ecx` opened and 0x432F0000 then filled -- the incoming argument is never
// read at all. And 0x005689C0's `jmp DWORD PTR [eax*4+0x568A9C]` is a five-entry
// table right behind the body: 0 and 4 pick 0x19, 1 and 3 pick 0x32, 2 leaves.

namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory

namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory

namespace nfs::frontend {
void PublishTurn_514e20(void* self, float angle);
}  // namespace nfs::frontend

namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str

namespace nfs::race {
void* NFS_THISCALL CopyTriple_5db5e0(void* self, void* out);
}  // namespace nfs::race

namespace nfs::frontend {
bool Matches_514da0(const void* object, const void* expected);
void SelectEntryByKey(void* self, const void* key, char alsoClear);
void SetField8c_514fb0(void* self, unsigned value);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A float literal of the original, named by the address it sits at. Reading it
// out of the image rather than writing the number keeps the two sides equal
// even where the constant is one the disassembler prints only as bits.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The original's `rep stos` written as itself. As a loop, or through
// __builtin_memset, GCC at -O3 turns the run into a call to memset, and the original makes
// no call there.
void FillDwordsZero(void* destination, unsigned count) {
    void* cursor = destination;
    unsigned remaining = count;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(remaining)
                     : "a"(0u)
                     : "memory");
}

// The key the two registry calls take is a hash, not a pointer; the parameter
// they are declared with is a pointer, so the cast is spelled once here.
const void* Key(unsigned hash) {
    return reinterpret_cast<const void*>(hash);
}

}  // namespace

// 0x00566980. Nothing happens while the byte at +0x10 is clear. Above the
// stored maximum the new value replaces it and restarts the 0x78 counter; a
// nought resets the maximum without touching the counter. Every other value is
// dropped. The compare is signed.
void NFS_THISCALL CostToState_SetCostToState(void* self, int value) {
    if (At<unsigned char>(self, 0x10) == 0) {
        return;
    }
    if (value > At<int>(self, 0xc)) {
        At<int>(self, 0xc) = value;
        At<int>(self, 0x14) = 0x78;
    } else if (value == 0) {
        At<int>(self, 0xc) = value;
    }
}

// 0x00566A40. The same counter restarted, this time on any change at all.
void NFS_THISCALL Reputation_SetReputationCareer(void* self, int value) {
    if (At<int>(self, 0x8) != value) {
        At<int>(self, 0x8) = value;
        At<int>(self, 0xc) = 0x78;
    }
}

// 0x00566A80. Three arguments through to 0x00661760, which takes seven; the
// four it is not given are noughts. The answer of the callee is left in eax and
// so is returned here.
unsigned Forward_566a80(void* first, void* second, void* third) {
    return ::nfs::CodeAt<unsigned(void*, void*, void*, unsigned, unsigned,
                               unsigned, unsigned)>(0x00661760u)(
        first, second, third, 0u, 0u, 0u, 0u);
}

// 0x00566AA0. The splitter at 0x00515520 fills two stack slots from the object
// at +0x04; only the first of the two comes back, as a float.
float NFS_THISCALL FirstOfPair_566aa0(void* self) {
    float first;
    float second;
    ::nfs::Named<void(void*, float*, float*)>(&::nfs::frontend::ElementExtent_515520)(At<void*>(self, 0x4),
                                                        &first, &second);
    (void)second;
    return first;
}

// 0x00566DD0. lea plus shl: (second + first * 2) * 2.
unsigned NFS_STDCALL Scale_566dd0(unsigned first, unsigned second) {
    return (second + first * 2u) * 2u;
}

// 0x00566EA0.
void NFS_THISCALL StoreAndFlag_566ea0(void* self, unsigned value) {
    At<unsigned>(self, 0x48) = value;
    At<unsigned char>(self, 0x46) = 1;
}

// 0x00566F00. The flag of the member at +0x0C, or nought when there is none.
unsigned char NFS_THISCALL FlagOfMember_566f00(void* self) {
    void* const member = At<void*>(self, 0xc);
    if (member == nullptr) {
        return 0;
    }
    return At<unsigned char>(member, 0x45);
}

// 0x00566F90. The word at +0xE8 copied down to +0xE4, with the pair of flags
// behind them set the way the original sets them: the first cleared, the second
// raised. The read comes first because the original reads first.
void NFS_THISCALL CopyAndFlag_566f90(void* self) {
    const unsigned value = At<unsigned>(self, 0xe8);
    At<unsigned char>(self, 0xed) = 0;
    At<unsigned char>(self, 0xee) = 1;
    At<unsigned>(self, 0xe4) = value;
}

// 0x00567480. neg/sbb/neg over the word at +0x02: one when the mask meets it.
int NFS_THISCALL TestMask_567480(void* self, unsigned mask) {
    return (At<unsigned short>(self, 0x2) & mask) != 0u ? 1 : 0;
}

// 0x00568180. The owner sits 0x20 bytes below `this` -- the original reaches it
// with a negative displacement, which is what a second base of the object looks
// like from the inside. The event is announced only if it is not already there.
// The single argument is not read.
void NFS_THISCALL GenericMessage_RequestGenericMessageZoomOut(void* self, unsigned) {
    void* const owner = At<void*>(self, -0x20);
    if (::nfs::CodeAt<bool(void*, unsigned, unsigned)>(0x00524a10u)(
            owner, 0xe0ba07ecu, 0xe1c034fcu)) {
        return;
    }
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, -0x20)), 0xe0ba07ecu, 0xe1c034fcu, 1u);
}

// 0x00568220.
unsigned NFS_THISCALL Bit1_568220(void* self) {
    return (At<unsigned>(self, 0xc) >> 1) & 1u;
}

// 0x00568250. Does the record the member at +0x18 points at carry the 0x30210
// tag in its first word?
unsigned char NFS_THISCALL TagIs_568250(void* self) {
    return At<unsigned>(At<void*>(self, 0x18), 0x0) == 0x00030210u ? 1 : 0;
}

// 0x005682C0.
unsigned char NFS_THISCALL WordSet_5682c0(void* self) {
    return At<unsigned short>(self, 0x26) != 0 ? 1 : 0;
}

// 0x005682D0. A byte widened into the word at +0x26.
void NFS_THISCALL StoreWord_5682d0(void* self, unsigned char value) {
    At<unsigned short>(self, 0x26) = value;
}

// 0x00568320.
void NFS_THISCALL RaceOverMessage_DismissRaceOverMessage(void* self) {
    // `self` is the part at +0x30 of the RaceOverMessage.
    auto* const message = reinterpret_cast<RaceOverMessage*>(
        static_cast<unsigned char*>(self) - 0x30);
    message->field_38 = 0;
    message->field_39 = 0;
}

// 0x00568330. Nothing is done without the receiver at +0x40. The width comes
// from one of three places: a constant of its own when the name at +0x10 is
// 'HUD_Drag.fng', a second one when the global at 0x006E8DF0 answers one, and
// 175.0 otherwise -- the last is the local slot the prologue's `push ecx`
// opened, not the argument, which is never read. What is published is the width
// less the fraction at +0x38 of it.
void NFS_THISCALL NitrousGauge_Update(void* self, unsigned) {
    auto* const gauge = static_cast<NitrousGauge*>(self);
    void* const receiver = gauge->field_40;
    if (receiver == nullptr) {
        return;
    }
    float width = 175.0f;
    if (::nfs::str::CompareNoCase(gauge->field_10,
                                  reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089FBDC))) ==
        0) {
        width = Constant(NFS_AT_INT(rdata_008A050C));
    } else if (::nfs::sim::SimulationWorld::UserMode() == 1u) {
        width = Constant(NFS_AT_INT(sharedDegreesPerHalfTurn));
    }
    const float value = gauge->field_38 * (-width) + width;
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    ::nfs::frontend::SetField8c_514fb0(gauge->field_40, bits);
}

// 0x005683A0. One of three keys is made current on the chain at +0x0C according
// to where the new value falls, and the value then replaces the one at +0x08.
// The first branch is `test ah,0x41` after `fcomp`, whose parity is even for
// `greater` and for `unordered` alike, so the first arm is taken exactly when
// the value is ordered and at most the constant. The second mask, 0x5, has
// even parity for greater, equal and unordered; the middle arm needs less.
// Unordered follows the second comparison and selects 0x77031C70.
// Making a key current is skipped when it is current already.
void NFS_THISCALL NitrousGauge_SetNos(void* self, float value) {
    // `self` is the part at +0x30 of the NitrousGauge.
    auto* const gauge = reinterpret_cast<NitrousGauge*>(
        static_cast<unsigned char*>(self) - 0x30);
    unsigned key;
    if (value <= Constant(NFS_AT_INT(sharedFloatZero))) {
        key = 0x001744b3u;
    } else if (value < gauge->field_38) {
        key = 0x03826a28u;
    } else {
        key = 0x77031c70u;
    }
    if (!::nfs::frontend::Matches_514da0(gauge->field_3c, Key(key))) {
        ::nfs::frontend::SelectEntryByKey(gauge->field_3c, Key(key), 1);
    }
    gauge->field_38 = value;
}

// 0x005687A0. A compare chain: two through nine answer '1' through '8', nought
// answers 'R' and everything else 'N'. Only al is written on the first eight
// arms, so the answer is a byte; the last arm builds a whole eax out of
// `sete` plus `lea`, and its low byte is 0x52 or 0x4E all the same.
char Map_5687a0(int value) {
    if (value >= 2 && value <= 9) {
        return static_cast<char>(0x31 + (value - 2));
    }
    return value == 0 ? static_cast<char>(0x52) : static_cast<char>(0x4e);
}

// 0x00568800. A stamp that has run its time is cleared and an event announced.
// The byte at +0x3C chooses the stamp; the live registry flag at +0x34
// chooses the active script. A stamp of zero or 0x7FFFFFFF is ignored.
// `test ah,0x1` after `fcomp` is C0 alone: set for less and unordered,
// so the work is done only when the elapsed time reaches the
// limit. The single argument is not read.
void NFS_THISCALL WrongWIndi_Update(void* self, unsigned) {
    const float scale = Constant(NFS_AT_INT(sharedQuarterMillisecond));
    const float limit = Constant(NFS_AT_INT(earlySharedFloatTwo));
    if (At<unsigned char>(self, 0x3c) != 0) {
        const int stamp = At<int>(self, 0x40);
        if (stamp == 0 || stamp == 0x7fffffff) {
            return;
        }
        const int elapsed = std::bit_cast<int>(
            static_cast<unsigned>(NFS_OBJ(publishedWorldClockTicks)) -
            static_cast<unsigned>(At<int>(self, 0x40)));
        if (!(static_cast<long double>(elapsed) * scale >= limit)) {
            return;
        }
        At<int>(self, 0x40) = 0;
        void* const registry = At<void*>(Global<void*>(NFS_AT_INT(bss_0091CF90)), 0x10);
        const unsigned key = At<unsigned char>(registry, 0x34) != 0
            ? 0x908e787eu : 0x47510b1eu;
        if (::nfs::frontend::Matches_514da0(At<void*>(self, 0x38), Key(key))) {
            return;
        }
        ::nfs::frontend::SelectEntryByKey(At<void*>(self, 0x38), Key(key), 1);
        return;
    }
    const int stamp = At<int>(self, 0x44);
    if (stamp == 0 || stamp == 0x7fffffff) {
        return;
    }
    const int elapsed = std::bit_cast<int>(
        static_cast<unsigned>(NFS_OBJ(publishedWorldClockTicks)) -
        static_cast<unsigned>(stamp));
    if (!(static_cast<long double>(elapsed) * scale >= limit)) {
        return;
    }
    void* const target = At<void*>(self, 0x38);
    At<int>(self, 0x44) = 0;
    if (::nfs::frontend::Matches_514da0(target, Key(0x0016a259u))) {
        return;
    }
    ::nfs::frontend::SelectEntryByKey(At<void*>(self, 0x38), Key(0x0016a259u), 1);
}

// 0x00568920. A change of the byte at +0x0C stamps the frame counter into one
// of the two words behind it and clears the other; which way round depends on
// whether the new byte is nought. Nothing is done when it is what it was.
void NFS_THISCALL WrongWIndi_SetWrongWay(void* self, unsigned char value) {
    if (At<unsigned char>(self, 0xc) == value) {
        return;
    }
    const int now = NFS_OBJ(publishedWorldClockTicks);
    if (value != 0) {
        At<int>(self, 0x10) = now;
        At<int>(self, 0x14) = 0;
    } else {
        At<int>(self, 0x14) = now;
        At<int>(self, 0x10) = 0;
    }
    At<unsigned char>(self, 0xc) = value;
}

// 0x00568AD0. Twenty bytes and a flag to nought, `this` back in eax.
void* NFS_THISCALL Construct_568ad0(void* self) {
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned char>(self, 0x14) = 0;
    return self;
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x00566980, nfs::frontend::CostToState_SetCostToState);
NFS_DIAGNOSTIC_CODE(0x00566980, nfs::frontend::CostToState_SetCostToState);
NFS_BIND_CODE(0x00566a40, nfs::frontend::Reputation_SetReputationCareer);
NFS_DIAGNOSTIC_CODE(0x00566a40, nfs::frontend::Reputation_SetReputationCareer);
NFS_BIND_CODE(0x00566a80, nfs::frontend::Forward_566a80);
NFS_DIAGNOSTIC_CODE(0x00566a80, nfs::frontend::Forward_566a80);
NFS_BIND_CODE(0x00566aa0, nfs::frontend::FirstOfPair_566aa0);
NFS_DIAGNOSTIC_CODE(0x00566aa0, nfs::frontend::FirstOfPair_566aa0);
NFS_BIND_CODE(0x00566dd0, nfs::frontend::Scale_566dd0);
NFS_DIAGNOSTIC_CODE(0x00566dd0, nfs::frontend::Scale_566dd0);
NFS_BIND_CODE(0x00566ea0, nfs::frontend::StoreAndFlag_566ea0);
NFS_DIAGNOSTIC_CODE(0x00566ea0, nfs::frontend::StoreAndFlag_566ea0);
NFS_BIND_CODE(0x00566f00, nfs::frontend::FlagOfMember_566f00);
NFS_DIAGNOSTIC_CODE(0x00566f00, nfs::frontend::FlagOfMember_566f00);
NFS_BIND_CODE(0x00566f90, nfs::frontend::CopyAndFlag_566f90);
NFS_DIAGNOSTIC_CODE(0x00566f90, nfs::frontend::CopyAndFlag_566f90);
NFS_BIND_CODE(0x00567480, nfs::frontend::TestMask_567480);
NFS_DIAGNOSTIC_CODE(0x00567480, nfs::frontend::TestMask_567480);
NFS_BIND_CODE(0x00568180, nfs::frontend::GenericMessage_RequestGenericMessageZoomOut);
NFS_DIAGNOSTIC_CODE(0x00568180, nfs::frontend::GenericMessage_RequestGenericMessageZoomOut);
NFS_BIND_CODE(0x00568220, nfs::frontend::Bit1_568220);
NFS_DIAGNOSTIC_CODE(0x00568220, nfs::frontend::Bit1_568220);
NFS_BIND_CODE(0x00568250, nfs::frontend::TagIs_568250);
NFS_DIAGNOSTIC_CODE(0x00568250, nfs::frontend::TagIs_568250);
NFS_BIND_CODE(0x005682c0, nfs::frontend::WordSet_5682c0);
NFS_DIAGNOSTIC_CODE(0x005682c0, nfs::frontend::WordSet_5682c0);
NFS_BIND_CODE(0x005682d0, nfs::frontend::StoreWord_5682d0);
NFS_DIAGNOSTIC_CODE(0x005682d0, nfs::frontend::StoreWord_5682d0);
NFS_BIND_CODE(0x00568320, nfs::frontend::RaceOverMessage_DismissRaceOverMessage);
NFS_DIAGNOSTIC_CODE(0x00568320, nfs::frontend::RaceOverMessage_DismissRaceOverMessage);
NFS_BIND_CODE(0x00568330, nfs::frontend::NitrousGauge_Update);
NFS_DIAGNOSTIC_CODE(0x00568330, nfs::frontend::NitrousGauge_Update);
NFS_BIND_CODE(0x005683a0, nfs::frontend::NitrousGauge_SetNos);
NFS_DIAGNOSTIC_CODE(0x005683a0, nfs::frontend::NitrousGauge_SetNos);
NFS_BIND_CODE(0x005687a0, nfs::frontend::Map_5687a0);
NFS_DIAGNOSTIC_CODE(0x005687a0, nfs::frontend::Map_5687a0);
NFS_BIND_CODE(0x00568800, nfs::frontend::WrongWIndi_Update);
NFS_DIAGNOSTIC_CODE(0x00568800, nfs::frontend::WrongWIndi_Update);
NFS_BIND_CODE(0x00568920, nfs::frontend::WrongWIndi_SetWrongWay);
NFS_DIAGNOSTIC_CODE(0x00568920, nfs::frontend::WrongWIndi_SetWrongWay);
NFS_BIND_CODE(0x00568ad0, nfs::frontend::Construct_568ad0);
NFS_DIAGNOSTIC_CODE(0x00568ad0, nfs::frontend::Construct_568ad0);
