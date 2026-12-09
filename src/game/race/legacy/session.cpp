#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_text_separators.h"
#include "game/world/legacy/debug_world_activity.h"
#include "game/runtime/flow/launch_flags.h"
#include "game/time/published_clock_ticks.h"
#include "game/world/spatial/spacenode.h"
#include "game/world/parameters/response_tuning.h"
#include "game/car/render/car_effect_marker_catalog.h"
#include "core/original_data/location.h"
#include "game/thread/system_mutex.h"
#include "game/frontend/online/onlineracer.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/race/racers/racerslot.h"
#include "game/race/startup.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Publish_7a1010();
void Pump_7a1740();
void SendRound_794160();
}  // namespace nfs::net
namespace nfs::time {
long double TickerDifference_45ce70(unsigned start, unsigned end);
}  // namespace nfs::time
namespace nfs::world {
}  // namespace nfs::world





// The 0x00734B90..0x007374A0 stretch: the four-slot player table, the race
// clock that hangs off it, and the small records built beside them.
//
// What holds this file together is one object. It carries four pointers at
// +0x08..+0x14, each to a participant whose own record has a name at +0x1156,
// a mode word at +0x1144 and two flag bytes at +0x1148/+0x1149; the same
// object keeps a wall clock at +0x20/+0x28/+0x2C and four scratch names of
// sixteen bytes each at +0x80. Everything here either walks those four slots,
// moves the clock, or fills a small record that the rest of the subsystem
// hands around. The clock arithmetic all goes through the tick counter at
// 0x0078B2C0, which is ours already and is called by name.
//
// Two functions in the range are called through OriginalAt elsewhere in the
// tree, so their bodies are written but their NFS_BIND_CODE lines are commented
// out -- the jump would send those calls back to us instead of the original.



namespace nfs::shape21 {
bool StateIsOneOfSix();
}  // namespace nfs::shape21

namespace nfs::str {
int Compare(const char* left, const char* right);
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str

namespace nfs::time {
unsigned NFS_THISCALL TicksSinceEpoch(void* /*self*/);
}  // namespace nfs::time

namespace nfs::net {
unsigned AnyPending_78eba0();
}  // namespace nfs::net

namespace nfs::race {

// 0x00735AD0 loads a DWORD from the fixed +0x08 slot table at index*4,
// without checking the index. The replacement returns zero outside the four
// slots and otherwise returns the same pointer bits in EAX.
unsigned NFS_THISCALL RacerSlotWordAt_735ad0(void* self, unsigned index) {
    return reinterpret_cast<::nfs::Address>(
        RacerSlotAtIndex(self, index));
}

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Ptr(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x007C4B80 is the CRT's _ftol -- truncation toward zero into edx:eax, of
// which the callers here keep only eax. A conversion to long long spells that
// rounding, which is why the call is written as the conversion it stands for.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}


// The four participant slots, as an index rather than four spellings.
void* SlotAt(void* self, unsigned index) {
    return RacerSlotAtIndex(self, index);
}

}  // namespace

// -- The four slots ------------------------------------------------------ --

// The slot whose record carries `name` at +0x1156, or none. The four are
// walked in order and the first match wins; an empty slot is skipped without
// the comparison, which is what keeps the null out of Compare.

// The first slot whose record has the byte at +0x1154 set, or none.

// How many of the four slots are taken.

// Move the first slot into `index`, remember it at +0x04 and stamp the index
// into the record's byte at +0x1148. At index zero the move is skipped and
// the first slot is the one remembered -- the original writes al there, which
// is the low byte of the index it was handed either way.

// Four scratch names of sixteen bytes each at +0x80, matched case-blind
// against the four slots: a hit stamps the name's own index into the record's
// byte at +0x1149. The whole block of names is cleared afterwards, and the
// inner walk does not stop at the first hit.

// The same sixteen words, filled from the caller's block instead, and the two
// flag bytes cleared behind them.

// -- Ready and pending --------------------------------------------------- --

// True while the counter at 0x009032A8 is at or below zero. Read signed.
bool Idle_735140() {
    return world::ResponseGraph().minimumCheatThreshold <= 0;
}

// The word at 0x009B0FA0's neighbour decides nothing here: the object at
// 0x0091CF90 carries a byte at +0x141, and either that or the flag at
// 0x00926064 opens the question, which our own byte at +0x105 then closes.

// A flag at +0x19, or a second opinion from 0x0078EBA0.
//
// 0x00735620 is reached through OriginalAt from src/game/file/legacy/resources.cpp.

// Two of a shape: ask 0x0078EBA0 and, if it answers yes, hand the work on.
// The originals end in a bare jmp, so the tail call carries whatever the far
// end leaves behind; neither caller reads it, so both are written as void.
//
// 0x007A1740 takes nothing and reads no register. 0x00794160 is fifteen bytes
// the analyzer has no function for -- `mov eax,ds:0x9B41FC; test; jle; jmp
// 0x00793BE0; ret` -- and it too takes nothing; it is called through the
// original's own address rather than named because it is not ours.
void RelayIfPending_735690() {
    if ((nfs::net::AnyPending_78eba0() & 0xff) != 0) {
        ::nfs::Named<void()>(&::nfs::net::Pump_7a1740)();
    }
}

void NFS_THISCALL RelayIfPending_7356a0(void* /*self*/) {
    if ((nfs::net::AnyPending_78eba0() & 0xff) != 0) {
        ::nfs::Named<void()>(&::nfs::net::SendRound_794160)();
    }
}

// Kind six with a stale enough stamp at +0x78 answers yes; every other kind
// answers "kind is zero".
//
// The middle is spelled the way the original spells it: four modes send the
// question on, anything else answers yes at once, and six -- re-read from
// memory, as the original re-reads it -- answers yes as well. What is left is
// the age of the stamp against three seconds, the tick at 0x00925AE8 scaled
// by the quarter-millisecond constant at 0x00890984.

// Kind five sets the byte at +0x118 and nothing else does.

// -- The clock ----------------------------------------------------------- --

// Ticks since the epoch less the mark at +0x20.

// The offset at +0x28 that puts the clock at `stamp` right now.

// And back the other way.

// Start the clock, unless it is running and the new limit is not shorter.
//
// The guard is the MSVC parity idiom: `fcomp; fnstsw; test ah,5; jp` jumps
// when C0 and C2 are both clear or both set, that is when the new limit is
// greater than or equal to the one at +0x40, and on an unordered pair too.
// The plain `<` below answers false on a NaN and takes the same exit.
//
// The three tick reads are three separate calls in the original and stay
// three here: the counter moves between them, and the second and third are
// what turn the mark at +0x20 into the drift at +0x28.

// What is left of the limit at +0x34 once the elapsed time since the mark at
// +0x30 is taken off it; two seconds flat while the clock is not running.
// 0x0045CE70 is the difference between two stamps, in whatever unit the
// millisecond constant at 0x00890D60 turns into seconds.

// A triangle wave over the hour: the tick counter, shifted by the seconds at
// +0x44 folded into an hour and by the mark at +0x20, is taken modulo an hour
// of milliseconds and scaled by 1/1800000 into [0,2); above one it is folded
// back down as 2 - x, which is why the two constants are 1.0 and 2.0.
//
// The fold in the original is a `fild` of an unsigned remainder: the signed
// load is repaired by adding 2^32 when the top bit is set, which is what the
// conversion below spells.

// The one-thousandth-of-a-quarter tick at 0x00925AE8, scaled. The load is
// signed -- `fild` of a dword.
long double ScaledTick_734f50() {
    return static_cast<long double>(
                                  NFS_OBJ(publishedWorldClockTicks)) *
                              Constant(NFS_AT_INT(sharedQuarterMillisecond));
}

// -- Two flags in a global ----------------------------------------------- --

// The flag at 0x00926110 goes up only while 0x00926064 is clear.
// Preserve the tested word as the result.
unsigned RaiseStartupFlagIfClear() {
    const unsigned state = NFS_OBJ(bss_00926064);
    if (state == 0) {
        NFS_OBJ(retailOnlineEnabled) = 1;
    }
    return state;
}

// Legacy entry ignores this and both stack words, retaining its ret 0x8 ABI.
unsigned NFS_THISCALL RaiseIfClear_735360(void* /*self*/, unsigned, unsigned) {
    return RaiseStartupFlagIfClear();
}

// The bit field at +0x3F8: test, and set or clear.
unsigned NFS_THISCALL TestBits_736e50(void* self, unsigned mask) {
    return (At<unsigned>(self, 0x3f8) & mask) != 0 ? 1u : 0u;
}

void NFS_THISCALL SetBits_736e70(void* self, unsigned mask, unsigned char on) {
    if (on != 0) {
        At<unsigned>(self, 0x3f8) |= mask;
    } else {
        At<unsigned>(self, 0x3f8) &= ~mask;
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using StateIsOneOfSixFn = decltype(::nfs::shape21::StateIsOneOfSix);

// The string "_EU" at 0x008B46D8 while 0x0064A020 answers yes, nothing
// otherwise. The original masks the address with the sign-extended answer
// rather than branching; the value it produces is the address or zero.
const char* RegionSuffix_734f70() {
    return ::nfs::Named<StateIsOneOfSixFn>(&::nfs::shape21::StateIsOneOfSix)()
               ? reinterpret_cast<const char*>(NFS_AT_INT(europeanRegionSuffix))
               : nullptr;
}

// The byte at 0x009B0904 goes up and the object comes back.
void* NFS_THISCALL MarkThenSelf_736390(void* self) {
    NFS_OBJ(debugWorldActivity, .active) = 1;
    return self;
}

// -- Records built beside the table -------------------------------------- --

// Three of a shape: a vtable, a byte and a word. 0x00736850 adds a fourth
// field of 0x00FFFFFF, which is the only thing that keeps it out of the
// template.
template <auto Vtable>
void* NFS_THISCALL ConstructTagged(void* self, unsigned char flag,
                                   unsigned value) {
    At<unsigned>(self, 0x00) = Vtable.Address();
    At<unsigned char>(self, 0x04) = flag;
    At<unsigned>(self, 0x08) = value;
    return self;
}

void* NFS_THISCALL ConstructMasked_736850(void* self, unsigned char flag,
                                          unsigned value) {
    At<unsigned>(self, 0x00) = NFS_AT_INT(rdata_008B480C);
    At<unsigned char>(self, 0x04) = flag;
    At<unsigned>(self, 0x08) = value;
    At<unsigned>(self, 0x0c) = 0xffffff;
    return self;
}

// Two strings with the empty one at 0x00890978 standing in for a null.
void NFS_THISCALL SetTwoStrings_736360(void* self, const char* first,
                                       const char* second) {
    At<const char*>(self, 0x2c) =
        first != nullptr ? first
                         : reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel));
    At<const char*>(self, 0x30) =
        second != nullptr ? second
                          : reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel));
}

// Keep the source at +0x10 and copy its three words at +0x40 out of it.
void* NFS_THISCALL BindTriple_737420(void* self, void* source) {
    At<void*>(self, 0x10) = source;
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x40);
    At<unsigned>(self, 0x08) = At<unsigned>(source, 0x44);
    At<unsigned>(self, 0x0c) = At<unsigned>(source, 0x48);
    return self;
}

// A halfword straight into the object.
void NFS_THISCALL StoreHalfword_736bf0(void* self, unsigned short value) {
    At<unsigned short>(self, 0x00) = value;
}

// The record at +0x30, or the one inline at +0x40 / +0x70 when there is none.
void* NFS_THISCALL SubRecordAt60_736a30(void* self) {
    void* const owner = At<void*>(self, 0x30);
    if (owner != nullptr) {
        return Ptr(owner, 0x60);
    }
    return Ptr(self, 0x40);
}

void* NFS_THISCALL SubRecordAt90_736a40(void* self) {
    void* const owner = At<void*>(self, 0x30);
    if (owner != nullptr) {
        return Ptr(owner, 0x90);
    }
    return Ptr(self, 0x70);
}

void* GetCarEffectMarkerHashes(unsigned index) {
    return const_cast<car::CarEffectMarkerRecord*>(car::CarEffectMarkerRecordAt(index));
}

bool GetNumCarEffectMarkerHashes(unsigned index, unsigned* out) {
    *out = 0;
    const unsigned char code = car::CarEffectMarkerRecordAt(index)->count;
    if (code == car::kUseFallbackCarEffectMarkers) {
        return false;
    }
    *out = code;
    return true;
}

// The eight names of a participant kind, through a jump table; anything above
// seven is "Error!".
const char* KindName_736eb0(unsigned kind) {
    switch (kind) {
        case 0:
            return reinterpret_cast<const char*>(NFS_AT_INT(playerClassToken));  // "Player"
        case 1:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B48A0));  // "RemotePlayer"
        case 2:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4898));  // "AIRacer"
        case 3:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4890));  // "AICop"
        case 4:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4884));  // "AITraffic"
        case 5:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B487C));  // "AIHeli"
        case 6:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4874));  // "NISCar"
        case 7:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B486C));  // "Invalid"
        default:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B4864));  // "Error!"
    }
}

// Fifty-one and nothing else.
bool IsFiftyOne_7374a0(unsigned value) {
    return value == 0x33;
}

// -- Calls out ----------------------------------------------------------- --

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// Sixteen bytes into +0x1156 -- the name field of a participant record.
void NFS_THISCALL CopyName_734f80(void* self, const void* source) {
    auto* const destination = static_cast<::nfs::frontend::OnlineRacer*>(self);
    const unsigned* const from = static_cast<const unsigned*>(source);
    destination->field_1156.words[0] = from[0];
    destination->field_1156.words[1] = from[1];
    destination->field_1156.words[2] = from[2];
    destination->field_1156.words[3] = from[3];
}

// The byte at +0x111 is set only when the count behind 0x0079F090 is above
// zero, and only when the caller asks for it. 0x0079F090 hands back the fixed
// block at 0x009B9D14 after a first-call fill; 0x0078C2A0 is the word at its
// +0x0C, ours already, and the comparison against zero is signed.

// The one-thirteenth threshold at 0x008B4748 decides whether the byte at
// +0x105 goes up and the counter at 0x009B36E0 with it; either way the stamp
// at 0x009B4584 is refreshed and the argument comes back untouched.
//
// The head is the same pair as 0x00735620: the flag at +0x19 or 0x0078EBA0.
// When neither answers, nothing at all is written -- not even the stamp.

// Kind three is reset: seven words, the byte at +0x105, the stamp pair, and
// then the same "ask 0x0078EBA0 and hand on" tail the two relays above have.

// The block at +0xF4 is rebuilt by 0x007477F0 before the record at +0xA0 is
// handed back. 0x007477F0 takes this in ecx and nothing on the stack.
void* NFS_THISCALL RefreshThenRecord_7369d0(void* self) {
    if (At<void*>(self, 0xf4) != nullptr) {
        ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(self));
    }
    return Ptr(self, 0xa0);
}

// The report emitted through 0x00789870, which ignores entry ECX and takes three
// words on the stack and answers a byte the caller keeps. The twelve bytes
// the original opens on its own stack are one record: the first word is what
// 0x00789870 writes back, the two behind it are the zero and the three it is
// handed. They have to stay contiguous, which is why they are one array and
// not three locals.
unsigned char NFS_THISCALL Report_734b90(void* self) {
    unsigned frame[3];
    frame[1] = 0;
    frame[2] = 3;

    return ::nfs::world::WCollisionMgr::HeightAtPoint(
        reinterpret_cast<const float*>(self), reinterpret_cast<float*>(frame), nullptr);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x00734b90, nfs::race::Report_734b90);
NFS_DIAGNOSTIC_CODE(0x00734b90, nfs::race::Report_734b90);
NFS_BIND_CODE(0x00734f50, nfs::race::ScaledTick_734f50);
NFS_DIAGNOSTIC_CODE(0x00734f50, nfs::race::ScaledTick_734f50);
NFS_BIND_CODE(0x00734f70, nfs::race::RegionSuffix_734f70);
NFS_DIAGNOSTIC_CODE(0x00734f70, nfs::race::RegionSuffix_734f70);
NFS_BIND_CODE(0x00734f80, nfs::race::CopyName_734f80);
NFS_DIAGNOSTIC_CODE(0x00734f80, nfs::race::CopyName_734f80);
NFS_BIND_CODE(0x00735140, nfs::race::Idle_735140);
NFS_DIAGNOSTIC_CODE(0x00735140, nfs::race::Idle_735140);
NFS_BIND_CODE(0x00735360, nfs::race::RaiseIfClear_735360);
NFS_DIAGNOSTIC_CODE(0x00735360, nfs::race::RaiseIfClear_735360);
NFS_BIND_CODE(0x00735690, nfs::race::RelayIfPending_735690);
NFS_DIAGNOSTIC_CODE(0x00735690, nfs::race::RelayIfPending_735690);
NFS_BIND_CODE(0x007356a0, nfs::race::RelayIfPending_7356a0);
NFS_DIAGNOSTIC_CODE(0x007356a0, nfs::race::RelayIfPending_7356a0);
NFS_BIND_CODE(0x00736360, nfs::race::SetTwoStrings_736360);
NFS_DIAGNOSTIC_CODE(0x00736360, nfs::race::SetTwoStrings_736360);
NFS_BIND_CODE(0x00736390, nfs::race::MarkThenSelf_736390);
NFS_DIAGNOSTIC_CODE(0x00736390, nfs::race::MarkThenSelf_736390);
NFS_BIND_CODE(0x007365d0, nfs::race::ConstructTagged<NFS_COPY_LOCATION(rdata_008B47C0)>);
NFS_DIAGNOSTIC_CODE(0x007365d0, nfs::race::ConstructTagged<NFS_COPY_LOCATION(rdata_008B47C0)>);
NFS_BIND_CODE(0x00736710, nfs::race::ConstructTagged<NFS_COPY_LOCATION(rdata_008B47C0, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x00736710, nfs::race::ConstructTagged<NFS_COPY_LOCATION(rdata_008B47C0, 0x18)>);
NFS_BIND_CODE(0x00736850, nfs::race::ConstructMasked_736850);
NFS_DIAGNOSTIC_CODE(0x00736850, nfs::race::ConstructMasked_736850);
NFS_BIND_CODE(0x007369d0, nfs::race::RefreshThenRecord_7369d0);
NFS_DIAGNOSTIC_CODE(0x007369d0, nfs::race::RefreshThenRecord_7369d0);
NFS_BIND_CODE(0x00735ad0, nfs::race::RacerSlotWordAt_735ad0);
NFS_DIAGNOSTIC_CODE(0x00735ad0, nfs::race::RacerSlotWordAt_735ad0);
NFS_BIND_CODE(0x00736a30, nfs::race::SubRecordAt60_736a30);
NFS_DIAGNOSTIC_CODE(0x00736a30, nfs::race::SubRecordAt60_736a30);
NFS_BIND_CODE(0x00736a40, nfs::race::SubRecordAt90_736a40);
NFS_DIAGNOSTIC_CODE(0x00736a40, nfs::race::SubRecordAt90_736a40);
NFS_BIND_CODE(0x00736bf0, nfs::race::StoreHalfword_736bf0);
NFS_DIAGNOSTIC_CODE(0x00736bf0, nfs::race::StoreHalfword_736bf0);
NFS_BIND_CODE(0x00736e50, nfs::race::TestBits_736e50);
NFS_DIAGNOSTIC_CODE(0x00736e50, nfs::race::TestBits_736e50);
NFS_BIND_CODE(0x00736e70, nfs::race::SetBits_736e70);
NFS_DIAGNOSTIC_CODE(0x00736e70, nfs::race::SetBits_736e70);
NFS_BIND_CODE(0x00736eb0, nfs::race::KindName_736eb0);
NFS_DIAGNOSTIC_CODE(0x00736eb0, nfs::race::KindName_736eb0);
NFS_BIND_CODE(0x00736f20, nfs::race::GetNumCarEffectMarkerHashes);
NFS_DIAGNOSTIC_CODE(0x00736f20, nfs::race::GetNumCarEffectMarkerHashes);
NFS_BIND_CODE(0x00736f50, nfs::race::GetCarEffectMarkerHashes);
NFS_DIAGNOSTIC_CODE(0x00736f50, nfs::race::GetCarEffectMarkerHashes);
NFS_BIND_CODE(0x00737420, nfs::race::BindTriple_737420);
NFS_DIAGNOSTIC_CODE(0x00737420, nfs::race::BindTriple_737420);
NFS_BIND_CODE(0x007374a0, nfs::race::IsFiftyOne_7374a0);
NFS_DIAGNOSTIC_CODE(0x007374a0, nfs::race::IsFiftyOne_7374a0);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x0045cb90, nfs::race::StoreHalfword_736bf0);
NFS_DIAGNOSTIC_CODE(0x0045cb90, nfs::race::StoreHalfword_736bf0);
