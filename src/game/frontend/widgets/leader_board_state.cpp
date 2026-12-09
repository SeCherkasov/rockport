#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "game/frontend/widgets/leader_board.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* Copy(char*, const char*);
unsigned Hash(const char*);
}
namespace nfs::memory { int Format_4647e0(char*, int, const char*, ...); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::frontend {
void NFS_THISCALL DrainPooledList_59c930(void*);
unsigned NFS_REGPARM3 FindByHash(unsigned, unsigned);
void* NFS_THISCALL FormatElapsedTime_6547a0(void*, void*, unsigned);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef int SignedWord __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned RowOffset(unsigned index) { return 0x48u + index * 0x78u; }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const float& Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
void CopyFloat(volatile float& destination, const volatile float& value) {
    asm volatile("flds %1\n\tfstps %0" : "=m"(destination) : "m"(value) : "st", "memory");
}
unsigned short Compare(const volatile float& value, const float& limit) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax" : "=a"(status)
                 : "m"(value), "m"(limit) : "st", "memory");
    return status;
}
long double LoadCount(const volatile int& count) {
    long double result;
    asm volatile("fildl %1\n\tfstpt %0" : "=m"(result) : "m"(count) : "st", "memory");
    return result;
}
long double NewProgress(long double count, const volatile float& value) {
    long double result;
    asm volatile("fldt %1\n\tflds %2\n\tfmul %%st(1), %%st\n\tfstpt %0\n\tfstp %%st(0)"
                 : "=m"(result) : "m"(count), "m"(value) : "st", "st(1)", "memory");
    return result;
}
long double OldProgress(long double count, const volatile float& value) {
    long double result;
    asm volatile("fldt %1\n\tfmuls %2\n\tfstpt %0" : "=m"(result)
                 : "m"(count), "m"(value) : "st", "memory");
    return result;
}
bool EmptyMark(const volatile float& mark) {
    const float& zero = Constant(NFS_AT(sharedFloatZero));
    unsigned short status;
    asm volatile("flds %1\n\tflds %2\n\tfucompp\n\tfnstsw %%ax" : "=a"(status)
                 : "m"(zero), "m"(mark) : "st", "st(1)", "memory");
    return (status & 0x4400u) == 0x4000u;
}
long double LapTicks(const volatile float& seconds) {
    const float& scale = Constant(NFS_AT(sharedFloat4000));
    const float& half = Constant(NFS_AT(sharedGeneralHalf));
    long double result;
    asm volatile("flds %1\n\tfmuls %2\n\tfadds %3\n\tfstpt %0" : "=m"(result)
                 : "m"(seconds), "m"(scale), "m"(half) : "st", "memory");
    return result;
}
void* Source(void* object) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<void* NFS_THISCALL (*)(void*)>(At<Pointer>(table, 0x20))(object);
}
unsigned char Busy(void* object) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<unsigned char NFS_THISCALL (*)(void*)>(At<Pointer>(table, 0xc))(object);
}
}

void LeaderBoard::SetNumberOfRacers(unsigned value) { At<Word>(this, 0x38) = value; }
void LeaderBoard::SetNumberOfLaps(unsigned value) { At<Word>(this, 0x3c) = value; }
void LeaderBoard::SetPlayerIndex(unsigned value) { At<Word>(this, 0x40) = value; }
void LeaderBoard::SetRacerIsBusted(unsigned index, unsigned char value) {
    RacerAt(index).isBusted = value;
}
void LeaderBoard::SetRacerIsKoed(unsigned index, unsigned char value) {
    RacerAt(index).isKoed = value;
}
void LeaderBoard::SetRacerName(const volatile int& index, const char* const volatile& text) {
    const int heldIndex = index;
    if (heldIndex >= 4) return;
    const char* const heldText = text;
    str::Copy(const_cast<char*>(RacerAt(static_cast<unsigned>(heldIndex)).name), heldText);
}
void LeaderBoard::SetRacerNumber(const volatile int& index, const volatile unsigned& value) {
    const int heldIndex = index;
    if (heldIndex >= 4) return;
    const unsigned heldValue = value;
    RacerAt(static_cast<unsigned>(heldIndex)).numberBits = heldValue;
}
void LeaderBoard::SetRacerTotalPoints(const volatile int& index, const volatile float& value) {
    const int heldIndex = index;
    if (heldIndex >= 4) return;
    CopyFloat(RacerAt(static_cast<unsigned>(heldIndex)).totalPoints, value);
}
void LeaderBoard::SetRacerHasHeadset(const volatile int& index, const volatile unsigned char& value) {
    const int heldIndex = index;
    if (heldIndex >= 4) return;
    const unsigned char heldValue = value;
    RacerAt(static_cast<unsigned>(heldIndex)).hasHeadset = heldValue;
}
void LeaderBoard::SetRacerProgress(const volatile int& index, const volatile float& value,
                                  const volatile unsigned& bits) {
    const int heldIndex = index;
    if (heldIndex >= 4) return;
    const unsigned row = RowOffset(static_cast<unsigned>(heldIndex));
    if ((Compare(value, Constant(NFS_AT(sharedFloatZero))) & 0x4100u) == 0 &&
        (Compare(value, Constant(NFS_AT(earlySharedFloatHundred))) & 0x500u) == 0x100u) {
        // Native FILD count stays extended across the first conversion; the
        // previous progress is read only after that conversion has returned.
        const long double count = LoadCount(At<SignedWord>(this, 0x3c));
        const int wanted = math::IntegerConversion::ToInt32(NewProgress(count, value));
        const int current = math::IntegerConversion::ToInt32(OldProgress(count, At<float>(this, row + 0x10)));
        if (wanted > current) {
            void* const session = *reinterpret_cast<Pointer volatile*>(::nfs::race::PublishedRaceStatus::Address());
            void* const race = At<Pointer>(session, 0x1968);
            if (race) {
                const unsigned kind = static_cast<unsigned>(
                    static_cast<const ::nfs::race::RaceParameters*>(race)->RaceType());
                const int divisor = kind == 1u || kind == 3u ? 50 : kind == 0u || kind == 4u ? 25 : 0;
                if (divisor != 0 && wanted % divisor == 0) {
                    const unsigned mark = 0x5cu + (static_cast<unsigned>(heldIndex) * 0x1eu +
                                                  static_cast<unsigned>(wanted / divisor)) * 4u;
                    if (EmptyMark(At<float>(this, mark))) {
                        At<Word>(this, mark) = bits;
                        const int player = At<SignedWord>(this, 0x40);
                        if (heldIndex == (player != 0 ? player : 1)) At<unsigned char>(this, 0x44) = 1;
                    }
                }
            }
        }
    }
    // Original S8 is deliberately loaded again after all callbacks.
    CopyFloat(At<float>(this, row + 0x10), value);
}
void LeaderBoard::SetRacerLapsCompleted(const volatile int& index, const volatile int& lap,
                                       const volatile unsigned& value, const volatile unsigned& screen) {
    const int heldIndex = index;
    if (heldIndex >= 4) return;
    const int heldLap = lap;
    const unsigned row = RowOffset(static_cast<unsigned>(heldIndex));
    if (heldLap > 0 && heldLap < At<SignedWord>(this, 0x3c) &&
        heldLap > At<SignedWord>(this, row + 0x70) && heldIndex == At<SignedWord>(this, 0x40)) {
        volatile unsigned outgoingScreen = screen;
        ShowLapTime(outgoingScreen);
    }
    const unsigned heldValue = value;
    At<SignedWord>(this, row + 0x70) = heldLap;
    At<Word>(this, row + 0x64) = heldValue;
}
unsigned char LeaderBoard::ShowLapTime(volatile unsigned& argument) {
    void* const subject = reinterpret_cast<void*>(argument);
    void* const source = Source(subject);
    if (!source) return 0;
    void* const sink = stl::SortedFindValue8(At<Pointer>(source, 4), CodeAddress(0x005650b0u));
    if (!sink || Busy(sink) != 0) return 0;
    const int player = At<SignedWord>(this, 0x40);
    const int ticks = math::IntegerConversion::ToInt32(
        LapTicks(At<float>(this, RowOffset(static_cast<unsigned>(player)) + 0x64)));
    argument = static_cast<unsigned>(ticks);
    char split[0x10];
    FormatElapsedTime_6547a0(const_cast<unsigned*>(&argument), split, 4);
    unsigned wording = FindByHash(0, 0x7a6f9f0au);
    if (!wording) wording = FindByHash(0, 0x9bb9ccc3u);
    char sentence[0x20];
    memory::Format_4647e0(sentence, 0x20, Text(NFS_AT(twoLineTextFormat)), wording, split);
    void* const table = At<Pointer>(sink, 0);
    const unsigned icon = str::Hash(Text(NFS_AT(rdata_008A0D98)));
    using Publish = void NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned, unsigned, unsigned);
    reinterpret_cast<Publish*>(At<Pointer>(table, 4))(
        sink, sentence, 0, 0x8ab83edbu, icon, 0x609f6b15u, 3);
    return 1;
}

struct LeaderBoard::Destruction { LeaderBoard* self; volatile bool parentArmed; };
void LeaderBoard::UnwindDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.parentArmed) {
        work.parentArmed = false;
        DrainPooledList_59c930(work.self);
    }
}
void LeaderBoard::DestroyArt(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    LeaderBoard* const self = work.self;
    ObserverPrefix* const observer = &self->observer;
    auto* const observerFields = static_cast<volatile ObserverPrefix*>(observer);
    At<Word>(self, 0) = NFS_AT(rdata_008A234C, 0x30);
    observerFields->table = NFS_AT(rdata_008A234C);
    void* const registry = observerFields->registry;
    work.parentArmed = true;
    observerFields->table = NFS_AT(sharedUnitAndBaseInterface, 4);
    static_cast<sim::InterfaceRegistry*>(registry)->Remove(observer);
    At<Word>(self, 0) = NFS_AT(rdata_008A1E80);
    void* node = At<Pointer>(self, 8);
    void* const head = Offset(self, 8);
    work.parentArmed = false;
    while (node != head) {
        void* const next = At<Pointer>(node, 0);
        void* const previous = At<Pointer>(node, 4);
        At<Pointer>(previous, 0) = next;
        At<Pointer>(next, 4) = previous;
        memory::PooledListNodes::Release(node);
        node = At<Pointer>(head, 0);
    }
}
void LeaderBoard::Destroy() {
    Destruction work{this, false};
    platform::RunWithRuntimeCleanup(DestroyArt, UnwindDestruction, &work);
}
LeaderBoard* LeaderBoard::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
}

namespace nfs::frontend {
namespace {
LeaderBoard* Whole(LeaderBoard::ObserverPrefix* secondary) {
    return reinterpret_cast<LeaderBoard*>(reinterpret_cast<unsigned>(secondary) - 0x30u);
}
template<class T> const volatile T& Argument(const volatile unsigned* arguments, unsigned index) {
    return *reinterpret_cast<const volatile T*>(arguments + index);
}
}
void NFS_THISCALL LeaderBoard::SetNumberOfRacersStorage(ObserverPrefix* self, unsigned value) { Whole(self)->SetNumberOfRacers(value); }
void NFS_THISCALL LeaderBoard::SetNumberOfLapsStorage(ObserverPrefix* self, unsigned value) { Whole(self)->SetNumberOfLaps(value); }
void NFS_THISCALL LeaderBoard::SetPlayerIndexStorage(ObserverPrefix* self, unsigned value) { Whole(self)->SetPlayerIndex(value); }
namespace {
void __attribute__((noipa, force_align_arg_pointer)) BustedBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    const unsigned index = Argument<unsigned>(arguments, 0);
    const unsigned char value = Argument<unsigned char>(arguments, 1);
    self->SetRacerIsBusted(index, value);
}
void __attribute__((noipa, force_align_arg_pointer)) KoedBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    const unsigned index = Argument<unsigned>(arguments, 0);
    const unsigned char value = Argument<unsigned char>(arguments, 1);
    self->SetRacerIsKoed(index, value);
}
void __attribute__((noipa, force_align_arg_pointer)) NameBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    self->SetRacerName(Argument<int>(arguments, 0), Argument<const char*>(arguments, 1));
}
void __attribute__((noipa, force_align_arg_pointer)) NumberBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    self->SetRacerNumber(Argument<int>(arguments, 0), Argument<unsigned>(arguments, 1));
}
void __attribute__((noipa, force_align_arg_pointer)) PointsBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    self->SetRacerTotalPoints(Argument<int>(arguments, 0), Argument<float>(arguments, 1));
}
void __attribute__((noipa, force_align_arg_pointer)) HeadsetBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    self->SetRacerHasHeadset(Argument<int>(arguments, 0), Argument<unsigned char>(arguments, 1));
}
void __attribute__((noipa, force_align_arg_pointer)) ProgressBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    self->SetRacerProgress(Argument<int>(arguments, 0), Argument<float>(arguments, 1),
                           Argument<unsigned>(arguments, 2));
}
void __attribute__((noipa, force_align_arg_pointer)) LapsBody(
    LeaderBoard* self, const volatile unsigned* arguments) {
    self->SetRacerLapsCompleted(Argument<int>(arguments, 0), Argument<int>(arguments, 1),
                                Argument<unsigned>(arguments, 2), Argument<unsigned>(arguments, 3));
}
}
// Borrow the actual argument words without reading the conditional values,
// normalizing incoming bytes, or consuming the unused fourth progress word.
#define LEADER_RACER_ENTRY(Name, Operation, Bytes, ...) \
void NFS_THISCALL __attribute__((naked, noipa)) LeaderBoard::Operation(ObserverPrefix*, __VA_ARGS__) { \
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tleal -48(%%ecx), %%eax\n\t" \
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #Bytes \
                 : : "i"(&Name##Body) : "eax", "memory"); \
}
LEADER_RACER_ENTRY(Busted, SetRacerIsBustedStorage, 8, unsigned, unsigned)
LEADER_RACER_ENTRY(Koed, SetRacerIsKoedStorage, 8, unsigned, unsigned)
LEADER_RACER_ENTRY(Name, SetRacerNameStorage, 8, int, const char*)
LEADER_RACER_ENTRY(Number, SetRacerNumberStorage, 8, int, unsigned)
LEADER_RACER_ENTRY(Points, SetRacerTotalPointsStorage, 8, int, float)
LEADER_RACER_ENTRY(Headset, SetRacerHasHeadsetStorage, 8, int, unsigned)
LEADER_RACER_ENTRY(Progress, SetRacerProgressStorage, 16, int, float, unsigned, unsigned)
LEADER_RACER_ENTRY(Laps, SetRacerLapsCompletedStorage, 16, int, int, unsigned, void*)
#undef LEADER_RACER_ENTRY

namespace {
unsigned char __attribute__((noipa, force_align_arg_pointer))
LapTimeBody(LeaderBoard* self, volatile unsigned* argument) { return self->ShowLapTime(*argument); }
}
unsigned char NFS_THISCALL __attribute__((naked, noipa)) LeaderBoard::ShowLapTimeStorage(LeaderBoard*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&LapTimeBody) : "eax", "memory");
}
void NFS_THISCALL LeaderBoard::DestroyStorage(LeaderBoard* self) { self->Destroy(); }
namespace {
LeaderBoard* __attribute__((noipa, force_align_arg_pointer))
DeleteBody(LeaderBoard* self, const volatile unsigned* flags) { return self->Delete(*flags); }
}
LeaderBoard* NFS_THISCALL __attribute__((naked, noipa)) LeaderBoard::DeleteStorage(LeaderBoard*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DeleteBody) : "eax", "memory");
}
LeaderBoard* NFS_THISCALL __attribute__((naked, noipa)) LeaderBoard::DeleteObserverStorage(ObserverPrefix*, unsigned) {
    asm volatile("subl $48, %%ecx\n\tjmp %c0" : : "i"(&LeaderBoard::DeleteStorage) : "ecx", "memory");
}
}
NFS_BIND_CODE(0x0059f310, nfs::frontend::LeaderBoard::SetNumberOfRacersStorage);
NFS_DIAGNOSTIC_CODE(0x0059f310, nfs::frontend::LeaderBoard::SetNumberOfRacersStorage);
NFS_BIND_CODE(0x0059f320, nfs::frontend::LeaderBoard::SetNumberOfLapsStorage);
NFS_DIAGNOSTIC_CODE(0x0059f320, nfs::frontend::LeaderBoard::SetNumberOfLapsStorage);
NFS_BIND_CODE(0x0059f330, nfs::frontend::LeaderBoard::SetPlayerIndexStorage);
NFS_DIAGNOSTIC_CODE(0x0059f330, nfs::frontend::LeaderBoard::SetPlayerIndexStorage);
NFS_BIND_CODE(0x0059f340, nfs::frontend::LeaderBoard::SetRacerIsBustedStorage);
NFS_DIAGNOSTIC_CODE(0x0059f340, nfs::frontend::LeaderBoard::SetRacerIsBustedStorage);
NFS_BIND_CODE(0x0059f360, nfs::frontend::LeaderBoard::SetRacerIsKoedStorage);
NFS_DIAGNOSTIC_CODE(0x0059f360, nfs::frontend::LeaderBoard::SetRacerIsKoedStorage);
NFS_BIND_CODE(0x00568950, nfs::frontend::LeaderBoard::SetRacerNameStorage);
NFS_DIAGNOSTIC_CODE(0x00568950, nfs::frontend::LeaderBoard::SetRacerNameStorage);
NFS_BIND_CODE(0x00568980, nfs::frontend::LeaderBoard::SetRacerNumberStorage);
NFS_DIAGNOSTIC_CODE(0x00568980, nfs::frontend::LeaderBoard::SetRacerNumberStorage);
NFS_BIND_CODE(0x005689a0, nfs::frontend::LeaderBoard::SetRacerTotalPointsStorage);
NFS_DIAGNOSTIC_CODE(0x005689a0, nfs::frontend::LeaderBoard::SetRacerTotalPointsStorage);
NFS_BIND_CODE(0x00568ab0, nfs::frontend::LeaderBoard::SetRacerHasHeadsetStorage);
NFS_DIAGNOSTIC_CODE(0x00568ab0, nfs::frontend::LeaderBoard::SetRacerHasHeadsetStorage);
NFS_BIND_CODE(0x005689c0, nfs::frontend::LeaderBoard::SetRacerProgressStorage);
NFS_DIAGNOSTIC_CODE(0x005689c0, nfs::frontend::LeaderBoard::SetRacerProgressStorage);
NFS_BIND_CODE(0x0058c590, nfs::frontend::LeaderBoard::SetRacerLapsCompletedStorage);
NFS_DIAGNOSTIC_CODE(0x0058c590, nfs::frontend::LeaderBoard::SetRacerLapsCompletedStorage);
NFS_BIND_CODE(0x0057acc0, nfs::frontend::LeaderBoard::ShowLapTimeStorage);
NFS_DIAGNOSTIC_CODE(0x0057acc0, nfs::frontend::LeaderBoard::ShowLapTimeStorage);
NFS_BIND_CODE(0x0059f380, nfs::frontend::LeaderBoard::DeleteObserverStorage);
NFS_DIAGNOSTIC_CODE(0x0059f380, nfs::frontend::LeaderBoard::DeleteObserverStorage);
NFS_BIND_CODE(0x0059f390, nfs::frontend::LeaderBoard::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0059f390, nfs::frontend::LeaderBoard::DeleteStorage);
NFS_BIND_CODE(0x0059f3b0, nfs::frontend::LeaderBoard::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0059f3b0, nfs::frontend::LeaderBoard::DestroyStorage);
