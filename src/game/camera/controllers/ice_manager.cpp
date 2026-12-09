#include "game/camera/original_data/ice_track_name_format.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/sim/cinematic_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/array/element_lifetime.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/camera/controllers/camera_scene_tables.h"
#include "game/camera/controllers/camera_ground_reference.h"
#include "game/anim/directory/scene_name_directory.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/camera/controllers/camera_track_selection.h"

#include "core/hook.h"
#include "game/math/vectors/vector_transform.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/lua/original_data/objects.h"

namespace nfs::stl { void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned); }
namespace nfs::str { unsigned Hash(const char*); int Format(char*, const char*, ...); }
namespace nfs::world { long double NFS_THISCALL Progress_47b030(void*); }
namespace nfs::camera {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit CameraTrackNameState cameraTrackNameState{
    1, {}, {copy::cinematicsResourceToken, copy::rdata_00894938.field_00}
};
#endif

int NFS_THISCALL LastEntryAtOrBelow_46d2e0(void*, float);

namespace {
template<class T> T& At(void* p, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned>(p) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class F> F* Slot(void* p, unsigned offset) {
    return At<F*>(*static_cast<void**>(p), offset);
}
int IncrementWord(int word) {
    return __builtin_bit_cast(int, static_cast<unsigned>(word) + 1u);
}
ICERecord* RecordAt(ICERecord* records, int index) {
    return reinterpret_cast<ICERecord*>(reinterpret_cast<unsigned>(records) +
                                        static_cast<unsigned>(index) * 0x14u);
}
struct RecordRange { ICERecord* records; int count; };
RecordRange RecordsForRemoval(ICEManager& owner, unsigned kind) {
    switch (kind) {
    case 0: return {owner.groupRecords, owner.groupCount};
    case 1: return {owner.kind1Records, owner.kind1Count};
    case 2: return {owner.fallbackRecords, owner.fallbackCount};
    case 3: return {owner.playbackRecords, owner.playbackCount};
    default: return {nullptr, 0};
    }
}
ICERecord* RecordBase(ICEManager& owner, unsigned kind) {
    switch (kind) {
    case 0: return owner.groupRecords;
    case 1: return owner.kind1Records;
    case 2: return owner.fallbackRecords;
    default: return owner.playbackRecords;
    }
}
volatile int& CountCell(ICEManager& owner, unsigned kind) {
    switch (kind) {
    case 0: return owner.groupCount;
    case 1: return owner.kind1Count;
    case 2: return owner.fallbackCount;
    default: return owner.playbackCount;
    }
}
ICERecord* FindGroup(ICEManager& owner, unsigned key) {
    if (owner.groupCount <= 0) return nullptr;
    ICERecord* const records = owner.groupRecords;
    int index = 0;
    while (RecordAt(records, index)->key != key) {
        index = IncrementWord(index);
        if (index >= owner.groupCount) return nullptr;
    }
    return RecordAt(records, index);
}
void Unlink(ICENode& node) {
    ICENode* const next = node.links.next;
    ICENode* const previous = node.links.previous;
    previous->links.next = next;
    next->links.previous = previous;
}

struct ArrayConstruction {
    void* volatile block;
    unsigned count;
    volatile bool completed;
};
void ReleaseCurrentArray(void* payload) {
    auto& state = *static_cast<ArrayConstruction*>(payload);
    // Native map 8CC404: four independent states, all parent=-1. Earlier
    // published arrays are deliberately not destruction credits here.
    // RunWithRuntimeCleanup also calls us after a successful construction.
    // Only the exceptional path still owns the raw allocation credit.
    if (!state.completed) memory::runtime::Release(state.block);
}
void NFS_THISCALL ConstructICERecordElement(void* storage) {
    static_cast<ICERecord*>(storage)->Initialize();
}

void ConstructArrayBody(void* payload) {
    auto& state = *static_cast<ArrayConstruction*>(payload);
    auto* const block = static_cast<unsigned*>(state.block);
    const unsigned count = state.count;
    *static_cast<volatile unsigned*>(block) = count;
    array::ConstructElements(block + 1, sizeof(ICERecord),
        __builtin_bit_cast(int, count), ConstructICERecordElement,
        DestroyICERecordNodes);
    state.completed = true;
}
ICERecord* FinishArray(void* block, unsigned count) {
    if (block == nullptr) return nullptr;
    ArrayConstruction state{block, count, false};
    platform::RunWithRuntimeCleanup(ConstructArrayBody, ReleaseCurrentArray, &state);
    return reinterpret_cast<ICERecord*>(reinterpret_cast<unsigned>(block) + 4u);
}
// The next allocation's size is already pending when the previous array is
// published (47F36F/3B3/3F8/43D). Keep that one-word interval explicit.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* PublishAndAllocate(ICERecord* volatile& cell, ICERecord* array, unsigned bytes) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    void* block;
    asm volatile("pushl %%ebx\n\tmovl %%edi,(%%esi)\n\tcall %c[allocate]\n\taddl $4,%%esp"
                 : "=a"(block) : "b"(bytes), "S"(&cell), "D"(array),
                   [allocate] "i"(static_cast<void*(*)(unsigned)>(&memory::runtime::Allocate))
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return block;
}

// Hash can replace the caller's incoming hash word. Native reads it while
// Hash's one argument is still pending, before the comparison.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool MatchesNodeHash(ICENode* node, const volatile unsigned& actualHash) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned matches;
    const char* const name = reinterpret_cast<const char*>(node) + 0xf;
    asm volatile("pushl %%esi\n\tcall %c[hash]\n\tmovl (%%ebx),%%edx\n\t"
                 "addl $4,%%esp\n\tcmpl %%edx,%%eax\n\tsete %%al\n\tmovzbl %%al,%%eax"
                 : "=a"(matches) : "S"(name), "b"(&actualHash), [hash] "i"(&str::Hash)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return matches != 0;
}
void StampTime(ICEManager& owner, void* track) {
    const int ticks = owner.useGameTicks != 0
        ? Global<volatile int>(NFS_AT(publishedWallClockTicks))
        : Global<volatile int>(NFS_AT(publishedWorldClockTicks));
    At<volatile float>(track, 0xc) = static_cast<long double>(ticks) * NFS_OBJ(sharedQuarterMillisecond);
}

struct PointTransform {
    ICEManager* owner;
    const void* matrix;
    float* const volatile* actualPoint;
    unsigned* transformed;
};
// Point is first read AFTER the matrix callback. The hold count is first
// read AFTER transform but BEFORE its three outgoing words are removed.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
float* TransformPoint(PointTransform& state, int& heldCount) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    float* point;
    int count;
    asm volatile("movl 8(%%ebx),%%eax\n\tmovl (%%eax),%%edi\n\t"
                 "pushl %%edi\n\tpushl 4(%%ebx)\n\tpushl 12(%%ebx)\n\t"
                 "call %c[transform]\n\tmovl (%%ebx),%%ecx\n\tmovl 0x28(%%ecx),%%eax\n\taddl $12,%%esp"
                 : "=D"(point), "=a"(count) : "b"(&state), [transform] "i"(&math::TransformVector3PhysicalReply)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    heldCount = count;
    return point;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void RefreshReferenceHeight(ICEManager* owner, const float* position) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("pushl %%edi\n\tcall %c[ground]\n\tfstps 0x50(%%esi)\n\taddl $4,%%esp"
                 : : "S"(owner), "D"(position), [ground] "i"(&CameraGroundReference::Query)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AddHeightAbove(ICEManager* owner, unsigned* transformed, float* point) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("pushl %%esi\n\tmovl %%edi,%%ecx\n\tcall %c[height]\n\t"
                 "fadds 8(%%ebx)\n\tfstps 8(%%ebx)"
                 : : "D"(owner), "S"(transformed), "b"(point), [height] "i"(&CameraHeightAboveGround)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Second removal pass: the next link publication occurs while free's word is
// pending; its fresh count is loaded before removing that word (47FAD6..AE6).
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseOwnedNode(ICENode* node, ICENode* next, volatile unsigned& count) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("movl 4(%%ebx),%%ecx\n\tmovl %%esi,(%%ecx)\n\tpushl %%ebx\n\t"
                 "movl %%ecx,4(%%esi)\n\tcall %c[release]\n\tmovl (%%edi),%%eax\n\t"
                 "addl $4,%%esp\n\tdecl %%eax\n\tmovl %%eax,(%%edi)"
                 : : "b"(node), "S"(next), "D"(&count), [release] "i"(&memory::runtime::Release)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Preserve FST32 into the ORIGINAL id formal before the wide zero compare.
// The native clamp compares the rounded cell with 0/1 but never narrows the
// callback value before its first comparison. The key receives raw time bits.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool ReadProgressKey(void* track, volatile unsigned* arguments, int& index) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    int key;
    unsigned valid;
    asm volatile("movl %%edi,%%ecx\n\tcall %c[progress]\n\tfsts (%%esi)\n\t"
                 "fcomps %[zero]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 2f\n\t"
                 "flds (%%esi)\n\tflds %[one]\n\tfcomps (%%esi)\n\tfnstsw %%ax\n\t"
                 "testb $5,%%ah\n\tjp 3f\n\tfstp %%st(0)\n\tflds %[one]\n\tjmp 3f\n\t"
                 "2: flds %[zero]\n\t3: flds (%%esi)\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tjp 4f\n\tpushl (%%esi)\n\tmovl %%edi,%%ecx\n\t"
                 "call %c[key]\n\tmovl $1,%%edx\n\tjmp 5f\n\t4: xorl %%edx,%%edx\n\t"
                 "5:"
                 : "=a"(key), "=d"(valid)
                 : "D"(track), "S"(arguments), [progress] "i"(&world::Progress_47b030),
                   [key] "i"(&LastEntryAtOrBelow_46d2e0),
                   [zero] "m"(NFS_OBJ(sharedFloatZero)),
                   [one] "m"(NFS_OBJ(sharedUnitAndBaseInterface, .unity))
                 : "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    index = key;
    return valid != 0;
}
}  // namespace

ICENodePool* ICEManager::ConstructTables() {
    ICERecord* array = FinishArray(memory::runtime::Allocate(0x1404u), 0x100u);
    array = FinishArray(PublishAndAllocate(groupRecords, array, 0xccu), 10u);
    array = FinishArray(PublishAndAllocate(kind1Records, array, 0x3ecu), 50u);
    array = FinishArray(PublishAndAllocate(fallbackRecords, array, 0x3ecu), 50u);
    auto* pool = static_cast<ICENodePool*>(PublishAndAllocate(playbackRecords, array, 12u));
    if (pool != nullptr) {
        pool->count = 0;
        auto* const head = reinterpret_cast<ICENode*>(&pool->links);
        pool->links.next = head;
        pool->links.previous = head;
    }
    nodePool = pool;
    return pool;
}
ICENode* ICEManager::FindNodeByHash(const volatile unsigned& actualHash) {
    if (actualHash == 0) return nullptr;
    ICENodePool* const pool = nodePool;
    if (pool == nullptr) return nullptr;
    const int count = pool->count;
    auto* const head = &pool->links;
    for (int index = 0; index < count; ++index) {
        auto* node = static_cast<ICENode*>(stl::RingNodeAt_45d380(head, static_cast<unsigned>(index)));
        if (node != reinterpret_cast<ICENode*>(head) && node != nullptr &&
            MatchesNodeHash(node, actualHash)) return node;
    }
    return nullptr;
}
void* ICEManager::StartNamedPlayback() {
    const int count = playbackCount;
    if (count <= 0) return nullptr;
    ICERecord* const records = playbackRecords;
    const unsigned key = playbackGroup;
    int index = 0;
    while (RecordAt(records, index)->key != key) {
        if (++index >= count) return nullptr;
    }
    ICERecord* const entry = RecordAt(records, index);
    if (entry == nullptr) return nullptr;
    void* const track = entry->FindNamedNode(playbackName);
    if (track != nullptr) StampTime(*this, track);
    return track;
}
ICERecord* ICEManager::FindOrAddRecord(unsigned kind, unsigned key) {
    // Native holds key in EDI before lookup and through the count store.
    unsigned heldKey = key;
    asm volatile("" : "+D"(heldKey) : : "memory");
    // Lookup precedes every capacity test, including unknown kinds and negative
    // counts. These signed native limits deliberately add no null/room guards.
    auto* found = FindRecord(kind, heldKey);
    if (found != nullptr || kind > 3u) return found;
    volatile int& count = CountCell(*this, kind);
    const int used = count;
    const int capacity = kind == 0 ? 256 : kind == 1 ? 10 : 50;
    if (used >= capacity) return nullptr;
    ICERecord* const record = RecordAt(RecordBase(*this, kind), used);
    count = IncrementWord(used);
    record->kind = kind;
    record->key = heldKey;
    return record;
}
void ICEManager::AppendNodeBlock(void* block) {
    ICENodePool* const pool = nodePool;
    if (pool == nullptr) return;
    int remaining = At<int>(block, 8);
    if (remaining <= 0) return;
    auto* node = reinterpret_cast<ICENode*>(reinterpret_cast<unsigned>(block) + 12u);
    auto* const head = reinterpret_cast<ICENode*>(&pool->links);
    do {
        node->owner = pool;
        ICENode* const tail = head->links.previous;
        tail->links.next = node;
        head->links.previous = node;
        node->links.previous = tail;
        node->links.next = head;
        pool->count = IncrementWord(pool->count);
        --remaining;
        node = reinterpret_cast<ICENode*>(reinterpret_cast<unsigned>(node) +
               static_cast<unsigned>(static_cast<int>(node->entryCount)) * 24u + 32u);
    } while (remaining != 0);
}
void ICEManager::AdjustPoint(float* const volatile& actualPoint) {
    void* const registry = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (registry == nullptr) return;
    void* const view = Slot<void* NFS_THISCALL(void*)>(registry, 0x48)(registry);
    if (view == nullptr || Slot<unsigned char NFS_THISCALL(void*)>(view, 0xc)(view) == 0) return;
    alignas(16) unsigned transformed[4] = {0, 0, 0, 0};
    asm volatile("" : : "r"(transformed) : "memory");
    const void* const matrix = Slot<const void* NFS_THISCALL(void*)>(view, 0x30)(view);
    PointTransform state{this, matrix, &actualPoint, transformed};
    int heldCount;
    float* const point = TransformPoint(state, heldCount);
    if (heldCount <= 0) {
        auto* again = static_cast<const unsigned char*>(
            Slot<const void* NFS_THISCALL(void*)>(view, 0x30)(view));
        RefreshReferenceHeight(this, reinterpret_cast<const float*>(again + 0x30));
    }
    AddHeightAbove(this, transformed, point);
}
long double ICEManager::SpanProgress() {
    void* const registry = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (registry != nullptr) {
        void* const view = Slot<void* NFS_THISCALL(void*)>(registry, 0x48)(registry);
        if (view != nullptr && spanDuration > NFS_OBJ(sharedFloatZero)) {
            const long double time = Slot<long double NFS_THISCALL(void*)>(view, 0x28)(view);
            const long double elapsed = time - spanStart;
            return elapsed / spanDuration;
        }
    }
    return 0.0L;
}
void ICEManager::RemoveRecordBlock(void* const volatile& actualBlock) {
    void* block = actualBlock;
    unsigned kind = At<unsigned>(block, 0) + 0x7ffc4e00u;
    if (kind > 3u) kind = 4u;
    unsigned record = reinterpret_cast<unsigned>(block) + 8u;
    while (record != reinterpret_cast<unsigned>(block) + 8u + At<unsigned>(block, 4)) {
        auto* found = FindRecord(kind, At<unsigned>(reinterpret_cast<void*>(record), 8));
        if (found != nullptr) {
            ICELinks* const head = &found->links;
            found->linkedCount = 0;
            while (head->next != reinterpret_cast<ICENode*>(head)) {
                ICENode* const node = head->next;
                Unlink(*node);
                if (node->owned != 0) memory::runtime::Release(node);
            }
            // Native reloads the original block cell only after a found record.
            block = actualBlock;
        }
        record += 8u + At<unsigned>(reinterpret_cast<void*>(record), 4);
    }
    const RecordRange range = RecordsForRemoval(*this, kind);
    for (int left = range.count; left > 0; --left) {
        ICERecord* const entry = RecordAt(range.records, range.count - left);
        ICELinks* const head = &entry->links;
        ICENode* node = head->next;
        while (node != reinterpret_cast<ICENode*>(head)) {
            const bool owned = node->owned != 0;
            ICENode* const next = node->links.next;
            if (owned) {
                ReleaseOwnedNode(node, next, entry->linkedCount);
            }
            node = next;
        }
    }
}
void* ICEManager::GetCameraKey(volatile unsigned* actualArguments) {
    if (groupCount <= 0) return nullptr;
    // The id is captured only after the initial count and base reads.
    ICERecord* const records = groupRecords;
    const unsigned id = actualArguments[0];
    int groupIndex = 0;
    while (RecordAt(records, groupIndex)->key != id) {
        groupIndex = IncrementWord(groupIndex);
        if (groupIndex >= groupCount) return nullptr;
    }
    ICERecord* const group = RecordAt(records, groupIndex);
    if (group == nullptr) return nullptr;
    char name[16];
    str::Format(name, reinterpret_cast<const char*>(NFS_AT(iceTrackNameFormat)),
                __builtin_bit_cast(int, actualArguments[1]));
    void* const track = group->FindNamedNode(name);
    activeTrack = track;
    if (track == nullptr) return nullptr;
    int key;
    if (!ReadProgressKey(track, actualArguments, key)) return nullptr;
    const int last = At<short>(track, 0x14) - 1;
    const int low = key > 0 ? key : 0;
    const int bounded = last < low ? last : low;
    if (key != bounded) return nullptr;
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(track) + 0x28u + static_cast<unsigned>(key) * 0x84u);
}
unsigned ICEManager::ChoosePlayback() {
    activeTrack = nullptr;
    void* const registry = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    asm volatile("" : : "r"(registry) : "memory");
    CameraTrackNames().usesScenePlayback = 0;
    void* const scene = registry == nullptr ? nullptr : Slot<void* NFS_THISCALL(void*)>(registry, 0x48)(registry);
    if (scene != nullptr) {
        const unsigned hash = Slot<unsigned NFS_THISCALL(void*)>(scene, 0)(scene);
        ICERecord* const group = FindGroup(*this, hash);
        if (group == nullptr) return activeTrack != nullptr ? 1u : 0u;
        // The selected group is held through the scene-number callback.
        const int number = Slot<int NFS_THISCALL(void*)>(scene, 4)(scene);
        char trackName[16];
        char sceneName[16];
        str::Format(trackName, reinterpret_cast<const char*>(NFS_AT(iceTrackNameFormat)), number);
        void* const track = group->FindNamedNode(trackName);
        activeTrack = track;
        if (track == nullptr) {
            void* const directory = ::nfs::anim::SceneChunk37060();
            sceneName[0] = 0;
            if (directory != nullptr) anim::AnimationSceneDirectory::CopySceneName(
                static_cast<anim::AnimationSceneDirectory*>(directory), hash, sceneName);
        }
        CameraTrackNames().usesScenePlayback = 1;
        return activeTrack != nullptr ? 1u : 0u;
    }
    void* track = StartNamedPlayback();
    activeTrack = track;
    if (track != nullptr) return activeTrack != nullptr ? 1u : 0u;
    void* connection = nullptr;
    const unsigned head = reinterpret_cast<unsigned>(NFS_OBJ(bss_00919650, .field_44));
    if (head != NFS_AT(bss_00919650, __builtin_offsetof(::nfs::copy::Bss_00919650, field_44)) && head != 0 && head - 4u != 0 &&
        At<int>(reinterpret_cast<void*>(head - 4u), 0xc) == 0xe)
        connection = At<void*>(reinterpret_cast<void*>(head - 4u), 0x80);
    const int count = fallbackCount;
    asm volatile("" : : "r"(count) : "memory");
    auto* const records = reinterpret_cast<unsigned char*>(fallbackRecords);
    track = CameraTrackSelection::Choose(connection, reinterpret_cast<ICERecord*>(records), count);
    activeTrack = track;
    if (track != nullptr) StampTime(*this, track);
    return activeTrack != nullptr ? 1u : 0u;
}

namespace {
void* FindHashArguments(ICEManager* owner, const volatile unsigned* arguments) {
    return owner->FindNodeByHash(arguments[0]);
}
void SampleArguments(ICEManager* owner, float* const volatile* arguments) {
    owner->AdjustPoint(arguments[0]);
}
void DropArguments(ICEManager* owner, void* const volatile* arguments) {
    owner->RemoveRecordBlock(arguments[0]);
}
void* CameraKeyArguments(ICEManager* owner, volatile unsigned* arguments) {
    return owner->GetCameraKey(arguments);
}
}

#define ICE_BORROW_FRONT(signature, callee, bytes) \
    __attribute__((naked, noipa)) signature { \
        asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[target]\n\t" \
                     "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #bytes \
                     : : [target] "i"(callee) : "memory"); \
    }
ICE_BORROW_FRONT(void* NFS_THISCALL FindByHash_478290(void*, unsigned), &FindHashArguments, 4)
ICE_BORROW_FRONT(void NFS_THISCALL SampleView_47b300(void*, float*), &SampleArguments, 4)
ICE_BORROW_FRONT(void NFS_THISCALL DropBlockRecords_47f9f0(void*, void*), &DropArguments, 4)

void* NFS_THISCALL StampTrack_4785f0(void* owner) { return static_cast<ICEManager*>(owner)->StartNamedPlayback(); }
void* NFS_THISCALL FindOrAddSlot_4786e0(void* owner, unsigned kind, void* key) {
    return static_cast<ICEManager*>(owner)->FindOrAddRecord(kind, reinterpret_cast<unsigned>(key));
}
void NFS_THISCALL AppendNodes(void* owner, void* block) { static_cast<ICEManager*>(owner)->AppendNodeBlock(block); }
long double NFS_THISCALL Progress_47b3a0(void* owner) { return static_cast<ICEManager*>(owner)->SpanProgress(); }
}  // namespace nfs::camera
namespace nfs::world {
ICE_BORROW_FRONT(void* NFS_THISCALL GetCameraData_47b3f0(void*, int, int), &camera::CameraKeyArguments, 8)
unsigned NFS_THISCALL ChooseCameraPlaybackTrack_483d30(void* owner) { return static_cast<camera::ICEManager*>(owner)->ChoosePlayback(); }
}
namespace nfs::sweep38 {
void* NFS_THISCALL ConstructTables_47f310(void* owner) { return static_cast<camera::ICEManager*>(owner)->ConstructTables(); }
}
#undef ICE_BORROW_FRONT

NFS_BIND_CODE(0x0047f310, nfs::sweep38::ConstructTables_47f310);
NFS_DIAGNOSTIC_CODE(0x0047f310, nfs::sweep38::ConstructTables_47f310);
NFS_BIND_CODE(0x00478290, nfs::camera::FindByHash_478290);
NFS_DIAGNOSTIC_CODE(0x00478290, nfs::camera::FindByHash_478290);
NFS_BIND_CODE(0x004785f0, nfs::camera::StampTrack_4785f0);
NFS_DIAGNOSTIC_CODE(0x004785f0, nfs::camera::StampTrack_4785f0);
NFS_BIND_CODE(0x004786e0, nfs::camera::FindOrAddSlot_4786e0);
NFS_DIAGNOSTIC_CODE(0x004786e0, nfs::camera::FindOrAddSlot_4786e0);
NFS_BIND_CODE(0x00478890, nfs::camera::AppendNodes);
NFS_DIAGNOSTIC_CODE(0x00478890, nfs::camera::AppendNodes);
NFS_BIND_CODE(0x0047b300, nfs::camera::SampleView_47b300);
NFS_DIAGNOSTIC_CODE(0x0047b300, nfs::camera::SampleView_47b300);
NFS_BIND_CODE(0x0047b3a0, nfs::camera::Progress_47b3a0);
NFS_DIAGNOSTIC_CODE(0x0047b3a0, nfs::camera::Progress_47b3a0);
NFS_BIND_CODE(0x0047b3f0, nfs::world::GetCameraData_47b3f0);
NFS_DIAGNOSTIC_CODE(0x0047b3f0, nfs::world::GetCameraData_47b3f0);
NFS_BIND_CODE(0x00483d30, nfs::world::ChooseCameraPlaybackTrack_483d30);
NFS_DIAGNOSTIC_CODE(0x00483d30, nfs::world::ChooseCameraPlaybackTrack_483d30);
NFS_BIND_CODE(0x0047f9f0, nfs::camera::DropBlockRecords_47f9f0);
NFS_DIAGNOSTIC_CODE(0x0047f9f0, nfs::camera::DropBlockRecords_47f9f0);
