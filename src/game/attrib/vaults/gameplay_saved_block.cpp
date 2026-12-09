#include "game/race/status/race_publication.h"
#include "game/race/objects/gameplay_object.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_milestone_state.h"
#include "game/attrib/vaults/gameplay_records.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/race/database/race_database.h"
#include "game/hash/md5.h"
#include "core/fill.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::race { void NFS_THISCALL Advance_5e1970(void*); }
namespace nfs::file { void NFS_THISCALL PublishNamedRecord_5f6ba0(void*, int); }
namespace nfs::stl {
void NFS_THISCALL AppendRange_5f50c0(void*, unsigned char*, unsigned);
}
namespace nfs::attrib {
unsigned NFS_THISCALL PackRecordWords_5e35d0(const void*, unsigned char*);
void NFS_THISCALL HandleRelease(CollectionHandle*);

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
unsigned char* Bytes(unsigned address) { return reinterpret_cast<unsigned char*>(address); }
unsigned Align(unsigned cursor) { return (cursor + 15u) & ~15u; }
unsigned long long Pair(unsigned eax, unsigned edx) {
    return static_cast<unsigned long long>(edx) << 32 | eax;
}
using StateNode = stl::TreeNode<stl::Node18::Value>;

// Only the selector and link in this runtime prefix are observed here.
struct __attribute__((may_alias)) SavedObjectPrefix {
    unsigned char unk_00[0x18];
    unsigned short selector;
    unsigned char unk_1a[0xa];
    void* next;
};
struct __attribute__((may_alias)) SavedWordLink {
    SavedWordLink* next;
    unsigned unk_04;
    unsigned value;
};
struct SavedObjectCursor { void* node; unsigned mask; };

// Borrow the native locals at S-a8 and S-c8. Their MD5 member is S-98 in
// both frames. Providers receive these actual cells, including the iterator
// and first handle located by the native unwind actions.
struct SavedPackScratch {
    SavedObjectCursor objects;
    unsigned originalBuffer;
    StateNode* iterator;
    hash::Md5 digest;
};
struct SavedLoadScratch {
    unsigned stateIndex;
    unsigned stateSpan;
    CollectionHandle secondary;
    CollectionHandle primary;
    hash::Md5 digest;
};
static_assert(offsetof(SavedPackScratch, digest) == 0x10);
static_assert(offsetof(SavedLoadScratch, primary) == 0x1c);
static_assert(offsetof(SavedLoadScratch, digest) == 0x30);
static_assert(sizeof(SavedPackScratch) == 0x9c);
static_assert(sizeof(SavedLoadScratch) == 0xbc);

__attribute__((used, noinline)) void InitializeDigest(hash::Md5* storage) {
    volatile hash::Md5& digest = *storage;
    digest.unknown_00 = NFS_AT(rdata_008A071C);
    digest.length = 0;
    digest.state[0] = 0x67452301u;
    digest.state[1] = 0xefcdab89u;
    digest.state[2] = 0x98badcfeu;
    digest.state[3] = 0x10325476u;
    digest.finished = 0;
}

// Preserve the initial step's native EAX on the no-node refusal path.
__attribute__((naked, noinline)) unsigned NFS_THISCALL AdvanceSavedObjects(void*) {
    asm volatile("jmp %c0" :: "i"(&race::Advance_5e1970) : "memory");
}

unsigned PrepareSavedObjects(SavedPackScratch& scratch, void* node) {
    Borrow(scratch.objects.mask) = ~0u;
    Borrow(scratch.objects.node) = node;
    unsigned residue = 0;
    unsigned mask = ~0u;
    if (node != nullptr) {
        if (View<SavedObjectPrefix>(Address(node)).selector == 0) {
            // The ordinary signature discards EAX; a short-length refusal
            // retains its high bytes when this initial step finds no node.
            residue = AdvanceSavedObjects(&scratch.objects);
            mask = Borrow(scratch.objects.mask);
            node = Borrow(scratch.objects.node);
        }
        while (node != nullptr) {
            file::PublishNamedRecord_5f6ba0(node, 0);
            node = View<SavedObjectPrefix>(Address(node)).next;
            void* const head = race::GameplayObjectRegistry::ActivityHead();
            residue = Address(head);
            while (node != head &&
                   (mask & View<SavedObjectPrefix>(Address(node)).selector) == 0) {
                node = View<SavedObjectPrefix>(Address(node)).next;
            }
            if (node == head) break;
        }
    }
    return residue;
}

unsigned long long WriteStateRecords(GameplayManager& manager,
        volatile GameplaySavedHeader& header, volatile unsigned* arguments,
        SavedPackScratch& scratch, unsigned base, unsigned length) {
    header.magic = 0x656d6147u;
    header.version = 8;
    header.states = Borrow(manager.tree_12c.size);
    StateNode* const head = Borrow(manager.tree_12c.head);
    StateNode* node = Borrow(head->left);
    unsigned cursor = base + sizeof(GameplaySavedHeader);
    arguments[0] = cursor;
    Borrow(scratch.iterator) = node;
    if (node != head) {
        // The object cursor's node cell becomes the borrowed capacity boundary.
        Borrow(scratch.objects.node) = Bytes(Borrow(scratch.originalBuffer) + length);
        do {
            const unsigned record = Borrow(node->value.rest[0]);
            const unsigned span = (View<GameplaySavedState>(record).size + 0x17u) & ~15u;
            const unsigned next = cursor + span;
            if (next > Address(Borrow(scratch.objects.node)))
                return Pair(record & 0xffffff00u, next);
            CopyBlock(Bytes(arguments[0]), Bytes(record), span);
            arguments[0] = next;
            reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(reinterpret_cast<void**>(&scratch.iterator))->Next(
                ::nfs::containers::OrderedTreeNilByte::Byte15);
            StateNode* const sentinel = Borrow(manager.tree_12c.head);
            node = Borrow(scratch.iterator);
            cursor = arguments[0];
            if (node == sentinel) break;
        } while (true);
    }
    return Pair(1, cursor);
}

unsigned WriteGameplaySections(GameplayManager& manager,
        volatile GameplaySavedHeader& header, unsigned cursor) {
    cursor = Align(cursor);
    const unsigned timers = manager.SaveTimers(reinterpret_cast<race::SavedEventTimer*>(cursor));
    header.timers = timers;
    cursor = Align(cursor + timers * 0x20u);
    const unsigned milestones = manager.SaveMilestoneInfo(
        reinterpret_cast<SavedMilestoneState*>(cursor));
    header.milestoneInfo = milestones;

    const unsigned firstBytes = Borrow(manager.field_a4) * 20u;
    cursor = Align(cursor + milestones * 0x10u);
    unsigned char* const first = Borrow(manager.field_a8);
    CopyBlock(Bytes(cursor), first, firstBytes);
    const unsigned firstCount = Borrow(manager.field_a4);
    header.milestones = firstCount;

    unsigned char* const second = Borrow(manager.field_b0);
    cursor = Align(cursor + firstCount * 20u);
    const unsigned secondBytes = Borrow(manager.field_ac) * 20u;
    CopyBlock(Bytes(cursor), second, secondBytes);
    const unsigned secondCount = Borrow(manager.field_ac);
    header.speedTraps = secondCount;
    cursor = Align(cursor + secondCount * 20u);
    header.counterBits = 0x200;
    CopyWords(Bytes(cursor), manager.counters, 16);
    void* const database = View<void*>(::nfs::race::PublishedRaceDatabase::Address());
    cursor = Align(cursor + 0x40u);
    const unsigned bins = PackRecordWords_5e35d0(database, Bytes(cursor));
    header.binBytes = bins;
    return Align(cursor + bins);
}

unsigned WriteGameplaySelections(GameplayManager& manager,
        volatile GameplaySavedHeader& header, volatile unsigned* arguments,
        unsigned cursor) {
    const unsigned words = Address(Borrow(manager.field_2ac));
    auto* const list = static_cast<SavedWordLink*>(Borrow(manager.field_2a8));
    SavedWordLink* node = Borrow(list->next);
    for (unsigned index = 0; static_cast<int>(index) < static_cast<int>(words); index += 2) {
        const unsigned value = Borrow(node->value);
        View<unsigned>(cursor + index * 4u) = value;
        node = Borrow(node->next);
    }
    const unsigned length = arguments[1];
    header.words = words;
    cursor = Align(cursor + words * 4u);
    auto* selected = ::nfs::attrib::GameplayManager::Current();
    const unsigned primary = Borrow(selected->field_108);
    View<unsigned>(cursor) = primary;
    selected = ::nfs::attrib::GameplayManager::Current();
    const unsigned secondary = Borrow(selected->field_10c);
    cursor = Align(cursor + 4u);
    View<unsigned>(cursor) = secondary;
    return length;
}

unsigned RestoreStateRecords(GameplayManager& manager,
        volatile GameplaySavedHeader& header, volatile unsigned* arguments,
        SavedLoadScratch& scratch) {
    unsigned count = header.states;
    Borrow(scratch.stateIndex) = 0;
    if (count == 0) return arguments[0];
    unsigned cursor;
    do {
        cursor = arguments[0];
        volatile GameplaySavedState& record = View<GameplaySavedState>(cursor);
        const unsigned size = record.size;
        const unsigned key = record.key;
        const unsigned span = (size + 0x17u) & ~15u;
        Borrow(scratch.stateSpan) = span;
        void* const placed = manager.AllocateStateBlock(key, size, true);
        unsigned step = span;
        if (placed != nullptr) {
            const unsigned copied = record.size;
            CopyBlock(placed, Bytes(cursor + sizeof(GameplaySavedState)), copied);
            cursor = arguments[0];
            step = Borrow(scratch.stateSpan);
        }
        const unsigned index = Borrow(scratch.stateIndex) + 1u;
        count = header.states;
        cursor += step;
        arguments[0] = cursor;
        Borrow(scratch.stateIndex) = index;
        if (index >= count) break;
    } while (true);
    return cursor;
}

unsigned RestoreGameplaySections(GameplayManager& manager,
        volatile GameplaySavedHeader& header, volatile unsigned* arguments, unsigned cursor) {
    const unsigned timers = header.timers;
    cursor = Align(cursor);
    manager.LoadTimers(reinterpret_cast<const race::SavedEventTimer*>(cursor), timers);
    const unsigned timerCount = header.timers;
    const unsigned milestoneInfo = header.milestoneInfo;
    cursor = Align(cursor + timerCount * 0x20u);
    manager.LoadMilestoneInfo(reinterpret_cast<const SavedMilestoneState*>(cursor), milestoneInfo);
    const unsigned infoCount = header.milestoneInfo;
    const unsigned milestones = header.milestones;
    cursor = Align(cursor + infoCount * 0x10u);
    GameplayManager::LoadMilestones(&manager,
        reinterpret_cast<const MilestoneRecord*>(cursor), milestones);
    const unsigned milestoneCount = header.milestones;
    const unsigned speedTraps = header.speedTraps;
    cursor = Align(cursor + milestoneCount * 20u);
    GameplayManager::LoadSpeedTraps(&manager,
        reinterpret_cast<const SpeedTrapRecord*>(cursor), speedTraps);
    const unsigned trapCount = header.speedTraps;
    const unsigned bits = header.counterBits;
    cursor = Align(cursor + trapCount * 20u);
    const unsigned bytes = (bits + 7u) >> 3;
    arguments[0] = cursor;
    CopyBlock(manager.counters, Bytes(cursor), bytes);
    const unsigned afterCounters = arguments[0] + bytes + 15u;
    auto* const database = View<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    cursor = afterCounters & ~15u;
    const unsigned taken = static_cast<unsigned>(database->LoadBinProgress(Bytes(cursor)));
    const unsigned words = header.words;
    cursor = Align(cursor + taken);
    stl::AppendRange_5f50c0(&manager, Bytes(cursor), words);
    return Align(cursor + header.words * 4u);
}

void RestoreGameplaySelections(SavedLoadScratch& scratch,
        volatile int* state, unsigned cursor) {
    const unsigned primary = View<unsigned>(cursor);
    const unsigned secondaryAt = Align(cursor + 4u);
    CollectionHandle::BindGameplay(&scratch.primary, primary);
    Collection* const first = Borrow(scratch.primary.collection);
    *reinterpret_cast<volatile unsigned char*>(state) = 1;
    if (first != nullptr) {
        auto* const manager = ::nfs::attrib::GameplayManager::Current();
        Borrow(manager->field_108) = primary;
    }
    const unsigned secondary = View<unsigned>(secondaryAt);
    CollectionHandle::BindGameplay(&scratch.secondary, secondary);
    if (Borrow(scratch.secondary.collection) != nullptr) {
        auto* const manager = ::nfs::attrib::GameplayManager::Current();
        Borrow(manager->field_10c) = secondary;
    }
    HandleRelease(&scratch.secondary);
    // The native front changes state to0 and releases the first handle last,
    // passing that callback's full EAX/EDX back to the caller (with AL=1).
}

__attribute__((naked, used, noinline)) void UnwindSavedDigest() {
    asm volatile("leal -152(%%ebp),%%ecx\n\tjmp %c0"
        :: "i"(&hash::Md5ResetDispatch) : "memory");
}
__attribute__((naked, used, noinline)) void UnwindSavedSelection() {
    asm volatile("leal -172(%%ebp),%%ecx\n\tjmp %c0"
        :: "i"(&HandleRelease) : "memory");
}
constexpr platform::NativeCleanupStep kPackSteps[] = {{-1, &UnwindSavedDigest}};
constexpr platform::NativeCleanupStep kLoadSteps[] = {
    {-1, &UnwindSavedDigest}, {0, &UnwindSavedSelection},
};
constexpr platform::NativeCleanupPlan kPackPlan{kPackSteps};
constexpr platform::NativeCleanupPlan kLoadPlan{kLoadSteps};
}  // namespace

struct GameplaySavedBlock {
    __attribute__((used, noinline)) static unsigned long long Prepare(
            GameplayManager* manager, volatile unsigned* arguments,
            SavedPackScratch* scratch, unsigned base, unsigned earlyLength) {
        FillBlock(Bytes(base), 0, earlyLength);
        // Native loads the list head before publishing its original-buffer
        // local. That local can then be changed by the actual output image.
        void* const head = race::GameplayObjectRegistry::ActivityHead();
        Borrow(scratch->originalBuffer) = base;
        const unsigned residue = PrepareSavedObjects(*scratch, head);
        const unsigned length = arguments[1];
        if (length < sizeof(GameplaySavedHeader)) return Pair(residue & 0xffffff00u, length);
        volatile GameplaySavedHeader& header = View<GameplaySavedHeader>(base);
        const unsigned long long records = WriteStateRecords(*manager, header, arguments,
                                                              *scratch, base, length);
        if ((static_cast<unsigned>(records) & 0xffu) == 0) return records;
        unsigned cursor = static_cast<unsigned>(records >> 32);
        cursor = WriteGameplaySections(*manager, header, cursor);
        const unsigned lateLength = WriteGameplaySelections(*manager, header, arguments, cursor);
        const unsigned hashBytes = Borrow(scratch->originalBuffer) - (base + 0x10u) + lateLength;
        InitializeDigest(&scratch->digest);
        return Pair(1, hashBytes);
    }
    __attribute__((used, noinline)) static void Restore(
            GameplayManager* manager, volatile unsigned* arguments,
            SavedLoadScratch* scratch, unsigned base, volatile int* state) {
        manager->Reset();
        volatile GameplaySavedHeader& header = View<GameplaySavedHeader>(base);
        unsigned cursor = RestoreStateRecords(*manager, header, arguments, *scratch);
        cursor = RestoreGameplaySections(*manager, header, arguments, cursor);
        RestoreGameplaySelections(*scratch, state, cursor);
    }
};

__attribute__((naked, noinline)) unsigned NFS_THISCALL GameplayManager::SaveGameplayData(
        void*, unsigned) {
    asm volatile("jmp %c0" :: "i"(&frontend::PackGameBlock_5f7410) : "memory");
}
__attribute__((naked, noinline)) unsigned NFS_THISCALL GameplayManager::LoadGameplayData(
        void*, unsigned) {
    asm volatile("jmp %c0" :: "i"(&frontend::GManager_LoadGameplayData) : "memory");
}
}  // namespace nfs::attrib

namespace nfs::frontend {
// Fixed native frames retain actual incoming cells, scratch overlap and EH.
// The C++ stages own the format and callbacks; these tails retain registers
// from the final digest/release without another compiler-generated call.
__attribute__((naked, noinline)) unsigned NFS_THISCALL PackGameBlock_5f7410(
        void*, void*, unsigned) {
    asm volatile("pushl $-1\n\tpushl %1\n\t"
        "movl %%fs:0,%%eax\n\tpushl %%eax\n\tmovl %%esp,%%fs:0\n\t"
        "subl $156,%%esp\n\tpushl %%ebx\n\tpushl %%ebp\n\tmovl %%ecx,%%ebp\n\t"
        "movl 184(%%esp),%%ecx\n\tmovl %%ecx,%%edx\n\tpushl %%esi\n\t"
        "movl 184(%%esp),%%esi\n\tpushl %%edi\n\tmovl %%esi,%%ebx\n\t"
        "leal 188(%%esp),%%eax\n\tleal 16(%%esp),%%ecx\n\t"
        "pushl %%edx\n\tpushl %%esi\n\tpushl %%ecx\n\tpushl %%eax\n\tpushl %%ebp\n\t"
        "call %c0\n\tleal 20(%%esp),%%esp\n\ttestb %%al,%%al\n\tjz 1f\n\t"
        "pushl %%edx\n\tleal 16(%%ebx),%%ecx\n\tpushl %%ecx\n\t"
        "leal 40(%%esp),%%ecx\n\tmovl $0,188(%%esp)\n\tcall %c2\n\t"
        "leal 32(%%esp),%%ecx\n\tcall %c3\n\t"
        "movb 120(%%esp),%%al\n\tnegb %%al\n\tsbbl %%eax,%%eax\n\tandl $16,%%eax\n\t"
        "movl %%eax,16(%%esp)\n\tleal 32(%%esp),%%ecx\n\tcall %c3\n\t"
        "movl %%eax,%%esi\n\tmovl 16(%%esp),%%eax\n\tmovl %%eax,%%ecx\n\t"
        "movl %%ebx,%%edi\n\tshrl $2,%%ecx\n\trep movsl\n\tmovb $1,%%al\n1:\n\t"
        "movl 172(%%esp),%%ecx\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebp\n\tpopl %%ebx\n\t"
        "movl %%ecx,%%fs:0\n\taddl $168,%%esp\n\tret $8"
        :: "i"(&attrib::GameplaySavedBlock::Prepare),
           "i"(&platform::NativeCleanupHandler<attrib::kPackPlan>), "i"(&hash::Md5Update),
           "i"(&hash::Md5Digest) : "memory");
}

__attribute__((naked, noinline)) unsigned NFS_THISCALL GManager_LoadGameplayData(
        void*, void*, unsigned) {
    asm volatile("movl %%fs:0,%%eax\n\tmovl 8(%%esp),%%edx\n\t"
        "pushl $-1\n\tpushl %1\n\tpushl %%eax\n\tmovl %%esp,%%fs:0\n\t"
        "subl $188,%%esp\n\tcmpl $128,%%edx\n\tpushl %%ebp\n\tmovl %%ecx,%%ebp\n\tjae 1f\n\t"
        "xorb %%al,%%al\n\tpopl %%ebp\n\tmovl 188(%%esp),%%ecx\n\t"
        "movl %%ecx,%%fs:0\n\taddl $200,%%esp\n\tret $8\n1:\n\t"
        "movl 208(%%esp),%%ecx\n\tpushl %%ebx\n\tmovl %%ecx,%%eax\n\tmovl %%ecx,%%ebx\n\t"
        "addl $128,%%ecx\n\tmovl %%ecx,212(%%esp)\n\tleal 16(%%ebx),%%ecx\n\t"
        "subl %%ecx,%%eax\n\taddl %%edx,%%eax\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "movl %%ecx,%%esi\n\tmovl %%eax,%%edi\n\tleal 64(%%esp),%%ecx\n\t"
        "pushl %%ecx\n\tcall %c0\n\tleal 4(%%esp),%%esp\n\t"
        "pushl %%edi\n\tpushl %%esi\n\tleal 72(%%esp),%%ecx\n\t"
        "movl $0,220(%%esp)\n\tcall %c2\n\tleal 64(%%esp),%%ecx\n\tcall %c3\n\t"
        "movb 152(%%esp),%%al\n\tnegb %%al\n\tsbbl %%eax,%%eax\n\tandl $16,%%eax\n\t"
        "movl %%eax,16(%%esp)\n\tleal 64(%%esp),%%ecx\n\tcall %c3\n\t"
        "movl %%eax,%%edi\n\tmovl 16(%%esp),%%eax\n\tmovl %%eax,%%ecx\n\t"
        "movl %%ebx,%%esi\n\txorl %%eax,%%eax\n\trepz cmpsb\n\tjne 2f\n\t"
        "cmpl $0x656d6147,16(%%ebx)\n\tjne 2f\n\tcmpl $8,20(%%ebx)\n\tjb 2f\n\t"
        "leal 212(%%esp),%%edx\n\tleal 16(%%esp),%%eax\n\tleal 220(%%esp),%%ecx\n\t"
        "pushl %%edx\n\tpushl %%ebx\n\tpushl %%eax\n\tpushl %%ecx\n\tpushl %%ebp\n\t"
        "call %c4\n\tleal 20(%%esp),%%esp\n\tleal 44(%%esp),%%ecx\n\t"
        "movb $0,212(%%esp)\n\tcall %c5\n\tmovb $1,%%al\n2:\n\t"
        "movl 204(%%esp),%%ecx\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebx\n\tpopl %%ebp\n\t"
        "movl %%ecx,%%fs:0\n\taddl $200,%%esp\n\tret $8"
        :: "i"(&attrib::InitializeDigest), "i"(&platform::NativeCleanupHandler<attrib::kLoadPlan>),
           "i"(&hash::Md5Update), "i"(&hash::Md5Digest),
           "i"(&attrib::GameplaySavedBlock::Restore), "i"(&attrib::HandleRelease)
        : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005f7410, nfs::frontend::PackGameBlock_5f7410);
NFS_DIAGNOSTIC_CODE(0x005f7410, nfs::frontend::PackGameBlock_5f7410);
NFS_BIND_CODE(0x005f81d0, nfs::frontend::GManager_LoadGameplayData);
NFS_DIAGNOSTIC_CODE(0x005f81d0, nfs::frontend::GManager_LoadGameplayData);
