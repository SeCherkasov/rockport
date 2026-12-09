#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "core/hook.h"
#include "game/frontend/widgets/leader_board.h"
#include "game/frontend/widgets/festring.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool Matches_514da0(const void*, const void*);
bool Matches_514df0(void*, const void*);
void SelectEntryByKey(void*, const void*, char);
void MarkSubtree(void*);
void* NFS_THISCALL FormatElapsedTime_6547a0(void*, void*, unsigned);
void* NFS_THISCALL StoreScaled_51a0a0(void*, float);
}
namespace nfs::memory { int Format_4647e0(char*, int, const char*, ...); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::sweep06 { unsigned NFS_THISCALL TailDelegate_404a70(void*); }

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef int SignedWord __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const float& Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
void* Session() { return *reinterpret_cast<Pointer volatile*>(::nfs::race::PublishedRaceStatus::Address()); }
void* SlotPointer(void* object, unsigned slot) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<void* NFS_THISCALL (*)(void*)>(At<Pointer>(table, slot))(object);
}
unsigned char SlotByte(void* object, unsigned slot) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<unsigned char NFS_THISCALL (*)(void*)>(At<Pointer>(table, slot))(object);
}
unsigned WidgetOffset(unsigned array, unsigned index) { return array + index * 4u; }
const char* Named(unsigned key) {
    using Find = const char* NFS_REGPARM3(unsigned, unsigned);
    const char* found = CodeAt<Find>(0x0056bb80u)(0, key);
    if (!found) found = CodeAt<Find>(0x0056bb80u)(0, 0x9bb9ccc3u);
    return found;
}
const char* NamedWithFallback(unsigned key) {
    using Lookup = const char*(unsigned);
    return CodeAt<Lookup>(0x0056bc60u)(key);
}
long double LoadFloat(const volatile float& value) {
    long double result;
    asm volatile("flds %1\n\tfstpt %0" : "=m"(result) : "m"(value) : "st", "memory");
    return result;
}
long double Multiply(long double value, const float& scale) {
    long double result;
    asm volatile("fldt %1\n\tfmuls %2\n\tfstpt %0" : "=m"(result)
                 : "m"(value), "m"(scale) : "st", "memory");
    return result;
}
double Narrow(long double value) {
    double result;
    asm volatile("fldt %1\n\tfstpl %0" : "=m"(result) : "m"(value) : "st", "memory");
    return result;
}
bool LessOrUnordered(const volatile float& left, const volatile float& right) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax" : "=a"(status)
                 : "m"(left), "m"(right) : "st", "memory");
    return (status & 0x100u) != 0;
}
double GapAmount(const volatile float& left, const volatile float& right, long double scale) {
    double result;
    const float& hundredth = Constant(NFS_AT(earlySharedFloat0p01));
    asm volatile("fldt %3\n\tflds %1\n\tfsubs %2\n\tfmuls %4\n\t"
                 "fmul %%st(1), %%st\n\tfstpl %0\n\tfstp %%st(0)"
                 : "=m"(result) : "m"(left), "m"(right), "m"(scale), "m"(hundredth)
                 : "st", "st(1)", "memory");
    return result;
}
long double ScaledTravel(const volatile int& travelled, const volatile float& scale) {
    long double result;
    asm volatile("fildl %1\n\tfmuls %2\n\tfstpt %0" : "=m"(result)
                 : "m"(travelled), "m"(scale) : "st", "memory");
    return result;
}
float Difference(const volatile float& left, const volatile float& right) {
    float result;
    asm volatile("flds %1\n\tfsubs %2\n\tfstps %0" : "=m"(result)
                 : "m"(left), "m"(right) : "st", "memory");
    return result;
}
}

void LeaderBoard::SelectArt(unsigned offset, unsigned key) {
    SelectEntryByKey(At<Pointer>(this, offset), Key(key), 1);
}
void LeaderBoard::SelectArtUnlessMatching(unsigned offset, unsigned key) {
    if (!Matches_514da0(At<Pointer>(this, offset), Key(key))) SelectArt(offset, key);
}
void LeaderBoard::AdvancePresentation() {
    const int countdown = static_cast<int>(At<Word>(this, 0x228) - 1u);
    At<SignedWord>(this, 0x228) = countdown;
    if (countdown > 0 || At<SignedWord>(this, 0x38) <= 0) return;
    bool flipped = false;
    unsigned index = 0;
    do {
        if (index >= 4) break;
        const unsigned offset = WidgetOffset(0x234, index);
        if (At<SignedWord>(this, 0x228) == 0) {
            SelectArt(offset, 0x033113acu);
        } else if (Matches_514da0(At<Pointer>(this, offset), Key(0x033113acu)) &&
                   !Matches_514df0(At<Pointer>(this, offset), Key(0x033113acu)) &&
                   !Matches_514da0(At<Pointer>(this, offset), Key(0x5079c8f8u))) {
            SelectArt(offset, 0x5079c8f8u);
            flipped = true;
        }
        ++index;
    } while (static_cast<int>(index) < At<SignedWord>(this, 0x38));
    if (flipped) {
        const unsigned char alternate = At<unsigned char>(this, 0x22c) == 0;
        At<Word>(this, 0x228) = 0x5a;
        At<unsigned char>(this, 0x22c) = alternate;
    }
}
void LeaderBoard::UpdateRacerCaption(unsigned index) {
    auto* const row = &RacerAt(index);
    const unsigned offset = WidgetOffset(0x234, index);
    if (At<unsigned char>(this, 0x22c) == 0) {
        FEString::Format(At<Pointer>(this, offset), Text(NFS_AT(singleStringFormat)), const_cast<char*>(row->name));
        const int number = At<SignedWord>(const_cast<RacerRow*>(row), 0x68);
        void* const label = At<Pointer>(this, WidgetOffset(0x244, index));
        FEString::Format(label, Text(NFS_AT(rdata_0089C2BC, 0x14)), number);
        return;
    }
    if (row->isBusted != 0) {
        const char* const message = Named(0x532b5186u);
        FEString::Format(At<Pointer>(this, offset), Text(NFS_AT(singleStringFormat)), message);
        return;
    }
    if (row->isKoed != 0) {
        const char* const message = Named(0x5d82dba2u);
        FEString::Format(At<Pointer>(this, offset), Text(NFS_AT(singleStringFormat)), message);
        return;
    }
    void* const race = At<Pointer>(Session(), 0x1968);
    if (race && static_cast<unsigned>(static_cast<const ::nfs::race::RaceParameters*>(race)->RaceType()) == 5u) {
        void* const registry = *reinterpret_cast<Pointer volatile*>(NFS_AT(bss_0091CF90));
        long double speed = LoadFloat(row->totalPoints);
        void* const options = At<Pointer>(registry, 0x10);
        unsigned units = 0x8569a25fu;
        if (At<unsigned char>(options, 0x3b) == 0) {
            speed = Multiply(speed, Constant(NFS_AT(sharedKilometresPerHourToMetresPerSecond)));
            units = 0x8569ab44u;
            speed = Multiply(speed, Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond)));
        }
        const char* const name = Named(units);
        void* const label = At<Pointer>(this, offset);
        const double amount = Narrow(speed);
        FEString::Format(label, Text(NFS_AT(rdata_0089D890)), amount, name);
        return;
    }
    const int centre = At<SignedWord>(this, 0x40);
    if (static_cast<int>(index) == centre) {
        FEString::Format(At<Pointer>(this, offset), Text(NFS_AT(rdata_008A15B4)));
        return;
    }
    void* const registry = *reinterpret_cast<Pointer volatile*>(NFS_AT(bss_0091CF90));
    void* const session = Session();
    void* const options = At<Pointer>(registry, 0x10);
    long double limit = LoadFloat(At<float>(session, 0x4484));
    unsigned units = 0xe2078322u;
    if (At<unsigned char>(options, 0x3b) == 0) {
        limit = Multiply(limit, Constant(NFS_AT(rdata_008A029C)));
        units = 0x2e8496b1u;
    }
    const volatile float& mine = row->progress;
    const volatile float& theirs = RacerAt(static_cast<unsigned>(centre)).progress;
    const bool behind = LessOrUnordered(mine, theirs);
    const char* const name = NamedWithFallback(units);
    // The row values are read again after the lookup; its callbacks may edit them.
    const double amount = behind ? GapAmount(theirs, mine, limit) : GapAmount(mine, theirs, limit);
    FEString::Format(At<Pointer>(this, offset),
                     Text(behind ? NFS_AT(rdata_008A159C) : NFS_AT(rdata_008A15A8)), amount, name);
}
void LeaderBoard::UpdateRacerCaptions() {
    if (At<SignedWord>(this, 0x38) <= 1) return;
    unsigned index = 0;
    do {
        if (index >= 4) break;
        UpdateRacerCaption(index);
        ++index;
    } while (static_cast<int>(index) < At<SignedWord>(this, 0x38));
}
void LeaderBoard::HideUnusedRacers() {
    const int count = At<SignedWord>(this, 0x38);
    const unsigned first = count <= 1 ? 0u : static_cast<unsigned>(count);
    for (unsigned index = first; index < 4; ++index) {
        MarkSubtree(At<Pointer>(this, WidgetOffset(0x234, index)));
        MarkSubtree(At<Pointer>(this, WidgetOffset(0x244, index)));
        MarkSubtree(At<Pointer>(this, WidgetOffset(0x254, index)));
        MarkSubtree(At<Pointer>(this, WidgetOffset(0x264, index)));
    }
}
void LeaderBoard::UpdateBackingArt() {
    for (unsigned index = 0; index < 4; ++index) {
        const unsigned key = static_cast<int>(index) == At<SignedWord>(this, 0x40) ? 0x249db7b7u : 0x001744b3u;
        SelectArtUnlessMatching(WidgetOffset(0x264, index), key);
    }
}
void LeaderBoard::Update(volatile unsigned& argument) {
    void* splitSubject = reinterpret_cast<void*>(argument);
    void* const status = SlotPointer(splitSubject, 0x14);
    if (At<unsigned char>(status, 5) != 0) {
        SelectArtUnlessMatching(0x230, 0x001744b3u);
        AdvancePresentation();
        UpdateRacerCaptions();
        HideUnusedRacers();
        UpdateBackingArt();
        // The active native path reloads its original incoming subject cell.
        splitSubject = reinterpret_cast<void*>(argument);
    } else {
        SelectArtUnlessMatching(0x230, 0x0016a259u);
    }
    if (At<unsigned char>(this, 0x44) != 0) {
        volatile unsigned splitArgument = reinterpret_cast<unsigned>(splitSubject);
        if (ShowSplitTime(splitArgument) != 0) At<unsigned char>(this, 0x44) = 0;
    }
}
unsigned char LeaderBoard::ShowSplitTime(volatile unsigned& argument) {
    void* const subject = reinterpret_cast<void*>(argument);
    if (At<unsigned char>(SlotPointer(subject, 0x14), 0x10) == 4) {
        At<unsigned char>(this, 0x44) = 0;
        return 0;
    }
    void* const owner = SlotPointer(subject, 0x20);
    if (!owner) return 0;
    void* const sink = stl::SortedFindValue8(At<Pointer>(owner, 4), CodeAddress(0x005650b0u));
    if (!sink || SlotByte(sink, 0xc) != 0) return 0;

    void* const session = Session();
    argument = 0;
    void* const race = At<Pointer>(session, 0x1968);
    int divisor = 50;
    if (race && static_cast<unsigned>(static_cast<const ::nfs::race::RaceParameters*>(race)->RaceType()) == 0u) {
        divisor = 25;
    } else if (sweep06::TailDelegate_404a70(Session()) == 4u) {
        divisor = 25;
    }
    const int lap = At<SignedWord>(this, 0x40);
    const unsigned scaleOffset = lap == 0 ? 0xd0u : static_cast<unsigned>(lap) * 0x78u + 0x58u;
    const int index = math::IntegerConversion::ToInt32(
        ScaledTravel(At<SignedWord>(this, 0x3c), At<float>(this, scaleOffset))) / divisor;
    const unsigned currentOffset = 0x5cu + static_cast<unsigned>(index) * 4u;
    const unsigned aheadOffset = lap == 0 ? 0xd4u + static_cast<unsigned>(index) * 4u :
        0x5cu + (static_cast<unsigned>(lap) * 0x1eu + static_cast<unsigned>(index)) * 4u;
    const float gap = Difference(At<float>(this, aheadOffset), At<float>(this, currentOffset));
    StoreScaled_51a0a0(const_cast<unsigned*>(&argument), gap);
    const unsigned elapsed = argument;
    argument = elapsed;

    char split[0x10];
    FormatElapsedTime_6547a0(const_cast<unsigned*>(&argument), split, 4);
    const bool leading = At<SignedWord>(this, 0x40) == 0;
    const char* const name = NamedWithFallback(0x7771a159u);
    char line[0x20];
    memory::Format_4647e0(line, 0x20, Text(leading ? NFS_AT(rdata_008A0D90) : NFS_AT(rdata_008A0D88)), name, split);
    void* const table = At<Pointer>(sink, 0);
    using Publish = void NFS_THISCALL(void*, char*, int, unsigned, int, int, int);
    reinterpret_cast<Publish*>(At<Pointer>(table, 4))(
        sink, line, 0, leading ? 0xa19bb14cu : 0x5230faf6u, 0, 0, 3);
    return 1;
}
}

namespace nfs::frontend {
namespace {
void __attribute__((noipa, force_align_arg_pointer)) UpdateBody(
    LeaderBoard* self, volatile unsigned* argument) { self->Update(*argument); }
unsigned char __attribute__((noipa, force_align_arg_pointer)) SplitBody(
    LeaderBoard* self, volatile unsigned* argument) { return self->ShowSplitTime(*argument); }
}
// Primary receiver; the active path rereads the original incoming subject cell.
void NFS_THISCALL __attribute__((naked, noipa)) LeaderBoard::UpdateStorage(LeaderBoard*, void*) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 1, -8\n\tleal 8(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 : : "i"(&UpdateBody) : "eax", "memory");
}
// The subject is read first; this same original S4 word later holds elapsed time.
unsigned char NFS_THISCALL __attribute__((naked, noipa)) LeaderBoard::ShowSplitTimeStorage(LeaderBoard*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&SplitBody) : "eax", "memory");
}
}
NFS_BIND_CODE(0x0058c160, nfs::frontend::LeaderBoard::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x0058c160, nfs::frontend::LeaderBoard::UpdateStorage);
NFS_BIND_CODE(0x0057ab10, nfs::frontend::LeaderBoard::ShowSplitTimeStorage);
NFS_DIAGNOSTIC_CODE(0x0057ab10, nfs::frontend::LeaderBoard::ShowSplitTimeStorage);
