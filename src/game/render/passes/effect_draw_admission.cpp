#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/passes/effect_draw_record.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void TransformBoundsInPlace(const void*, void*, void*);
void* eMulVector3(void*, const void*, const void*);
using eMulVector3Fn = void*(void*, const void*, const void*);
}

namespace nfs::render {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
T Read(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

constexpr auto kPassState = NFS_DATA_LOCATION(bss_00982A20);
constexpr auto kLevelCap = NFS_DATA_LOCATION(bss_00982C3C);
constexpr auto kLevelGate = NFS_DATA_LOCATION(data_00901830);
constexpr auto kViewRoot = NFS_DATA_LOCATION(bss_00919650);
constexpr auto kScaleFloor = NFS_DATA_LOCATION(data_008FAE50);
constexpr auto kNearLimit = NFS_DATA_LOCATION(data_008FAE58);
constexpr auto kMidLimit = NFS_DATA_LOCATION(data_008FAE5C);
constexpr auto kFarLimit = NFS_DATA_LOCATION(data_008FAE60);
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);

unsigned KindKey(int kind, void* owner, const void* frame) {
    return static_cast<unsigned>(::nfs::render::EffectDrawQueue::BoundsDepthKey(
        kind, static_cast<const float*>(owner), frame));
}

// The far end of the 0x0045ED20 relay: three cdecl arguments, result first.
//
// `result` must have room for FOUR floats, not three. Behind 0x006BD940 is an
// import -- `D3DXVec3Transform` of d3dx9_26.dll, through the thunk at
// 0x007E7D6A and the slot at 0x008904B8 -- and it answers with a
// `D3DXVECTOR4`: it writes sixteen bytes and puts 1.0f in the fourth. Given a
// three-float local it writes the fourth over whatever the compiler put next,
// and what GCC puts next is a spilled callee-saved register. That is how it
// showed: `EmitMesh_6c9860` had ebx spilled four bytes past the buffer, came
// back with 0x3F800000 in it, and the game faulted at 0x006D7EC1 reading
// 0x3F800034 -- inside speed.exe, eighty bytes away from any code of ours.
using PlaceFn = void* (float* result, const void* matrix, const float* point);
void PlacePoint(float* result, const void* matrix, const float* point) {
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(result, matrix, point);
}

// The byte table at 0x006DFE94 (and its three copies, byte for byte the
// same): the passes that carry a level are 0, 1, 3, 4, 5 and 18.  Anything
// past 0x12 never reaches the table at all.
bool PassTakesLevel(unsigned pass) {
    if (pass > 0x12u) {
        return false;
    }
    return pass == 0u || pass == 1u || pass == 3u || pass == 4u ||
           pass == 5u || pass == 18u;
}

// Folds the five dependency links at +0x24..+0x34 into the record's sort key
// and clears the key's top byte, which the pass index goes into afterwards.
void FoldDependencies(void* record) {
    At<unsigned>(record, 0x38) = 0u;

    void* const first = At<void*>(record, 0x24);
    if (first != nullptr) {
        At<unsigned>(record, 0x38) = Read<unsigned>(first, 0x24);
    }
    void* const second = At<void*>(record, 0x28);
    if (second != nullptr) {
        At<unsigned>(record, 0x38) =
            (At<unsigned>(record, 0x38) << 1) ^ Read<unsigned>(second, 0x24);
    }
    void* const third = At<void*>(record, 0x2c);
    if (third != nullptr) {
        At<unsigned>(record, 0x38) =
            (At<unsigned>(record, 0x38) << 1) ^ Read<unsigned>(third, 0x24);
    }
    void* const fourth = At<void*>(record, 0x30);
    if (fourth != nullptr) {
        At<unsigned>(record, 0x38) =
            (At<unsigned>(record, 0x38) << 1) ^ Read<unsigned>(fourth, 0x24);
    }
    void* const fifth = At<void*>(record, 0x34);
    if (fifth != nullptr) {
        At<unsigned>(record, 0x38) =
            (At<unsigned>(record, 0x38) << 1) ^ Read<unsigned>(fifth, 0x24);
    }

    At<unsigned>(record, 0x38) ^= At<unsigned>(record, 0x0c);
    At<unsigned char>(record, 0x3b) = 0u;
}

// Works the level of detail out and gives back the pass index raised by
// thirty one for every level step.  `box` is six floats: the low corner then
// the high one.
unsigned ChooseLevel(void* record, void* view, const void* box,
                     const void* frame, unsigned pass) {
    if (Read<int>(Global<void*>(NFS_LOCATION_ADDRESS(kPassState)), 4) != 1) {
        return pass;
    }
    if (!PassTakesLevel(pass)) {
        return pass;
    }
    if (Global<int>(NFS_LOCATION_ADDRESS(kLevelGate)) <= 0) {
        At<int>(record, 0x3c) = 0;
        return pass;
    }

    float lowest[3];
    float highest[3];
    lowest[0] = Read<float>(box, 0x00);
    lowest[1] = Read<float>(box, 0x04);
    lowest[2] = Read<float>(box, 0x08);
    highest[0] = Read<float>(box, 0x0c);
    highest[1] = Read<float>(box, 0x10);
    highest[2] = Read<float>(box, 0x14);
    math::TransformBoundsInPlace(frame, lowest, highest);

    const float half = Global<float>(NFS_LOCATION_ADDRESS(kHalf));
    float middle[3];
    middle[0] = (highest[0] + lowest[0]) * half;
    middle[1] = (highest[1] + lowest[1]) * half;
    middle[2] = (highest[2] + lowest[2]) * half;

    float placed[4];
    PlacePoint(placed,
               reinterpret_cast<const unsigned char*>(reinterpret_cast<::nfs::copy::Bss_00919650*>(NFS_LOCATION_ADDRESS(kViewRoot))->field_00) +
                   0x80,
               middle);
    const float depth = placed[2];

    if (PublishedRenderPass().effectLevel <= Global<float>(NFS_LOCATION_ADDRESS(kScaleFloor))) {
        At<int>(record, 0x3c) = 0;
        return pass;
    }
    if (depth > Global<float>(NFS_LOCATION_ADDRESS(kFarLimit))) {
        At<int>(record, 0x3c) = 0;
        return pass;
    }

    if (depth > Global<float>(NFS_LOCATION_ADDRESS(kNearLimit))) {
        const int carried = At<int>(view, 0x38);
        if (depth < Global<float>(NFS_LOCATION_ADDRESS(kMidLimit))) {
            int level = Global<int>(NFS_LOCATION_ADDRESS(kLevelCap)) - 1;
            if (carried < level) {
                level = carried;
            }
            At<int>(record, 0x3c) = level;
            if (level <= 1) {
                level = 1;
            }
            At<int>(record, 0x3c) = level;
        } else {
            int level = Global<int>(NFS_LOCATION_ADDRESS(kLevelCap)) - 2;
            if (carried < level) {
                level = carried;
            }
            At<int>(record, 0x3c) = level;
            if (level <= 1) {
                level = 1;
            }
            At<int>(record, 0x3c) = level;
            if (Read<int>(At<void*>(record, 0x10), 4) != 4) {
                At<float>(record, 0x40) = depth;
            }
        }
    } else if (depth <= Global<float>(NFS_LOCATION_ADDRESS(kNearLimit))) {
        // The original asks the same question twice; only a value comparing
        // unordered can answer differently, and it skips this arm both times.
        int level = At<int>(view, 0x38);
        const int cap = Global<int>(NFS_LOCATION_ADDRESS(kLevelCap));
        if (cap < level) {
            level = cap;
        }
        At<int>(record, 0x3c) = level;
    }

    return pass + static_cast<unsigned>(At<int>(record, 0x3c)) * 31u;
}

}  // namespace

// The original reloads the table and index between the two stores.
void EffectDrawQueue::PublishKey(void* record, unsigned key) {
    volatile SortKeyStorage& keys = SortKeys();
    volatile int& count = PendingCounts().records;
    unsigned char* const table = keys.begin;
    At<unsigned>(record, 0x38) = key;
    const int index = count;
    *reinterpret_cast<int*>(table + index * 8) = index;
    *reinterpret_cast<unsigned*>(keys.begin + count * 8 + 4) = key;
}

// Only the two indexed paths count batches.
void EffectDrawQueue::CountBatch() {
    if (BatchMarker() == -1) {
        BatchMarker() = 0;
        PendingCounts().batches = 1;
    } else {
        ++PendingCounts().batches;
    }
}

EffectDrawRecord* EffectDrawQueue::Records() {
    // The original first row starts eight bytes past a 16-byte boundary.
    struct alignas(16) Storage {
        unsigned char alignmentPrefix[8];
        EffectDrawRecord rows[RecordCapacity];
    };
    static_assert(offsetof(Storage, rows) == 8);
    static constinit Storage storage{};
    return storage.rows;
}

// 0x006DFB60, 812 bytes.  Ten cdecl arguments; the flag byte comes in as the
// last of them, the five links as an array, and the weight from the owner's
// +0x5C.  Kind field 0; keeps the batch count.
void EffectDrawQueue::AppendIndexed(void* owner, void* detail, unsigned seed,
                             void* view, void* frame, void* fifth, void* sixth,
                             void* seventh, void* const* links, char flag) {
    if (PendingCounts().records >= RecordCapacity) {
        return;
    }
    void* const record =
        ::nfs::Opaque(Records()) + PendingCounts().records;

    At<void*>(record, 0x08) = detail;
    At<void*>(record, 0x00) = owner;
    At<unsigned>(record, 0x0c) = seed;
    At<void*>(record, 0x18) = sixth;
    At<void*>(record, 0x14) = fifth;
    At<void*>(record, 0x1c) = frame;
    At<void*>(record, 0x10) = view;
    At<void*>(record, 0x20) = seventh;
    At<unsigned>(record, 0x40) = 0xbf800000u;
    At<int>(record, 0x04) = 0;
    At<int>(record, 0x3c) = 0;
    At<void*>(record, 0x24) = links[0];
    At<void*>(record, 0x28) = links[1];
    At<void*>(record, 0x2c) = links[2];
    At<void*>(record, 0x30) = links[3];
    At<void*>(record, 0x34) = links[4];

    unsigned key;
    if (Read<unsigned char>(links[0], 0x54) == 2u) {
        key = KindKey(At<int>(record, 0x04), At<void*>(record, 0x00), frame) |
              0x80000000u;
    } else if (flag != 0) {
        key = static_cast<unsigned>(static_cast<int>(flag)) | 0x80000000u;
    } else {
        FoldDependencies(record);
        const unsigned pass =
            ChooseLevel(record, view, owner, frame, At<unsigned>(view, 0x04));
        key = At<unsigned>(record, 0x38) | (pass << 24);
    }

    PublishKey(record, key);
    CountBatch();
    PendingCounts().weight += Read<int>(owner, 0x5c);
    ++PendingCounts().records;
}

// 0x006DFEB0, 808 bytes.  Eight arguments, kind field 1, weight from the
// owner's +0x00, no batch count.
void EffectDrawQueue::AppendImmediate(void* owner, unsigned seed, void* view,
                               void* frame, void* fifth, void* sixth,
                               void* const* links, char flag) {
    if (PendingCounts().records >= RecordCapacity) {
        return;
    }
    void* const record =
        ::nfs::Opaque(Records()) + PendingCounts().records;

    At<unsigned>(record, 0x0c) = seed;
    At<void*>(record, 0x14) = fifth;
    At<void*>(record, 0x18) = sixth;
    At<void*>(record, 0x00) = owner;
    At<int>(record, 0x04) = 1;
    At<void*>(record, 0x1c) = frame;
    At<void*>(record, 0x10) = view;
    At<unsigned>(record, 0x40) = 0xbf800000u;
    At<int>(record, 0x08) = 0;
    At<int>(record, 0x20) = 0;
    At<int>(record, 0x3c) = 0;
    At<void*>(record, 0x24) = links[0];
    At<void*>(record, 0x28) = links[1];
    At<void*>(record, 0x2c) = links[2];
    At<void*>(record, 0x30) = links[3];
    At<void*>(record, 0x34) = links[4];

    unsigned key;
    if (Read<unsigned char>(links[0], 0x54) == 2u) {
        key = KindKey(At<int>(record, 0x04), At<void*>(record, 0x00), frame) |
              0x80000000u;
    } else if (flag != 0) {
        key = static_cast<unsigned>(static_cast<int>(flag)) | 0x80000000u;
    } else {
        FoldDependencies(record);
        const unsigned pass =
            ChooseLevel(record, view, owner, frame, At<unsigned>(view, 0x04));
        key = At<unsigned>(record, 0x38) | (pass << 24);
    }

    PublishKey(record, key);
    PendingCounts().weight += Read<int>(owner, 0x00);
    ++PendingCounts().records;
}

// 0x006E0770, 804 bytes.  Seven arguments; there is no link array here, the
// one object at the fourth argument fills all five link slots, and the flag
// byte is that object's +0x51 taken only when its +0x54 is not zero.  Kind
// field 1, weight from the owner's +0x00, no batch count.
void EffectDrawQueue::AppendImmediateWithTexture(void* owner, unsigned seed, void* view,
                                void* link, void* frame, void* sixth,
                                void* seventh) {
    char flag = 0;
    if (Read<unsigned char>(link, 0x54) != 0u) {
        flag = Read<char>(link, 0x51);
    }

    if (PendingCounts().records >= RecordCapacity) {
        return;
    }
    void* const record =
        ::nfs::Opaque(Records()) + PendingCounts().records;

    At<unsigned>(record, 0x0c) = seed;
    At<void*>(record, 0x14) = sixth;
    At<void*>(record, 0x18) = seventh;
    At<void*>(record, 0x00) = owner;
    At<int>(record, 0x04) = 1;
    At<int>(record, 0x08) = 0;
    At<void*>(record, 0x1c) = frame;
    At<void*>(record, 0x10) = view;
    At<int>(record, 0x20) = 0;
    At<int>(record, 0x3c) = 0;
    At<unsigned>(record, 0x40) = 0xbf800000u;
    At<void*>(record, 0x24) = link;
    At<void*>(record, 0x28) = link;
    At<void*>(record, 0x2c) = link;
    At<void*>(record, 0x30) = link;
    At<void*>(record, 0x34) = link;

    unsigned key;
    if (Read<unsigned char>(link, 0x54) == 2u) {
        key = KindKey(At<int>(record, 0x04), At<void*>(record, 0x00), frame) |
              0x80000000u;
    } else if (flag != 0) {
        key = static_cast<unsigned>(static_cast<int>(flag)) | 0x80000000u;
    } else {
        FoldDependencies(record);
        const unsigned pass =
            ChooseLevel(record, view, owner, frame, At<unsigned>(view, 0x04));
        key = At<unsigned>(record, 0x38) | (pass << 24);
    }

    PublishKey(record, key);
    PendingCounts().weight += Read<int>(owner, 0x00);
    ++PendingCounts().records;
}

// 0x006E0AB0, 844 bytes.  Nine arguments; the flag byte is the first link's
// +0x51 without any gate on +0x54.  Kind field 0, weight from the owner's
// +0x5C, keeps the batch count.
void EffectDrawQueue::AppendIndexedFromTextures(void* owner, void* detail, unsigned seed,
                              void* view, void* const* links, void* frame,
                              void* seventh, void* eighth, void* ninth) {
    const char raw = Read<char>(links[0], 0x51);
    char flag = 0;
    if (raw != 0) {
        flag = raw;
    }

    if (PendingCounts().records >= RecordCapacity) {
        return;
    }
    void* const record =
        ::nfs::Opaque(Records()) + PendingCounts().records;

    At<void*>(record, 0x00) = owner;
    At<void*>(record, 0x08) = detail;
    At<unsigned>(record, 0x0c) = seed;
    At<void*>(record, 0x14) = seventh;
    At<void*>(record, 0x18) = eighth;
    At<int>(record, 0x04) = 0;
    At<void*>(record, 0x1c) = frame;
    At<void*>(record, 0x10) = view;
    At<void*>(record, 0x20) = ninth;
    At<int>(record, 0x3c) = 0;
    At<unsigned>(record, 0x40) = 0xbf800000u;
    At<void*>(record, 0x24) = links[0];
    At<void*>(record, 0x28) = links[1];
    At<void*>(record, 0x2c) = links[2];
    At<void*>(record, 0x30) = links[3];
    At<void*>(record, 0x34) = links[4];

    unsigned key;
    if (Read<unsigned char>(links[0], 0x54) == 2u) {
        key = KindKey(At<int>(record, 0x04), At<void*>(record, 0x00), frame) |
              0x80000000u;
    } else if (flag != 0) {
        key = static_cast<unsigned>(static_cast<int>(flag)) | 0x80000000u;
    } else {
        FoldDependencies(record);
        const unsigned pass =
            ChooseLevel(record, view, owner, frame, At<unsigned>(view, 0x04));
        key = At<unsigned>(record, 0x38) | (pass << 24);
    }

    PublishKey(record, key);
    CountBatch();
    PendingCounts().weight += Read<int>(owner, 0x5c);
    ++PendingCounts().records;
}

// 0x006C7030, 728 bytes.  The fifth spelling of the draw-record form, and the
// only one that fills a record it is handed rather than the next slot of the
// global list: thiscall with eleven stack arguments (`ret 0x2C`), no publish
// into the sort array, and the finished key given back in eax.
unsigned EffectDrawRecord::Configure(void* owner, int kind,
                                            void* third, unsigned seed,
                                            void* view, void* frame,
                                            void* seventh, void* eighth,
                                            void* ninth, void* const* links,
                                            char flag) {
    void* const record = this;
    At<int>(record, 0x04) = kind;
    At<unsigned>(record, 0x0c) = seed;
    At<void*>(record, 0x08) = third;
    At<void*>(record, 0x18) = eighth;
    At<void*>(record, 0x14) = seventh;
    At<void*>(record, 0x20) = ninth;
    At<void*>(record, 0x00) = owner;
    At<void*>(record, 0x1c) = frame;
    At<unsigned>(record, 0x40) = 0xbf800000u;
    At<void*>(record, 0x10) = view;
    At<int>(record, 0x3c) = 0;
    At<void*>(record, 0x24) = links[0];
    At<void*>(record, 0x28) = links[1];
    At<void*>(record, 0x2c) = links[2];
    At<void*>(record, 0x30) = links[3];
    At<void*>(record, 0x34) = links[4];

    if (Read<unsigned char>(links[0], 0x54) == 2u) {
        const unsigned key =
            KindKey(At<int>(record, 0x04), At<void*>(record, 0x00), frame) |
            0x80000000u;
        At<unsigned>(record, 0x38) = key;
        return key;
    }
    if (flag != 0) {
        const unsigned key =
            static_cast<unsigned>(static_cast<int>(flag)) | 0x80000000u;
        At<unsigned>(record, 0x38) = key;
        return key;
    }

    FoldDependencies(record);
    const unsigned pass =
        ChooseLevel(record, view, owner, frame, At<unsigned>(view, 0x04));
    const unsigned key = At<unsigned>(record, 0x38) | (pass << 24);
    At<unsigned>(record, 0x38) = key;
    return key;
}


}  // namespace nfs::render

namespace nfs::sweep29 {
void AddDrawRecordTen_6dfb60(void* owner, void* detail, unsigned seed,
    void* view, void* frame, void* fifth, void* sixth, void* seventh,
    void* const* links, char flag) {
    render::EffectDrawQueue::AppendIndexed(owner, detail, seed, view, frame,
        fifth, sixth, seventh, links, flag);
}
void AddDrawRecordEight_6dfeb0(void* owner, unsigned seed, void* view,
    void* frame, void* fifth, void* sixth, void* const* links, char flag) {
    render::EffectDrawQueue::AppendImmediate(owner, seed, view, frame,
        fifth, sixth, links, flag);
}
void AddDrawRecordSingle_6e0770(void* owner, unsigned seed, void* view,
    void* link, void* frame, void* sixth, void* seventh) {
    render::EffectDrawQueue::AppendImmediateWithTexture(owner, seed, view,
        link, frame, sixth, seventh);
}
void AddDrawRecordNine_6e0ab0(void* owner, void* detail, unsigned seed,
    void* view, void* const* links, void* frame, void* seventh,
    void* eighth, void* ninth) {
    render::EffectDrawQueue::AppendIndexedFromTextures(owner, detail, seed,
        view, links, frame, seventh, eighth, ninth);
}
unsigned NFS_THISCALL FillDrawRecord_6c7030(void* record, void* owner, int kind,
    void* third, unsigned seed, void* view, void* frame, void* seventh,
    void* eighth, void* ninth, void* const* links, char flag) {
    return static_cast<render::EffectDrawRecord*>(record)->Configure(owner,
        kind, third, seed, view, frame, seventh, eighth, ninth, links, flag);
}
}  // namespace nfs::sweep29

NFS_BIND_CODE(0x006c7030, nfs::sweep29::FillDrawRecord_6c7030);
NFS_DIAGNOSTIC_CODE(0x006c7030, nfs::sweep29::FillDrawRecord_6c7030);
NFS_BIND_CODE(0x006dfb60, nfs::sweep29::AddDrawRecordTen_6dfb60);
NFS_DIAGNOSTIC_CODE(0x006dfb60, nfs::sweep29::AddDrawRecordTen_6dfb60);
NFS_BIND_CODE(0x006dfeb0, nfs::sweep29::AddDrawRecordEight_6dfeb0);
NFS_DIAGNOSTIC_CODE(0x006dfeb0, nfs::sweep29::AddDrawRecordEight_6dfeb0);
NFS_BIND_CODE(0x006e0770, nfs::sweep29::AddDrawRecordSingle_6e0770);
NFS_DIAGNOSTIC_CODE(0x006e0770, nfs::sweep29::AddDrawRecordSingle_6e0770);
NFS_BIND_CODE(0x006e0ab0, nfs::sweep29::AddDrawRecordNine_6e0ab0);
NFS_DIAGNOSTIC_CODE(0x006e0ab0, nfs::sweep29::AddDrawRecordNine_6e0ab0);
