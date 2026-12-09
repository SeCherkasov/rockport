#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/screens/career_event_result_screen.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::attrib {
float NFS_THISCALL GMilestone_GetBounty(const void*);
unsigned NFS_THISCALL GMilestone_GetLocalizationTag(const void*);
}
namespace nfs::race { float NFS_THISCALL GetValue_5ee220(void*); }
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
void NFS_THISCALL Finish_56a5e0(void*);
void NFS_THISCALL PublishScoreDelta_57d750(void*, int, unsigned, float, const char*);
void NFS_THISCALL cFrontendDatabase_SetMilestoneDescriptionString(
    void*, char*, unsigned, float, float, unsigned);
unsigned NFS_REGPARM3 FindByHash(unsigned, unsigned);
bool VersionMatches_56dc00();

namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* p, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(p) + offset);
}
void Write(void* p, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(p) + offset) = value;
}
__attribute__((always_inline)) inline volatile unsigned& Cell(volatile unsigned* originalStack, int offset) {
    return *reinterpret_cast<volatile unsigned*>(
        reinterpret_cast<unsigned>(originalStack) + static_cast<unsigned>(offset));
}
__attribute__((always_inline)) inline unsigned Address(volatile unsigned* originalStack, int offset) {
    return reinterpret_cast<unsigned>(&Cell(originalStack, offset));
}
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
void* Database() { return Pointer(Read(Pointer(NFS_AT(bss_0091CF90)))); }

// A native scalar CALL is followed by exactly its own FSTP32 publication.
// Both providers retain their accepted float declarations; no C++ float copy
// crosses this raw packet boundary.
void CaptureMilestoneScalar(void*, unsigned, volatile unsigned*)
    __attribute__((naked, noipa));
void CaptureMilestoneScalar(void*, unsigned, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12\n\tmov 16(%%ebp),%%ebx\n\t"
        "and $-16,%%esp\n\tmov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\t"
        "call *%%eax\n\tfstps (%%ebx)\n\tmov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
}

void CaptureBestResult(void*, unsigned, volatile unsigned*) __attribute__((naked, noipa));
void CaptureBestResult(void*, unsigned, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12\n\tmov 16(%%ebp),%%ebx\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\tpush 12(%%ebp)\n\t"
        "mov 8(%%ebp),%%ecx\n\tcall " NFS_ASM_CODE(6216800) "\n\tfstps (%%ebx)\n\t"
        "mov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
}

// The five description words include two already-rounded, opaque float words.
void Describe(void*, volatile unsigned*) __attribute__((naked, noipa));
void Describe(void*, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 12(%%ebp),%%eax\n\tpush 16(%%eax)\n\tpush 12(%%eax)\n\t"
        "push 8(%%eax)\n\tpush 4(%%eax)\n\tpush (%%eax)\n\tmov 8(%%ebp),%%ecx\n\t"
        "call %P[describe]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [describe] "i"(&cFrontendDatabase_SetMilestoneDescriptionString)
        : "eax", "ecx", "edx", "cc", "memory");
}
void FormatLine(volatile unsigned*) __attribute__((naked, noipa));
void FormatLine(volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%eax\n\tpush 16(%%eax)\n\tpush 12(%%eax)\n\t"
        "push 8(%%eax)\n\tpush 4(%%eax)\n\tpush (%%eax)\n\t"
        "call " NFS_ASM_CODE(4605920) "\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
}
void PublishTicker(CareerEventResultScreen*, volatile unsigned*) __attribute__((naked, noipa));
void PublishTicker(CareerEventResultScreen*, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 12(%%ebp),%%eax\n\tpush 12(%%eax)\n\tpush 8(%%eax)\n\t"
        "push 4(%%eax)\n\tpush (%%eax)\n\tmov 8(%%ebp),%%ecx\n\t"
        "call %P[publish]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [publish] "i"(&PublishScoreDelta_57d750)
        : "eax", "ecx", "edx", "cc", "memory");
}
} // namespace

// The private result selects only the conditional saved-register restore.
// The sole gameplay caller discards native AL and the remaining EAX residue.
unsigned CareerEventResultScreen::AdvanceMilestoneTickerIncoming(
    CareerEventResultScreen* self, volatile unsigned* stack, unsigned savedEsi, unsigned savedEdi) {
    const unsigned index = Read(self, offsetof(CareerEventResultScreen, tickerIndex)) + 1u;
    Cell(stack, -0x68) = savedEsi;
    Write(self, offsetof(CareerEventResultScreen, tickerIndex), index);
    void* milestone = nullptr;
    if (std::bit_cast<int>(index) < 0x20)
        milestone = Pointer(Read(Pointer(NFS_ADDR(CurrentPursuitData().milestones) + index * 4u)));
    if (milestone == nullptr) {
        Finish_56a5e0(self);
        return 0;
    }
    const unsigned limit = Read(milestone, 0xc);
    Cell(stack, -0x6c) = savedEdi;
    const unsigned name = Read(milestone);
    Cell(stack, -0x70) = 0;
    Cell(stack, -0x74) = limit;
    CaptureMilestoneScalar(milestone, reinterpret_cast<unsigned>(&race::GetValue_5ee220),
        &Cell(stack, -0x78));
    Cell(stack, -0x7c) = name;
    Cell(stack, -0x80) = Address(stack, -0x60);
    void* const database = Database();
    Describe(database, &Cell(stack, -0x80));

    const unsigned tag = attrib::GMilestone_GetLocalizationTag(milestone);
    Cell(stack, -0x70) = tag;
    Cell(stack, -0x74) = NFS_AT(rdata_008A10F4);
    const unsigned key = str::HashFormatted(
        reinterpret_cast<const char*>(Cell(stack, -0x74)), Cell(stack, -0x70));
    unsigned title = FindByHash(0, key);
    if (title == 0) title = FindByHash(0, 0x9bb9ccc3u);
    Cell(stack, -0x70) = Address(stack, -0x60);
    Cell(stack, -0x74) = title;
    Cell(stack, -0x78) = NFS_AT(namedValueFormat);
    Cell(stack, -0x7c) = 0x40;
    Cell(stack, -0x80) = Address(stack, -0x40);
    FormatLine(&Cell(stack, -0x80));

    const unsigned owner = Read(milestone);
    Cell(stack, -0x70) = Address(stack, -0x40);
    CaptureMilestoneScalar(milestone, reinterpret_cast<unsigned>(&attrib::GMilestone_GetBounty),
        &Cell(stack, -0x74));
    Cell(stack, -0x78) = owner;
    Cell(stack, -0x7c) = 1;
    PublishTicker(self, &Cell(stack, -0x7c));
    return 1;
}

unsigned CareerEventResultScreen::AdvancePursuitTickerIncoming(
    CareerEventResultScreen* self, volatile unsigned* stack, unsigned savedEbx) {
    const unsigned index = Read(self, offsetof(CareerEventResultScreen, tickerIndex)) + 1u;
    Write(self, offsetof(CareerEventResultScreen, tickerIndex), index);
    race::RaceParameters* parameters = nullptr;
    if (std::bit_cast<int>(index) < 1) {
        void* const session = Pointer(Read(Pointer(::nfs::race::PublishedRaceStatus::Address())));
        if (session != nullptr)
            parameters = static_cast<race::RaceParameters*>(Pointer(Read(session, 0x1968)));
    }
    if (parameters == nullptr || parameters->ReadFlag(0x2b1f54f6u, 7u) == 0) {
        Finish_56a5e0(self);
        return 0;
    }
    (void)Database(); // Native loads ECX before the accepted receiver-free query.
    if (VersionMatches_56dc00()) {
        Finish_56a5e0(self);
        return 0;
    }
    Cell(stack, -0x74) = savedEbx;
    void* const manager = ::nfs::attrib::GameplayManager::Current();
    const unsigned bestKey = parameters->NameHash();
    Cell(stack, -0x78) = bestKey;
    CaptureBestResult(manager, Cell(stack, -0x78), &Cell(stack, -0x64));
    const long double value = parameters->RecordScalar();
    asm volatile("fstps %0" : "=m"(Cell(stack, -0x68)) : "t"(value) : "st");
    const unsigned valueBits = Cell(stack, -0x68);
    const unsigned bestBits = Cell(stack, -0x64);
    Cell(stack, -0x78) = 0;
    Cell(stack, -0x7c) = valueBits;
    Cell(stack, -0x80) = bestBits;
    const unsigned name = parameters->NameHash();
    void* const database = Database();
    Cell(stack, -0x84) = name;
    Cell(stack, -0x88) = Address(stack, -0x60);
    Describe(database, &Cell(stack, -0x88));

    Cell(stack, -0x78) = Address(stack, -0x60);
    const int record = parameters->RecordInteger();
    void* const titleDatabase = Database();
    Cell(stack, -0x7c) = std::bit_cast<unsigned>(record);
    using HashFn = unsigned NFS_THISCALL(void*, int);
    const unsigned hash = CodeAt<HashFn>(0x0057fdc0u)(
        titleDatabase, std::bit_cast<int>(static_cast<unsigned>(Cell(stack, -0x7c))));
    Cell(stack, -0x7c) = hash;
    const char* const title = CodeAt<const char*(unsigned)>(0x0056bc60u)(Cell(stack, -0x7c));
    Cell(stack, -0x7c) = reinterpret_cast<unsigned>(title);
    Cell(stack, -0x80) = NFS_AT(namedValueFormat);
    Cell(stack, -0x84) = 0x40;
    Cell(stack, -0x88) = Address(stack, -0x40);
    FormatLine(&Cell(stack, -0x88));

    Cell(stack, -0x78) = Address(stack, -0x40);
    const int amount = parameters->PackedInteger();
    Cell(stack, -0x64) = std::bit_cast<unsigned>(amount);
    asm volatile("fildl %1\n\tfstps %0"
        : "=m"(Cell(stack, -0x7c)) : "m"(Cell(stack, -0x64)) : "st");
    const unsigned owner = parameters->NameHash();
    Cell(stack, -0x80) = owner;
    Cell(stack, -0x84) = 1;
    PublishTicker(self, &Cell(stack, -0x84));
    return 1;
}

void CareerEventResultScreen::AdvanceMilestoneTicker() { AdvanceMilestoneTickerEntry(this); }
void CareerEventResultScreen::AdvancePursuitTicker() { AdvancePursuitTickerEntry(this); }

void NFS_THISCALL CareerEventResultScreen::AdvanceMilestoneTickerEntry(CareerEventResultScreen*) {
    // Keep E-60/E-40 buffers and native saved/outgoing cells above the private
    // EBP at E-94. ESI is published by Incoming after the first index read.
    asm volatile(
        "sub $0x60,%%esp\n\t.cfi_def_cfa_offset 100\n\tpush %%ebx\n\t"
        ".cfi_def_cfa_offset 104\n\t.cfi_offset 3,-104\n\tmov %%ecx,%%ebx\n\t"
        "sub $0x2c,%%esp\n\t.cfi_def_cfa_offset 148\n\tpush %%ebp\n\t"
        ".cfi_def_cfa_offset 152\n\t.cfi_offset 5,-152\n\tmov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tpush %%edi\n\tpush %%esi\n\t"
        "lea 0x94(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ebx\n\tcall %P[body]\n\t"
        "test %%eax,%%eax\n\tjz 1f\n\tmov 0x28(%%ebp),%%edi\n\t1:\n\t"
        "mov 0x2c(%%ebp),%%esi\n\tmov 0x30(%%ebp),%%ebx\n\t.cfi_restore 3\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,148\n\t"
        "add $0x90,%%esp\n\t.cfi_def_cfa_offset 4\n\tret\n\t"
        : : [body] "i"(&CareerEventResultScreen::AdvanceMilestoneTickerIncoming) : "memory");
}
void NFS_THISCALL CareerEventResultScreen::AdvancePursuitTickerEntry(CareerEventResultScreen*) {
    asm volatile(
        "sub $0x68,%%esp\n\t.cfi_def_cfa_offset 108\n\tpush %%esi\n\t"
        ".cfi_def_cfa_offset 112\n\t.cfi_offset 6,-112\n\tpush %%edi\n\t"
        ".cfi_def_cfa_offset 116\n\t.cfi_offset 7,-116\n\tmov %%ecx,%%edi\n\t"
        "sub $0x20,%%esp\n\t.cfi_def_cfa_offset 148\n\tpush %%ebp\n\t"
        ".cfi_def_cfa_offset 152\n\t.cfi_offset 5,-152\n\tmov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\tpush %%ebx\n\t"
        "lea 0x94(%%ebp),%%eax\n\tpush %%eax\n\tpush %%edi\n\tcall %P[body]\n\t"
        "test %%eax,%%eax\n\tjz 1f\n\tmov 0x20(%%ebp),%%ebx\n\t1:\n\t"
        "mov 0x24(%%ebp),%%edi\n\t.cfi_restore 7\n\tmov 0x28(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,148\n\t"
        "add $0x90,%%esp\n\t.cfi_def_cfa_offset 4\n\tret\n\t"
        : : [body] "i"(&CareerEventResultScreen::AdvancePursuitTickerIncoming) : "memory");
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x005a28e0, nfs::frontend::CareerEventResultScreen::AdvanceMilestoneTickerEntry);
NFS_DIAGNOSTIC_CODE(0x005a28e0, nfs::frontend::CareerEventResultScreen::AdvanceMilestoneTickerEntry);
NFS_BIND_CODE(0x005a29b0, nfs::frontend::CareerEventResultScreen::AdvancePursuitTickerEntry);
NFS_DIAGNOSTIC_CODE(0x005a29b0, nfs::frontend::CareerEventResultScreen::AdvancePursuitTickerEntry);
