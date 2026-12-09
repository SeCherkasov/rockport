#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager_asm.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/save/career_profile.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/career/unlock_records.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/race/database/race_database.h"
#include "platform/native_stack_guard.h"
#include "core/fill.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::protect {
struct W_5ac7d0;
struct W_5ac6f0;
template<class T> unsigned ApplyHooked(unsigned, unsigned);
}
namespace nfs::race {
void NFS_THISCALL LoadBestScores_5fb770(void*, const unsigned*, unsigned);
}

namespace nfs::save {
namespace {
template<class T> volatile T& Borrow(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
template<class T> volatile T& View(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }
unsigned long long Pair(unsigned eax, unsigned edx) {
    return static_cast<unsigned long long>(edx) << 32 | eax;
}

// The observed career prefix, not a claim about its enclosing allocation.
struct __attribute__((may_alias)) CareerFields {
    unsigned first;
    unsigned flags;
    unsigned char byte08;
    unsigned char unk09[3];
    unsigned unk0c;
    unsigned short unk10;
    unsigned char unk12[0x258];
    unsigned short unk26a;
    unsigned caseFile[4];
};
static_assert(offsetof(CareerFields, unk12) == 0x12);
static_assert(offsetof(CareerFields, unk26a) == 0x26a);
static_assert(offsetof(CareerFields, caseFile) == 0x26c);
static_assert(sizeof(CareerFields) == 0x27c);

// The count is the native local S-12c4; rows start at S-12c0. Refused
// rows remain untouched and can be read by the following score callback.
struct ScoreReadScratch {
    unsigned remaining;
    race::RaceScore rows[300];
};
static_assert(offsetof(ScoreReadScratch, rows) == 4);
static_assert(sizeof(ScoreReadScratch) == 0x12c4);

void CopyScore(unsigned destination, unsigned source) {
    View<unsigned>(destination) = View<unsigned>(source);
    View<unsigned>(destination + 4) = View<unsigned>(source + 4);
    View<unsigned>(destination + 8) = View<unsigned>(source + 8);
    View<unsigned>(destination + 12) = View<unsigned>(source + 12);
}

unsigned WriteFixedFields(frontend::CareerSettings* owner,
        unsigned cursor, unsigned end) {
    auto& fields = *reinterpret_cast<CareerFields*>(owner);
    if (cursor + 4u <= end) { View<unsigned>(cursor) = Borrow(fields.first); cursor += 4; }
    if (cursor + 1u <= end) { View<unsigned char>(cursor) = Borrow(fields.byte08); ++cursor; }
    if (cursor + 4u <= end) { View<unsigned>(cursor) = Borrow(fields.unk0c); cursor += 4; }
    if (cursor + 2u <= end) { View<unsigned short>(cursor) = Borrow(fields.unk10); cursor += 2; }
    if (cursor + 4u <= end) { View<unsigned>(cursor) = Borrow(fields.flags); cursor += 4; }
    if (cursor + 0x258u <= end) {
        CopyWords(Pointer(cursor), fields.unk12, 0x96); cursor += 0x258;
    }
    if (cursor + 2u <= end) { View<unsigned short>(cursor) = Borrow(fields.unk26a); cursor += 2; }
    if (cursor + 16u <= end) {
        View<unsigned>(cursor) = Borrow(fields.caseFile[0]);
        View<unsigned>(cursor + 4) = Borrow(fields.caseFile[1]);
        View<unsigned>(cursor + 8) = Borrow(fields.caseFile[2]);
        View<unsigned>(cursor + 12) = Borrow(fields.caseFile[3]);
        cursor += 16;
    }
    return cursor;
}

enum CareerField { First, Byte08, Word0c, Half10, Counters, Half26a, CaseFile };

// Protection steps run in the outer native frame, between these operations.
// Unlike the writer, each read advances by its full span on refusal.
__attribute__((used, noinline)) unsigned ReadField(frontend::CareerSettings* owner,
        unsigned cursor, unsigned end, CareerField which, unsigned flags) {
    auto& fields = *reinterpret_cast<CareerFields*>(owner);
    switch (which) {
    case First:
        if (cursor + 4u <= end) Borrow(fields.first) = View<unsigned>(cursor);
        return cursor + 4;
    case Byte08:
        if (cursor + 1u <= end) Borrow(fields.byte08) = View<unsigned char>(cursor);
        return cursor + 1;
    case Word0c:
        if (cursor + 4u <= end) Borrow(fields.unk0c) = View<unsigned>(cursor);
        return cursor + 4;
    case Half10:
        if (cursor + 2u <= end) Borrow(fields.unk10) = View<unsigned short>(cursor);
        return cursor + 2;
    case Counters:
        Borrow(fields.flags) = (Borrow(fields.flags) | flags) & 0xfffff7ffu;
        if (cursor + 0x258u <= end) CopyWords(fields.unk12, Pointer(cursor), 0x96);
        return cursor + 0x258;
    case Half26a:
        if (cursor + 2u <= end) Borrow(fields.unk26a) = View<unsigned short>(cursor);
        return cursor + 2;
    case CaseFile:
        if (cursor + 16u <= end) {
            Borrow(fields.caseFile[0]) = View<unsigned>(cursor);
            Borrow(fields.caseFile[1]) = View<unsigned>(cursor + 4);
            Borrow(fields.caseFile[2]) = View<unsigned>(cursor + 8);
            Borrow(fields.caseFile[3]) = View<unsigned>(cursor + 12);
        }
        return cursor + 16;
    }
    __builtin_unreachable();
}

__attribute__((used, noinline)) unsigned long long ReadFlagsBorrowed(
        volatile unsigned* arguments, unsigned cursor, unsigned end) {
    unsigned flags = arguments[0];
    if (cursor + 4u <= end) flags = View<unsigned>(cursor);
    return Pair(cursor + 4u, flags);
}

// 56D810: the reserved span is fixed when the database exists, including
// when no row fits. The event lookup precedes the per-row size check.
unsigned WriteScores(unsigned start, unsigned end) {
    const auto* const database = View<const race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    if (database == nullptr) return start;
    const unsigned recorded = Borrow(database->raceCount);
    unsigned count = static_cast<int>(recorded) < 300 ? recorded : 300u;
    unsigned cursor = start;
    if (cursor + 4u <= end) {
        View<unsigned>(cursor) = count;
        cursor += 4;
    }
    const auto* const sourceDatabase = View<const race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    unsigned source = Address(Borrow(sourceDatabase->scores));
    for (; count != 0; --count, source += sizeof(race::RaceScore)) {
        if (View<unsigned char>(NFS_AT(bss_009260B2)) != 0) {
            const unsigned event = View<unsigned>(source);
            if (event != 0 && (View<unsigned char>(source + 4) & 2u) != 0) {
                auto* const raceDatabase = View<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
                raceDatabase->FindByEventHash(event);
            }
        }
        const unsigned next = cursor + sizeof(race::RaceScore);
        if (next <= end) {
            CopyScore(cursor, source);
            cursor = next;
        }
    }
    return start + sizeof(ScoreReadScratch);
}

__attribute__((used, noinline)) void ReadScoresBorrowed(volatile unsigned* arguments,
        ScoreReadScratch* scratch, unsigned source, unsigned count) {
    Borrow(scratch->remaining) = count;
    unsigned slot = Address(scratch->rows);
    unsigned reach = source + 16;
    do {
        if (reach <= arguments[1]) CopyScore(slot, source);
        source += 16;
        reach += 16;
        if (View<unsigned char>(NFS_AT(bss_009260B2)) != 0) {
            const unsigned event = View<unsigned>(slot);
            if (event != 0 && (View<unsigned char>(slot + 4) & 2u) != 0) {
                auto* const database = View<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
                database->FindByEventHash(event);
            }
        }
        slot += 16;
        const unsigned remaining = Borrow(scratch->remaining) - 1u;
        Borrow(scratch->remaining) = remaining;
        if (remaining == 0) break;
    } while (true);
}

static_assert(sizeof(SavedCareerPair) == sizeof(frontend::CareerUnlockRow));

unsigned WritePairs(unsigned cursor, unsigned end) {
    unsigned source = Address(frontend::UnlockRows());
    for (unsigned left = frontend::kCareerUnlockCount; left != 0; --left) {
        const unsigned next = cursor + sizeof(SavedCareerPair);
        if (next <= end) {
            View<unsigned>(cursor) = View<unsigned>(source);
            View<unsigned>(cursor + 4) = View<unsigned>(source + 4);
            cursor = next;
        }
        source += sizeof(SavedCareerPair);
    }
    return cursor;
}

__attribute__((used, noinline)) unsigned ReadPairsBorrowed(volatile unsigned* arguments) {
    unsigned cursor = arguments[0];
    unsigned destination = Address(frontend::UnlockRows());
    for (unsigned left = frontend::kCareerUnlockCount; left != 0; --left) {
        if (cursor + sizeof(SavedCareerPair) <= arguments[1]) {
            View<unsigned>(destination) = View<unsigned>(cursor);
            View<unsigned>(destination + 4) = View<unsigned>(cursor + 4);
        }
        cursor += sizeof(SavedCareerPair);
        destination += sizeof(SavedCareerPair);
    }
    return cursor;
}
}  // namespace
}  // namespace nfs::save

namespace nfs::frontend {
// 57F7B0: the manager owns the first block; the tail is always emitted.
void* NFS_THISCALL CareerSettings::SaveProfile(void* buffer, void* limit) {
    constexpr unsigned kGameBlockSize = 0x4000;
    constexpr unsigned kTailWords = 0xbd;
    const unsigned end = save::Address(limit);
    if (auto* const manager = attrib::GameplayManager::Current()) {
        manager->SaveGameplayData(buffer, kGameBlockSize);
    } else {
        ZeroWordsBlock(buffer, kGameBlockSize / sizeof(unsigned));
    }
    unsigned cursor = save::WriteFixedFields(this, save::Address(buffer) + kGameBlockSize, end);
    cursor = save::WriteScores(cursor, end);
    cursor = save::WritePairs(cursor, end);
    CopyWords(save::Pointer(cursor), save::Pointer(::nfs::frontend::CareerMarkerRecordAddress()), kTailWords);
    return save::Pointer(cursor + kTailWords * sizeof(unsigned));
}
}  // namespace nfs::frontend

namespace nfs::save {
__attribute__((naked, noinline)) unsigned char* NFS_THISCALL CareerProfileTables::ReadScores(
        void*, unsigned char*, unsigned char*) {
    asm volatile(
        "movl $0x12c4,%%eax\n\tcall %c[probe]\n\tmovl %c[database],%%eax\n\ttestl %%eax,%%eax\n\tjnz 1f\n\t"
        "movl 0x12c8(%%esp),%%eax\n\taddl $0x12c4,%%esp\n\tret $8\n"
        "1:\n\tmovl 0x12c8(%%esp),%%ecx\n\tpushl %%ebx\n\tpushl %%esi\n\tmovl 0x12d4(%%esp),%%esi\n\t"
        "leal 4(%%ecx),%%eax\n\txorl %%edx,%%edx\n\tcmpl %%esi,%%eax\n\tpushl %%edi\n\tmovl %%eax,%%edi\n\tja 2f\n\t"
        "movl (%%ecx),%%edx\n\tcmpl $300,%%edx\n\tjl 2f\n\tmovl $300,%%edx\n"
        "2:\n\tmovl %%edx,%%ebx\n\ttestl %%ebx,%%ebx\n\tleal 16(%%esp),%%esi\n\tjz 3f\n\t"
        "pushl %%ebp\n\tleal 16(%%edi),%%ebp\n\tleal 0x12d8(%%esp),%%eax\n\tleal 16(%%esp),%%edx\n\t"
        "pushl %%ebx\n\tpushl %%edi\n\tpushl %%edx\n\tpushl %%eax\n\tcall %c[read]\n\taddl $16,%%esp\n\tpopl %%ebp\n"
        "3:\n\tpushl %%ebx\n\tleal 20(%%esp),%%ecx\n\tpushl %%ecx\n\tmovl %c[database],%%ecx\n\tcall %c[load]\n\t"
        "movl 0x12d4(%%esp),%%eax\n\tpopl %%edi\n\tpopl %%esi\n\taddl $0x12c4,%%eax\n\tpopl %%ebx\n\taddl $0x12c4,%%esp\n\tret $8"
        :: [probe] "i"(&platform::ProbeStackPages), [database] "i"(::nfs::race::PublishedRaceDatabase::Immediate()),
           [read] "i"(&save::ReadScoresBorrowed), [load] "i"(&race::LoadBestScores_5fb770) : "memory");
}

__attribute__((naked, noinline)) void* NFS_THISCALL CareerProfileTables::ReadPairs(void*, void*, void*) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tpushl %%ebx\n\tpushl %%ebp\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "leal 20(%%esp),%%eax\n\tpushl %%eax\n\tcall %c[read]\n\taddl $4,%%esp\n\t"
        "leal 8(%%eax),%%ecx\n\tmovl $%c[end],%%edx\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebp\n\tpopl %%ebx\n\tret $8"
        :: [read] "i"(&save::ReadPairsBorrowed),
           [end] "i"(frontend::careerUnlockRows + frontend::kCareerUnlockCount)
        : "memory");
}
}  // namespace nfs::save

namespace nfs::frontend {
// Protection calls retain their outgoing cells in this frame. In particular,
// steps 10/11 coexist, and the last pair is present during the tail copy.
__attribute__((naked, noinline)) unsigned char* NFS_THISCALL CareerSettings::LoadProfile(
        unsigned char*, unsigned char*) {
    asm volatile(
        "pushl %%ebx\n\tpushl %%ebp\n\tpushl %%esi\n\tpushl %%edi\n\tmovl %%ecx,%%ebp\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\t"
        "movl 28(%%esp),%%esi\n\taddl %%eax,%%esi\n\tmovl %c[manager],%%ecx\n\taddl $8,%%esp\n\t"
        "testl %%ecx,%%ecx\n\tjz 1f\n\tpushl $0x4000\n\tpushl %%esi\n\tcall %c[game]\n"
        "1:\n\tpushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\t"
        "movl 32(%%esp),%%ebx\n\tleal 0x4000(%%esi,%%eax),%%esi\n\taddl $8,%%esp\n\t"
        "pushl %%edi\n\tpushl $0\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%ebp\n\tcall %c[field]\n\taddl $20,%%esp\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $8,%%esp\n\taddl %%eax,%%esi\n\t"
        "pushl %%edi\n\tpushl $1\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%ebp\n\tcall %c[field]\n\taddl $20,%%esp\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $8,%%esp\n\taddl %%eax,%%esi\n\t"
        "pushl %%edi\n\tpushl $2\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%ebp\n\tcall %c[field]\n\taddl $20,%%esp\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $8,%%esp\n\taddl %%eax,%%esi\n\t"
        "pushl %%edi\n\tpushl $3\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%ebp\n\tcall %c[field]\n\taddl $20,%%esp\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $8,%%esp\n\taddl %%eax,%%esi\n\t"
        "leal 20(%%esp),%%eax\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%eax\n\tcall %c[flags]\n\taddl $12,%%esp\n\tmovl %%eax,%%esi\n\tmovl %%edx,%%edi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $8,%%esp\n\taddl %%eax,%%esi\n\t"
        "pushl %%edi\n\tpushl $4\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%ebp\n\tcall %c[field]\n\taddl $20,%%esp\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $8,%%esp\n\taddl %%eax,%%esi\n\t"
        "pushl %%edi\n\tpushl $5\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%ebp\n\tcall %c[field]\n\taddl $20,%%esp\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $8,%%esp\n\taddl %%eax,%%esi\n\t"
        "pushl %%edi\n\tpushl $6\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%ebp\n\tcall %c[field]\n\taddl $20,%%esp\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\tcall %c[step]\n\taddl $16,%%esp\n\tmovl %%eax,%%edi\n\t"
        "pushl %%ebx\n\tpushl %%esi\n\tmovl %%ebp,%%ecx\n\tcall %c[scores]\n\tmovl %%eax,%%esi\n\t"
        "pushl $0x6a02d7c6\n\tpushl $0x6a02d7c6\n\taddl %%edi,%%esi\n\tcall %c[step]\n\taddl $8,%%esp\n\tmovl %%eax,%%edi\n\t"
        "pushl %%ebx\n\tpushl %%esi\n\tmovl %%ebp,%%ecx\n\tcall %c[pairs]\n\tleal (%%eax,%%edi),%%ebx\n\t"
        "pushl $0x6a02d7c6\n\tmovl $0xbd,%%ecx\n\tmovl %%ebx,%%esi\n\tmovl $%c[tail],%%edi\n\t"
        "pushl $0x6a02d7c6\n\trep movsl\n\tcall %c[step]\n\t"
        "pushl $0xc80156ed\n\tpushl $0x6a02d7c6\n\tleal 0x2f4(%%ebx,%%eax),%%ebx\n\tcall %c[close]\n\t"
        "addl $16,%%esp\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebp\n\tmovl %%ebx,%%eax\n\tpopl %%ebx\n\tret $8"
        :: [step] "i"(&protect::ApplyHooked<protect::W_5ac7d0>),
           [close] "i"(&protect::ApplyHooked<protect::W_5ac6f0>),
           [manager] "i"(&::nfs::attrib::detail::currentGameplayManager), [game] "i"(&frontend::GManager_LoadGameplayData),
           [field] "i"(&save::ReadField), [flags] "i"(&save::ReadFlagsBorrowed),
           [scores] "i"(&save::CareerProfileTables::ReadScores), [pairs] "i"(&save::CareerProfileTables::ReadPairs),
           [tail] "i"(&frontend::careerMarkerRecordStorage)
        : "memory");
}
}  // namespace nfs::frontend
