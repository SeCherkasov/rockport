#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/state/engine_sound_registries.h"
#include "game/audio/vehicle/engine_sound_assignment.h"
#include "game/attrib/collections/collection_handle.h"

#include <cstddef>
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/array/destroy.h"
#include "game/runtime/exit_registry.h"
#include "core/opaque.h"
#include "game/containers/pair_array.h"
#include "game/containers/word_range.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
struct Collection;
Collection* FindCollection(unsigned class_key, unsigned collection_key);
void* DefaultValuePtr(unsigned size);
void NFS_THISCALL Attrib_Gen_engineaudio_ChangeWithDefault(void*, unsigned key);
}

namespace nfs::audio {
namespace {

template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(base) + offset);
}

template<class T> volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address));
}

template<class T> T* Step(T* pointer, unsigned count = 1) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(pointer) + count * sizeof(T));
}

using WordVector = EngineSoundKeyVector;

// No C++ constructor/destructor adds a second lifetime to these native cells.
struct EngineInstance {
    unsigned unk_00;
    unsigned unk_04;
    void* volatile data;
    unsigned unk_0c;
    unsigned unk_10;
};
static_assert(sizeof(EngineInstance) == 0x14);
static_assert(offsetof(EngineInstance, data) == 8);

using Room = unsigned NFS_THISCALL(WordVector*, unsigned wanted);
using Reserve = void NFS_THISCALL(WordVector*, unsigned room);
using Destroy = void NFS_THISCALL(WordVector*);
using Sort = void(unsigned*, unsigned*, int, void*);
using Random = int NFS_THISCALL(void*, int range);
using Erase = unsigned* NFS_THISCALL(WordVector*, unsigned*, unsigned*);
using Bind = EngineInstance* NFS_THISCALL(EngineInstance*, unsigned, unsigned, unsigned);
using Append = void NFS_THISCALL(WordVector*, const unsigned*);
using Change = void NFS_THISCALL(void*, unsigned);
using Record = void NFS_THISCALL(void*, const unsigned*);

// At 4F925A and its two copies the trailing bind arguments are already on
// the stack during FindCollection. Keep those actual pending cells intact.
EngineInstance* BindCollection(EngineInstance* instance, unsigned key) {
    EngineInstance* answer;
    __asm__ volatile(
        "pushl $0\n\tpushl $0\n\tpushl %[key]\n\tpushl $0x50eab0e6\n\t"
        "call %P[find]\n\taddl $8,%%esp\n\tpushl %%eax\n\t"
        "movl %[instance],%%ecx\n\tcall %P[bind]"
        : "=&a"(answer)
        : [key] "r"(key), [instance] "r"(instance), [bind] "i"(&attrib::HandleInit),
          [find] "i"(&attrib::FindCollection)
        : "ecx", "edx", "cc", "memory");
    return answer;
}

WordVector* Placed() { return &PlacedEngineSoundKeys(); }
WordVector* Picked() { return &PickedEngineSoundKeys(); }

using SoundPairs = array::pairs::PairVec;

SoundPairs* EngineSoundPairs() { return &EngineSoundPairRegistry(); }
SoundPairs* AssignedSoundOwners() { return &AssignedSoundOwnerRegistry(); }

void OpenSoundPairStorage(volatile SoundPairs& pairs, unsigned dispatch) {
    pairs.data = nullptr;
    pairs.capacity = 0;
    pairs.count = 0;
    pairs.vtable = reinterpret_cast<void**>(dispatch);
}

SoundPairs* NFS_THISCALL OpenSoundPairList(SoundPairs* pairs) {
    OpenSoundPairStorage(*pairs, ::nfs::audio::kEngineSoundPairsDispatch.Address());
    return pairs;
}
WordVector* NFS_THISCALL OpenSoundKeys(WordVector* keys) {
    keys->Open(::nfs::audio::kEngineSoundKeysDispatch.Address());
    return keys;
}
SoundPairs* NFS_THISCALL OpenSoundOwnerList(SoundPairs* pairs) {
    OpenSoundPairStorage(*pairs, ::nfs::audio::kAssignedSoundOwnersDispatch.Address());
    return pairs;
}

void ReleaseSoundPairList() { array::Destroy<array::Vtables_4f44d0>(EngineSoundPairs()); }
void ReleasePlacedSoundKeys() { array::Destroy<array::Vtables_4f4540>(Opaque(Placed())); }
void ReleasePickedSoundKeys() { array::Destroy<array::Vtables_4f4540>(Opaque(Picked())); }
void ReleaseSoundOwnerList() { array::Destroy<array::Vtables_4f45b0>(AssignedSoundOwners()); }

int InitializeSoundPairList() {
    OpenSoundPairList(EngineSoundPairs());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSoundPairList);
}
int InitializePlacedSoundKeys() {
    OpenSoundKeys(Opaque(Placed()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePlacedSoundKeys);
}
int InitializePickedSoundKeys() {
    OpenSoundKeys(Opaque(Picked()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePickedSoundKeys);
}
int InitializeSoundOwnerList() {
    OpenSoundOwnerList(AssignedSoundOwners());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSoundOwnerList);
}
volatile unsigned& Rotation() { return Global<unsigned>(NFS_AT(bss_00914B04)); }

bool Grow(WordVector* vector, unsigned count, unsigned capacity) {
    if (count < capacity) return false;
    void* const table = reinterpret_cast<void*>(vector->table);
    Room* const room = Field<Room*>(table, 0xc);
    const unsigned wanted = room(vector, count + 1u);
    CodeAt<Reserve>(0x41b250u)(vector, wanted);
    return true;
}

bool Grow(WordVector* vector) {
    const unsigned capacity = vector->capacity;
    const unsigned count = vector->count;
    return Grow(vector, count, capacity);
}

void StoreHeld(WordVector* vector, unsigned value) {
    unsigned* const begin = vector->data;
    unsigned* const place = Step(begin, vector->count);
    if (place != nullptr) Field<unsigned>(place) = value;
    vector->count = vector->count + 1u;
}

void StoreBorrowed(WordVector* vector, const unsigned* source) {
    unsigned* const begin = vector->data;
    unsigned* const place = Step(begin, vector->count);
    if (place != nullptr) {
        const unsigned value = Field<unsigned>(const_cast<unsigned*>(source));
        Field<unsigned>(place) = value;
    }
    vector->count = vector->count + 1u;
}

void PushHeld(WordVector* vector, unsigned value) {
    Grow(vector);
    StoreHeld(vector, value);
}

unsigned* Find(unsigned* begin, unsigned* end, unsigned value) {
    unsigned* at = begin;
    while (at != end && Field<unsigned>(at) != value) at = Step(at);
    return at;
}

void Remove(WordVector* vector, unsigned* at) {
    CodeAt<Erase>(0x4eac70u)(vector, at, Step(at));
}

void AddPair(unsigned key, unsigned sound) {
    EngineSoundPairs()->AddUnique(key, sound);
}

int RandomIndex(int range) {
    // Both native callsites also supply the generator in ECX.
    void* const generator = Global<void*>(NFS_AT(bss_00911FA8));
    return CodeAt<Random>(0x4aecf0u)(generator, range);
}

void** RacerBegin() {
    return reinterpret_cast<void**>(CarSoundConnectionRegistry().data);
}

unsigned RacerCount() {
    return static_cast<unsigned>(CarSoundConnectionRegistry().count);
}

void** RacerEnd() {
    void** const begin = RacerBegin();
    return Step(begin, RacerCount());
}

unsigned* PairBegin() {
    return static_cast<volatile SoundPairs&>(EngineSoundPairRegistry()).data;
}

unsigned* PairEnd() {
    unsigned* const begin = PairBegin();
    const unsigned count = static_cast<unsigned>(static_cast<volatile SoundPairs&>(EngineSoundPairRegistry()).count);
    return Step(begin, count * 2u);
}

enum class CleanupAction { None, Found, Marked, Pool, First, FirstRelay, Second, SecondRelay };
struct UnwindStep { int parent; CleanupAction action; };
// 8CFF30: the distinct phases are alternatives, not two handle credits.
constexpr UnwindStep unwind[14] = {
    {-1, CleanupAction::Found}, {0, CleanupAction::Marked}, {1, CleanupAction::Pool},
    {2, CleanupAction::First}, {2, CleanupAction::FirstRelay},
    {2, CleanupAction::First}, {2, CleanupAction::FirstRelay},
    {6, CleanupAction::Second}, {6, CleanupAction::SecondRelay},
    {2, CleanupAction::First}, {2, CleanupAction::FirstRelay},
    {10, CleanupAction::SecondRelay},
    {11, CleanupAction::None}, {10, CleanupAction::None}
};
}  // namespace

struct EngineSoundAssignment::Assignment {
    WordVector found;
    WordVector marked;
    WordVector pool;
    EngineInstance first;
    EngineInstance second;
    volatile int state;
    CleanupAction cleanupAction;

    enum class Collected { Empty, Drain, Classify };
    Collected Collect(bool rotate);
    void Open(EngineInstance* instance, unsigned key, int boundState);
    void Classify();
    bool SeedAndMark();
    bool PairMatches();
    void PairFallback();
    void Drain();
    void Apply();
    void ReleaseFirst() { state = 2; ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&first)); }
    void ReleaseSecond(int parent) { state = parent; ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&second)); }
    bool Few() { const unsigned count = found.count; return Placed()->count + count <= 4u; }
};

EngineSoundAssignment::Assignment::Collected
EngineSoundAssignment::Assignment::Collect(bool rotate) {
    void** racer = RacerBegin();
    void** end = Step(racer, RacerCount());
    while (racer != end) {
        void* const entry = Field<void*>(racer);
        auto* const owner = Field<VehicleSoundState*>(entry, 0x14);
        const int kind = static_cast<volatile VehicleSoundState*>(owner)->field_228;
        if ((kind == 1 || kind == 2) && Field<unsigned char>(entry, 0x11) == 0) {
            void* const instance = &owner->audio;
            unsigned key = ::nfs::attrib::HandleGetCollectionKey(
                reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
            unsigned* begin = Placed()->data;
            unsigned* finish = Placed()->End(begin);
            if (Find(begin, finish, key) == finish) {
                key = ::nfs::attrib::HandleGetCollectionKey(
                    reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
                begin = found.data;
                finish = found.End(begin);
                if (Find(begin, finish, key) == finish) {
                    key = ::nfs::attrib::HandleGetCollectionKey(
                        reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
                    PushHeld(&found, key);
                }
            }
        }
        end = RacerEnd();
        racer = Step(racer);
    }
    const unsigned count = found.count;
    if (count == 0) return Collected::Empty;
    const int total = static_cast<int>(count + Placed()->count);
    if (!rotate) return total <= 4 ? Collected::Drain : Collected::Classify;
    if (total <= 3 || (total <= 4 && pool.count != 0)) return Collected::Drain;
    return Collected::Classify;
}

void EngineSoundAssignment::Assignment::Open(EngineInstance* instance,
                                             unsigned key, int boundState) {
    BindCollection(instance, key);
    void* data = instance->data;
    state = boundState;
    if (data == nullptr) {
        data = Named<void*(unsigned)>(&attrib::DefaultValuePtr)(0xa8u);
        instance->data = data;
    }
}

void EngineSoundAssignment::Assignment::Classify() {
    unsigned* const begin = found.data;
    unsigned* const end = found.End(begin);
    const unsigned bytes = reinterpret_cast<unsigned>(end) - reinterpret_cast<unsigned>(begin);
    CodeAt<Sort>(0x4f7720u)(begin, end, static_cast<int>(bytes) >> 2,
                           CodeAddress<void*>(0x4e6480u));
    unsigned* key = found.data;
    unsigned* finish = found.End(key);
    while (key != finish) {
        Open(&first, Field<unsigned>(key), 3);
        void* data = first.data;
        const unsigned char isMarked = Field<unsigned char>(data, 0xa2);
        state = 4;
        if (isMarked != 0) {
            PushHeld(&marked, ::nfs::attrib::HandleGetCollectionKey(
                reinterpret_cast<::nfs::attrib::CollectionHandle*>(&first)));
            data = first.data;
        }
        if (Field<int>(data, 0x40) == 2) {
            PushHeld(&pool, ::nfs::attrib::HandleGetCollectionKey(
                reinterpret_cast<::nfs::attrib::CollectionHandle*>(&first)));
        }
        ReleaseFirst();
        unsigned* const fresh = found.data;
        finish = found.End(fresh);
        key = Step(key);
    }
}

// Returns true when the native <=4 branch goes directly to Drain.
bool EngineSoundAssignment::Assignment::SeedAndMark() {
    unsigned next;
    const unsigned poolCount = pool.count;
    if (poolCount != 0) {
        unsigned index = Rotation() % poolCount;
        const unsigned* const choice = Step(pool.data, index);
        WordVector* const placed = Placed();
        const unsigned capacity = placed->capacity;
        const unsigned count = placed->count;
        Rotation() = index;
        if (Grow(placed, count, capacity)) index = Rotation();
        StoreBorrowed(placed, choice);
        const unsigned* const secondChoice = Step(pool.data, index);
        if (Grow(Picked())) index = Rotation();
        StoreBorrowed(Picked(), secondChoice);
        const unsigned key = Field<unsigned>(Step(pool.data, index));
        AddPair(key, key);
        unsigned* const begin = found.data;
        unsigned* const end = found.End(begin);
        const unsigned at = Rotation();
        unsigned* hit = begin;
        if (begin != end) hit = Find(begin, end, Field<unsigned>(Step(pool.data, at)));
        Remove(&found, hit);
        next = at + 1u;
    } else {
        const int choice = RandomIndex(4);
        const unsigned key = Field<unsigned>(Step(
            reinterpret_cast<unsigned*>(NFS_AT(rdata_00897D7C)), static_cast<unsigned>(choice)));
        PushHeld(&pool, key);
        PushHeld(Placed(), key);
        PushHeld(Picked(), key);
        AddPair(key, key);
        next = Rotation();
    }
    const unsigned rotated = next % pool.count;
    unsigned count = marked.count;
    Rotation() = rotated;
    if (count == 0) return false;
    unsigned* head = marked.data;
    for (;;) {
        const unsigned sound = Field<unsigned>(Placed()->data);
        const unsigned key = Field<unsigned>(head);
        AddPair(key, sound);
        unsigned* const begin = found.data;
        unsigned* const end = found.End(begin);
        head = marked.data;
        if (begin != end) {
            unsigned* const hit = Find(begin, end, Field<unsigned>(head));
            if (hit != end) {
                Remove(&found, hit);
                head = marked.data;
            }
        }
        if (head != nullptr) {
            Remove(&marked, head);
            head = marked.data;
        }
        Rotation() = Rotation() + 1u;
        if (Few()) return true;
        const unsigned remainder = Rotation() % pool.count;
        count = marked.count;
        Rotation() = remainder;
        if (count == 0) return false;
    }
}

bool EngineSoundAssignment::Assignment::PairMatches() {
    for (;;) {
        bool restart = false;
        for (int back = static_cast<int>(found.count - 1u); back >= 0;
             back = static_cast<int>(static_cast<unsigned>(back) - 1u)) {
            for (int front = static_cast<int>(static_cast<unsigned>(back) - 1u); front >= 0;
                 front = static_cast<int>(static_cast<unsigned>(front) - 1u)) {
                Open(&first, Field<unsigned>(Step(found.data, static_cast<unsigned>(front))), 5);
                const unsigned backKey = Field<unsigned>(Step(found.data, static_cast<unsigned>(back)));
                state = 6;
                Open(&second, backKey, 7);
                const int firstKind = Field<int>(first.data, 0x40);
                const int secondKind = Field<int>(second.data, 0x40);
                state = 8;
                if (firstKind != secondKind) {
                    ReleaseSecond(6);
                    ReleaseFirst();
                    continue;
                }
                unsigned* begin = found.data;
                const unsigned frontKey = Field<unsigned>(Step(begin, static_cast<unsigned>(front)));
                const unsigned pairedKey = Field<unsigned>(Step(begin, static_cast<unsigned>(back)));
                AddPair(pairedKey, frontKey);
                const unsigned key = Field<unsigned>(Step(found.data, static_cast<unsigned>(front)));
                AddPair(key, key);

                // The slot address is held through target growth. Its value is
                // read only when the destination address is nonnull.
                begin = found.data;
                const unsigned* const source = Step(begin, static_cast<unsigned>(front));
                WordVector* const placed = Placed();
                if (Grow(placed)) begin = found.data;
                unsigned* const destination = Step(placed->data, placed->count);
                if (destination != nullptr) {
                    Field<unsigned>(destination) = Field<unsigned>(const_cast<unsigned*>(source));
                    begin = found.data;
                }
                const unsigned placedCount = placed->count;
                unsigned* const end = found.End(begin);
                placed->count = placedCount + 1u;
                unsigned* backHit = begin;
                unsigned* frontHit = begin;
                if (begin != end) {
                    backHit = Find(begin, end, Field<unsigned>(Step(begin, static_cast<unsigned>(back))));
                    frontHit = Find(begin, end, Field<unsigned>(Step(begin, static_cast<unsigned>(front))));
                }
                Remove(&found, backHit);
                Remove(&found, frontHit);
                const bool few = Few();
                ReleaseSecond(6);
                ReleaseFirst();
                if (few) return true;
                restart = true;
                break;
            }
            if (restart) break;
        }
        if (!restart) return false;
    }
}

void EngineSoundAssignment::Assignment::PairFallback() {
    for (;;) {
        const int last = static_cast<int>(found.count - 1u);
        if (last < 0) return;
        Open(&first, Field<unsigned>(Step(found.data, static_cast<unsigned>(last))), 9);
        int range = static_cast<int>(Placed()->count);
        state = 10;
        bool matched = false;
        if (range > 0) {
            int index = 0;
            do {
                const unsigned key = Field<unsigned>(Step(Placed()->data, static_cast<unsigned>(index)));
                CodeAt<Bind>(0x4e4f20u)(&second, key, 0, 0);
                const int firstKind = Field<int>(first.data, 0x40);
                const int secondKind = Field<int>(second.data, 0x40);
                state = 11;
                if (firstKind == secondKind) {
                    const unsigned sound = Field<unsigned>(Step(Placed()->data, static_cast<unsigned>(index)));
                    const unsigned source = Field<unsigned>(Step(found.data, static_cast<unsigned>(last)));
                    AddPair(source, sound);
                    unsigned* const begin = found.data;
                    unsigned* const hit = containers::FindWord(
                        begin, found.End(begin), Step(begin, static_cast<unsigned>(last)));
                    Remove(&found, hit);
                    const bool few = Few();
                    ReleaseSecond(10);
                    ReleaseFirst();
                    if (few) return;
                    matched = true;
                    break;
                }
                ReleaseSecond(10);
                range = static_cast<int>(Placed()->count);
                index = static_cast<int>(static_cast<unsigned>(index) + 1u);
            } while (index < range);
        }
        if (matched) continue;
        const unsigned key = Field<unsigned>(Step(found.data, static_cast<unsigned>(last)));
        const int choice = RandomIndex(range);
        const unsigned sound = Field<unsigned>(Step(Placed()->data, static_cast<unsigned>(choice)));
        AddPair(key, sound);
        unsigned* const begin = found.data;
        unsigned* const hit = containers::FindWord(
            begin, found.End(begin), Step(begin, static_cast<unsigned>(last)));
        Remove(&found, hit);
        const bool few = Few();
        ReleaseFirst();
        if (few) return;
    }
}

void EngineSoundAssignment::Assignment::Drain() {
    while (found.count != 0) {
        const unsigned key = Field<unsigned>(found.data);
        unsigned slot = key;
        CodeAt<Append>(0x41bbb0u)(Placed(), &slot);
        AddPair(key, key);
        unsigned* const begin = found.data;
        Remove(&found, begin);
    }
}

void EngineSoundAssignment::Assignment::Apply() {
    void** racer = RacerBegin();
    void** end = Step(racer, RacerCount());
    while (racer != end) {
        const unsigned pairCount = static_cast<unsigned>(static_cast<volatile SoundPairs&>(EngineSoundPairRegistry()).count);
        unsigned* const pairs = PairBegin();
        void* const entry = Field<void*>(racer);
        auto* const owner = Field<VehicleSoundState*>(entry, 0x14);
        const int kind = static_cast<volatile VehicleSoundState*>(owner)->field_228;
        if ((kind == 1 || kind == 2) && Field<unsigned char>(entry, 0x11) == 0) {
            unsigned* pair = pairs;
            unsigned* finish = Step(pairs, pairCount * 2u);
            bool done = false;
            while (pair != finish && !done) {
                const unsigned key = Field<unsigned>(pair);
                const unsigned sound = Field<unsigned>(Step(pair));
                void* const instance = &owner->audio;
                if (::nfs::attrib::HandleGetCollectionKey(
                    reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance)) == key) {
                    done = true;
                    Named<Change>(&attrib::Attrib_Gen_engineaudio_ChangeWithDefault)(instance, sound);
                    unsigned record[2];
                    record[0] = sound;
                    record[1] = reinterpret_cast<unsigned>(owner);
                    CodeAt<Record>(0x4ea810u)(AssignedSoundOwners(), record);
                }
                finish = PairEnd();
                pair = Step(pair, 2u);
            }
        }
        end = RacerEnd();
        racer = Step(racer);
    }
}

void EngineSoundAssignment::Assign() {
    Assignment assignment;
    assignment.state = -1;
    platform::RunWithRuntimeCleanup(&Run, &Cleanup, &assignment);
}

void EngineSoundAssignment::Run(void* payload) {
    auto& assignment = *static_cast<Assignment*>(payload);
    assignment.found.Open(::nfs::audio::kEngineSoundKeysDispatch.Address());
    assignment.state = 0;
    assignment.marked.Open(::nfs::audio::kEngineSoundKeysDispatch.Address());
    assignment.pool.Open(::nfs::audio::kEngineSoundKeysDispatch.Address());
    void* const mode = Global<void*>(NFS_AT(bss_0091CF90));
    Global<unsigned char>(NFS_AT(bss_009142EC)) = 0;
    const bool rotate = ((Field<unsigned>(mode, 0x12c) >> 2u) & 1u) == 0;
    const int session = Global<int>(NFS_AT(data_008EFA3C));
    assignment.state = 2;
    if (session == -1) {
        const Assignment::Collected collected = assignment.Collect(rotate);
        if (collected == Assignment::Collected::Empty) return;
        if (collected == Assignment::Collected::Drain) {
            assignment.Drain();
            assignment.Apply();
            return;
        }
    }
    assignment.Classify();
    bool drain = false;
    if (rotate && Picked()->count == 0) drain = assignment.SeedAndMark();
    if (!drain) drain = assignment.PairMatches();
    if (!drain) assignment.PairFallback();
    assignment.Drain();
    assignment.Apply();
}

void EngineSoundAssignment::Cleanup(void* payload) {
    auto& assignment = *static_cast<Assignment*>(payload);
    const int state = assignment.state;
    if (state < 0) return;
    const UnwindStep step = unwind[state];
    assignment.state = step.parent;
    assignment.cleanupAction = step.action;
    // This boundary also finishes the remaining credits if a cleanup throws.
    platform::RunWithRuntimeCleanup(&CleanupOne, &Cleanup, &assignment);
}

void EngineSoundAssignment::CleanupOne(void* payload) {
    auto& assignment = *static_cast<Assignment*>(payload);
    switch (assignment.cleanupAction) {
    case CleanupAction::Found: CodeAt<Destroy>(0x4f4540u)(&assignment.found); break;
    case CleanupAction::Marked: CodeAt<Destroy>(0x4f4540u)(&assignment.marked); break;
    case CleanupAction::Pool: CodeAt<Destroy>(0x4f4540u)(&assignment.pool); break;
    case CleanupAction::First: ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&assignment.first)); break;
    case CleanupAction::Second: ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&assignment.second)); break;
    // 4AB3E0 is the accepted five-byte relay to 45A430. Keep its phase in
    // the map while using the destination body instead of an address stub.
    case CleanupAction::FirstRelay: ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&assignment.first)); break;
    case CleanupAction::SecondRelay: ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&assignment.second)); break;
    case CleanupAction::None: break;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f2150, nfs::audio::OpenSoundPairList);
NFS_DIAGNOSTIC_CODE(0x004f2150, nfs::audio::OpenSoundPairList);
NFS_BIND_CODE(0x004f22a0, nfs::audio::OpenSoundOwnerList);
NFS_DIAGNOSTIC_CODE(0x004f22a0, nfs::audio::OpenSoundOwnerList);
NFS_BIND_CODE(0x004f2220, nfs::audio::OpenSoundKeys);
NFS_DIAGNOSTIC_CODE(0x004f2220, nfs::audio::OpenSoundKeys);
NFS_BIND_CODE(0x00885a30, nfs::audio::InitializeSoundPairList);
NFS_DIAGNOSTIC_CODE(0x00885a30, nfs::audio::InitializeSoundPairList);
NFS_BIND_CODE(0x0088e2f0, nfs::audio::ReleaseSoundPairList);
NFS_DIAGNOSTIC_CODE(0x0088e2f0, nfs::audio::ReleaseSoundPairList);
NFS_BIND_CODE(0x00885a50, nfs::audio::InitializePlacedSoundKeys);
NFS_DIAGNOSTIC_CODE(0x00885a50, nfs::audio::InitializePlacedSoundKeys);
NFS_BIND_CODE(0x0088e300, nfs::audio::ReleasePlacedSoundKeys);
NFS_DIAGNOSTIC_CODE(0x0088e300, nfs::audio::ReleasePlacedSoundKeys);
NFS_BIND_CODE(0x00885a70, nfs::audio::InitializePickedSoundKeys);
NFS_DIAGNOSTIC_CODE(0x00885a70, nfs::audio::InitializePickedSoundKeys);
NFS_BIND_CODE(0x0088e310, nfs::audio::ReleasePickedSoundKeys);
NFS_DIAGNOSTIC_CODE(0x0088e310, nfs::audio::ReleasePickedSoundKeys);
NFS_BIND_CODE(0x00885a90, nfs::audio::InitializeSoundOwnerList);
NFS_DIAGNOSTIC_CODE(0x00885a90, nfs::audio::InitializeSoundOwnerList);
NFS_BIND_CODE(0x0088e320, nfs::audio::ReleaseSoundOwnerList);
NFS_DIAGNOSTIC_CODE(0x0088e320, nfs::audio::ReleaseSoundOwnerList);
