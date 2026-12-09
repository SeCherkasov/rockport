#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/original_data/scenery_effect_slots.h"
#include "game/world/scenery/scenery_camera_position.h"
#include "game/runtime/locale/name_text.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/world/scenery/visible_section_user_info.h"
#include "game/world/streaming/streamed_member_buckets.h"
#include "game/world/streaming/track_streamer_reservations.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/streaming/track_streamer_region.h"
#include "game/string/locale/text.h"
#include "game/file/archives/resource_file.h"
#include "game/world/scenery/tree_cull.h"
#include "game/world/scenery/prepared_leaf.h"
#include "platform/fixed_task_pool.h"
#include <atomic>
#include "platform/win32/render_fp_environment.h"
#include "core/field.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamersection.h"

#include "game/world/legacy/visiblesectionmanager.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void LoadPrecullerBooBooScript_728a30(const char* path, int reset);
void NFS_THISCALL ScenerySectionHeader_DrawAScenery(void* self, int leaf, void* listener, int state);
}  // namespace nfs::world



// The run of plain bodies from 0x00728620 to 0x0072B730, the bookkeeping half
// of the world streamer and of the trigger lists that hang off it.
//
// Four shapes carry most of it. The first is the intrusive circular list whose
// head is a field of the owner and whose sentinel is the field's own address:
// every "find" here walks `node = *node` until it comes back to the head and
// answers with the node or with null. The second is the packed set of signed
// words -- a count in front, the words right behind it -- which is added to and
// scanned in place. The third is the region tree: a node carries a box at +0x00
// and +0x0C, a child count at +0x18 and that many signed words at +0x1A, where
// a non-negative word names a leaf to report and a negative one names another
// node at [self+0x28] - word*36. 0x00729760 walks it by recursion and
// 0x00729640 walks the same tree with its own stack in its frame. The fourth is
// the chunk reader: a tagged blob whose sections are visited in order, each one
// rounded up to sixteen bytes.
//
// Where the far side is already ours it is called by name and the declaration
// below is the definition's head copied word for word, so that a convention
// drifting apart between the two links is a build error rather than a wrong
// call. Where it is still the game's the address is used with the convention
// its disassembly shows.

namespace nfs::math {
int PointInsideGrownRange(const float* low, const float* high,
                          const float* point, float margin);
bool NFS_REGPARM3 PointInsideRing(const void* point, int, int count,
                                  const void* ring);
void NormaliseThree(float* result, const float* source);
long double Distance3(const float* a, const float* b);
}  // namespace nfs::math

namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
unsigned Length(const char* text);
}  // namespace nfs::str


namespace nfs::world {
int NFS_THISCALL AskAboutPair_723f00(void* self, void* holder);
}  // namespace nfs::world


namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A literal the instruction stream reaches through .rdata rather than as an
// immediate; taking it from the original's address keeps the two sides on the
// same bits and keeps make consts able to see the reference.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// One instruction rather than sqrtf: the library call would set errno and the
// original sets nothing.
inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// ------------------------------------------------------- the far side ------

// 0x00728850, thiscall with one stack argument. It writes the combined
// flags word through EDX and leaves its masked upper half in EAX, which
// 0x00728920 passes on. Notify forwards the low word of the physical register-pair reply.
unsigned NFS_THISCALL TouchEntry(void* self, void* owner) {
    return static_cast<unsigned>(
        ::nfs::CodeAt<unsigned long long NFS_THISCALL(void*, void*)>(0x00728850u)(
            self, owner));
}

// 0x00728A30, cdecl with two stack arguments: reads the named script.
void ReadScript(const char* path, int reset) {
    ::nfs::Named<void(const char*, int)>(&::nfs::world::LoadPrecullerBooBooScript_728a30)(path, reset);
}

// 0x00729120, thiscall with three stack arguments: report one leaf of the
// region tree to the listener. Ours since the batch of 15 September --
// src/game/world/legacy/reportleaf.cpp -- so the address is `CodeAt`.
void NFS_THISCALL ReportLeaf(void* self, int leaf, void* listener, int state) {
    ::nfs::Named<void NFS_THISCALL(void*, int, void*, int)>(&::nfs::world::ScenerySectionHeader_DrawAScenery)(
        self, leaf, listener, state);
}

unsigned ClassifyFrustumBox(void* frustum, const void* low, const void* high) {
    auto* const view = static_cast<::nfs::render::SceneView*>(frustum);
    return static_cast<unsigned>(view->ClassifyBounds(low, high, nullptr));
}

// 0x004FC780, cdecl. Claims the next slot of the fixed table of 0x32 markers
// and answers with it, or with null when the table is full.
void* ClaimMarker(int kind) {
    return ::nfs::CodeAt<void*(int)>(0x004fc780u)(kind);
}

// 0x006BE940, thiscall with two stack arguments: writes three floats derived
// from the position into the buffer. The buffer is taken as raw words here
// because the caller copies two of them onward without looking at them.
void NFS_THISCALL ProjectPosition(void* self, void* result,
                                  const float* position) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, const float*)>(0x006be940u)(
        self, result, position);
}

// 0x00462830, thiscall with one stack argument: sorts the list with the
// comparator whose address it is given.
void NFS_THISCALL SortList(void* list, unsigned comparator) {
    ::nfs::CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x00462830u)(list,
                                                                comparator);
}

// 0x007E66E0 and 0x007E6630, the CRT's bounded and unbounded string compares.
// Both use typed locale-text owners; OriginalAt would re-enter our binding.
int CompareBounded(const char* left, const char* right, unsigned count) {
    return ::nfs::runtime::LocaleNameText::ComparePrefix(left, right,
                                                             count);
}

int CompareWhole(const char* left, const char* right) {
    return ::nfs::str::LocaleText::CompareIgnoringCase(left, right);
}

// 0x00725410, thiscall with one stack argument: the counterpart of
// world/eventmanager.cpp's ClearListed_7254F0. It is ours now, and reached
// by address so that the call lands on whatever stands there.

// The two coordinates of the grid cell packed into one index, as the three
// bodies at 0x00728940, 0x00728990 and 0x007289E0 compute it: y first, then x,
// each truncated toward zero by 0x007C4B80, divided by 32 and kept to seven
// bits, with y in the high seven of the fourteen.
int GridIndex(const float* point) {
    const int down = static_cast<int>(point[1]);
    const int across = static_cast<int>(point[0]);
    return (((down >> 5) & 0x7f) << 7) + ((across >> 5) & 0x7f);
}

}  // namespace

// ------------------------------------------------- the streamer's frame -----

// 0x007287F0. Follow the chain that turns a slot of the table at 0x009A3A64 --
// six bytes each, two words -- into the field at +0x44 of a node, and answer
// with zero the moment any link is missing. The original tests each computed
// address for zero as well as each loaded pointer, and both tests are kept.
unsigned Lookup_7287f0(int slot) {
    if (slot < 0) {
        return 0;
    }
    if (slot >= Global<int>(NFS_AT(bss_009A3A68))) {
        return 0;
    }
    const unsigned entry =
        reinterpret_cast<unsigned>(NFS_OBJ(sceneryRecordTable)) + static_cast<unsigned>(slot) * 6u;
    if (entry == 0) {
        return 0;
    }
    const unsigned owner = Global<unsigned>(
        VisibleSectionManager::Shared().SectionSlotAddress(static_cast<unsigned>(Global<short>(entry))));
    if (owner == 0) {
        return 0;
    }
    const unsigned holder = Global<unsigned>(owner + 0x4u);
    if (holder == 0) {
        return 0;
    }
    const unsigned record =
        Global<unsigned>(holder + 0x20u) +
        (static_cast<unsigned>(Global<short>(entry + 0x2u)) << 6);
    if (record == 0) {
        return 0;
    }
    const unsigned node =
        Global<unsigned>(holder + 0x18u) +
        static_cast<unsigned>(Global<short>(record + 0x3eu)) * 72u;
    if (node == 0) {
        return 0;
    }
    return Global<unsigned>(node + 0x44u);
}

// 0x00728920. The same table walked from a word held in the object itself, and
// the entry handed to 0x00728850. Its answer passes through: ten callers reach
// this, and what the original leaves in eax on the short path is a zero.
unsigned NFS_THISCALL Notify_728920(void* self) {
    void* const owner = Global<void*>(
        VisibleSectionManager::Shared().SectionSlotAddress(static_cast<unsigned>(At<short>(self, 0x0))));
    if (owner == nullptr) {
        return 0;
    }
    void* const holder = At<void*>(owner, 0x4);
    if (holder == nullptr) {
        return 0;
    }
    return TouchEntry(self, holder);
}

// ------------------------------------------------------ the cell grid -------

// 0x00728940, 0x00728990 and 0x007289E0: set, clear and test one bit of the
// bitmap the object is. The index is the packed cell of the point; the byte is
// index/8 into the object and the bit is index%8. The clearing mask is written
// as the original computes it -- 0xFF minus the bit, not its complement --
// because that is what the instruction stream carries.
void NFS_THISCALL SetGridBit_728940(void* self, const float* point) {
    const int index = GridIndex(point);
    const unsigned char bit = static_cast<unsigned char>(1u << (index & 7));
    unsigned char& cell =
        At<unsigned char>(self, static_cast<unsigned>(index >> 3));
    cell = static_cast<unsigned char>(cell | bit);
}

void NFS_THISCALL ClearGridBit_728990(void* self, const float* point) {
    const int index = GridIndex(point);
    const unsigned char bit = static_cast<unsigned char>(1u << (index & 7));
    unsigned char& cell =
        At<unsigned char>(self, static_cast<unsigned>(index >> 3));
    cell = static_cast<unsigned char>(cell &
                                      static_cast<unsigned char>(0xff - bit));
}

bool NFS_THISCALL TestGridBit_7289e0(void* self, const float* point) {
    const int index = GridIndex(point);
    const unsigned char bit = static_cast<unsigned char>(1u << (index & 7));
    return (At<unsigned char>(self, static_cast<unsigned>(index >> 3)) & bit) !=
           0;
}

// 0x00728BF0. The one script this reader is asked for by name, with the reset
// flag set. The path is the literal at 0x008B2AB4.
void LoadPrecullerBooBooScripts() {
    ReadScript(reinterpret_cast<const char*>(NFS_AT(rdata_008B2AB4)), 1);
}

// ------------------------------------------------------- chunk reading ------

// 0x00728C00. Walk the sections of a chunk tagged 0x00034109 and append each
// one to the list whose sentinel is 0x009AB24C, tail pointer at 0x009AB250. A
// section starts eight bytes in, its length comes from the word at +0x0E
// doubled, and the step is that plus 0x17 rounded down to four -- the original
// rounds up to four by adding 0x17 rather than 0x13 and truncating, and both
// numbers are kept as they stand. Anything else tagged is refused.
int LinkChunk_728c00(void* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x34109u) {
        return 0;
    }
    const int total = At<int>(chunk, 0x4);
    int offset = 0;
    while (offset < total) {
        void* const tail = NFS_OBJ(bss_009AB24C, .field_04);
        unsigned char* const node =
            static_cast<unsigned char*>(chunk) + offset + 0x8;
        At<void*>(tail, 0x0) = node;
        NFS_OBJ(bss_009AB24C, .field_04) = node;
        At<void*>(node, 0x4) = tail;
        At<unsigned>(node, 0x0) = NFS_AT(bss_009AB24C);
        offset += (At<short>(node, 0xe) * 2 + 0x17) & ~3;
    }
    return 1;
}

// 0x00728C90. Over every owner of the list at 0x009AA478 and every one of its
// entries of 0x48 bytes from +0x18, find the entry whose holder at +0x28 names
// the key at its own +0x08. The entry is the answer, not the holder.
void* FindSceneryInfo(void* key) {
    void* owner = NFS_OBJ(bss_009AA478, .field_00);
    while (owner != reinterpret_cast<void*>(NFS_AT(bss_009AA478))) {
        const int count = At<int>(owner, 0x1c);
        if (count > 0) {
            unsigned char* entry = At<unsigned char*>(owner, 0x18);
            for (int index = 0; index < count; ++index) {
                void* const holder = At<void*>(entry, 0x28);
                if (holder != nullptr && At<void*>(holder, 0x8) == key) {
                    return entry;
                }
                entry += 0x48;
            }
        }
        owner = At<void*>(owner, 0x0);
    }
    return nullptr;
}

// 0x00728CE0. The same question over the other array of the same owners: the
// entries of 0x40 bytes from +0x20, each of which names by the word at +0x3E a
// node of 72 bytes in the array at +0x18, and it is the node that carries the
// holder. The answer is still the entry.
void* FindSceneryInstance(void* key) {
    void* owner = NFS_OBJ(bss_009AA478, .field_00);
    while (owner != reinterpret_cast<void*>(NFS_AT(bss_009AA478))) {
        const int count = At<int>(owner, 0x24);
        if (count > 0) {
            unsigned char* const nodes = At<unsigned char*>(owner, 0x18);
            unsigned char* entry = At<unsigned char*>(owner, 0x20);
            for (int index = 0; index < count; ++index) {
                unsigned char* const node =
                    nodes + static_cast<unsigned>(At<short>(entry, 0x3e)) * 72u;
                void* const holder = At<void*>(node, 0x28);
                if (holder != nullptr && At<void*>(holder, 0x8) == key) {
                    return entry;
                }
                entry += 0x40;
            }
        }
        owner = At<void*>(owner, 0x0);
    }
    return nullptr;
}

// 0x00729060. How much of the object's cone the point at `point` fills, as a
// small integer. The offset from the cone's origin at +0xA0 is projected onto
// the axis at +0xB0; when that projection is below minus `radius` the point is
// behind the cone and the answer is zero. Otherwise the distance is written out
// through `length`, and the answer is the value at +0xC0 scaled down by
// radius/(distance - radius) once that difference has grown past the radius.
//
// Both comparisons are the original's way round: the first rejects only when
// minus the radius is strictly above the projection, the second scales only
// once the difference has grown strictly past the radius -- near the cone the
// full value is handed back whole, and it is the far side that falls off. This
// was written the other way round and cost thirteen steps of bisecting on
// 31 August: inverted, every region inside twice the radius came back with
// radius/beyond above one, or negative once the distance fell under the radius,
// and the near ground rendered black to a hard line at the flip. The three sums
// are associated as the coprocessor stack associates them.
// Preserve the original wide projection and square root, then the FLOAT
// spill of (distance - radius) before both comparison and division. Keeping
// that value in excess precision changes ordinary fractional integer scores.
// The CRT conversion also retains its 64-bit intermediate and x87 effects.
__attribute__((naked)) int Measure_729060([[maybe_unused]] void* cone,
                                        [[maybe_unused]] const float* point,
                                        [[maybe_unused]] float radius,
                                        [[maybe_unused]] float* length) {
    __asm__ volatile(
        ".byte 0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf0, 0x83, 0xec, 0x10, 0x8b, 0x4d, 0x8, 0x8b, 0x45, 0xc, 0xd9\n\t"
        ".byte 0x0, 0xd8, 0xa1, 0xa0, 0x0, 0x0, 0x0, 0xd9, 0x40, 0x4, 0xd8, 0xa1, 0xa4, 0x0, 0x0, 0x0\n\t"
        ".byte 0xd9, 0x40, 0x8, 0xd8, 0xa1, 0xa8, 0x0, 0x0, 0x0, 0xd9, 0xc0, 0xd8, 0x89, 0xb8, 0x0, 0x0\n\t"
        ".byte 0x0, 0xd9, 0xc2, 0xd8, 0x89, 0xb4, 0x0, 0x0, 0x0, 0xde, 0xc1, 0xd9, 0xc3, 0xd8, 0x89, 0xb0\n\t"
        ".byte 0x0, 0x0, 0x0, 0xde, 0xc1, 0xd9, 0x45, 0x10, 0xd9, 0xe0, 0xde, 0xd9, 0xdf, 0xe0, 0xf6, 0xc4\n\t"
        ".byte 0x41, 0x75, 0xc, 0xdd, 0xd8, 0x33, 0xc0, 0xdd, 0xd8, 0xdd, 0xd8, 0x8b, 0xe5, 0x5d, 0xc3, 0xd9\n\t"
        ".byte 0xc2, 0x8b, 0x45, 0x14, 0xde, 0xcb, 0xd9, 0xc0, 0xd8, 0xc9, 0xde, 0xc3, 0xd9, 0xc1, 0xd8, 0xca\n\t"
        ".byte 0xde, 0xc3, 0xd9, 0xca, 0xd9, 0xfa, 0xdd, 0xda, 0xdd, 0xd8, 0xd9, 0xc0, 0xd9, 0x18, 0xd8, 0x65\n\t"
        ".byte 0x10, 0xd9, 0x5c, 0x24, 0xc, 0xd9, 0x81, 0xc0, 0x0, 0x0, 0x0, 0xd9, 0x44, 0x24, 0xc, 0xd8\n\t"
        ".byte 0x5d, 0x10, 0xdf, 0xe0, 0xf6, 0xc4, 0x41, 0x75, 0xf, 0xdd, 0xd8, 0xd9, 0x45, 0x10, 0xd8, 0x74\n\t"
        ".byte 0x24, 0xc, 0xd8, 0x89, 0xc0, 0x0, 0x0, 0x0, 0xe8\n\t"
        ".long " NFS_ASM_TRUNCATE_X87 " - . - 4\n\t"
        ".byte 0x8b, 0xe5, 0x5d, 0xc3\n\t"
    );
    __builtin_unreachable();
}

// ---------------------------------------------------- the region tree -------

// 0x00729600. Ask the listener whether it wants this pair at all and, if it
// does, report every leaf the object holds. The count at +0x24 is re-read on
// every turn.
void NFS_THISCALL NotifyAll_729600(void* self, void* listener) {
    if (world::AskAboutPair_723f00(self, listener) == 0) {
        return;
    }
    int leaf = 0;
    while (leaf < At<int>(self, 0x24)) {
        ReportLeaf(self, leaf, listener, 1);
        ++leaf;
    }
}

// 0x00729640. Walk the region tree from the root at +0x28 with the stack the
// original keeps in its own frame: a run of node pointers and a run of state
// bytes, pushed and popped together. A node whose state is exactly one is put
// to the frustum, and the low byte of that answer becomes the state its
// children inherit -- the original narrows it to a byte here, where the
// recursive twin below keeps the whole word.
//
// A child word is a leaf when it is not negative and another node when it is;
// the node's address is [self+0x28] minus the word times 36, which for a
// negative word is an addition. The frame holds sixty-four states and
// sixty-one pointers; sixty-four of each is what stands in for that here.
void NFS_THISCALL ScenerySectionHeader_TreeCull(void* self, void* listener) {
    void* nodes[64];
    unsigned char states[64];
    unsigned depth = 0;
    nodes[depth] = At<void*>(self, 0x28);
    states[depth] = 1;
    ++depth;
    do {
        --depth;
        unsigned char state = states[depth];
        void* const node = nodes[depth];
        if (state == 1) {
            unsigned low[3];
            unsigned high[3];
            low[0] = At<unsigned>(node, 0x0);
            low[1] = At<unsigned>(node, 0x4);
            low[2] = At<unsigned>(node, 0x8);
            high[0] = At<unsigned>(node, 0xc);
            high[1] = At<unsigned>(node, 0x10);
            high[2] = At<unsigned>(node, 0x14);
            state = static_cast<unsigned char>(
                ClassifyFrustumBox(At<void*>(listener, 0x80), low, high));
        }
        if (state != 0) {
            for (int index = 0; index < At<short>(node, 0x18); ++index) {
                const int child =
                    At<short>(node, 0x1a + static_cast<unsigned>(index) * 2);
                if (child >= 0) {
                    ReportLeaf(self, child, listener, state);
                } else {
                    nodes[depth] = At<unsigned char*>(self, 0x28) - child * 36;
                    states[depth] = state;
                    ++depth;
                }
            }
        }
    } while (depth != 0);
}

// Classify trees, then prepare independent leaf/LOD/matrix and probe arithmetic
// on the same lease. Publication retains section/leaf and probe-slot order.
bool TryParallelTreeCull(void* const* sections, unsigned count, void* listener) {
    unsigned totalNodes = 0, reservedCount = 0;
    unsigned sectionNodes[128];
    if (count < 4 || count > 128) return false;
    for (unsigned i = 0; i < count; ++i) {
        const unsigned nodes = At<unsigned>(sections[i], 0x2c);
        if (!nodes || nodes > 32768) return false;
        sectionNodes[i] = nodes;
        totalNodes += nodes;
        const unsigned capacity = nodes * 5;
        reservedCount += capacity < 2048 ? capacity : 2048;
    }
    if (totalNodes < 256) return false;
    platform::FixedTaskBatch batch;
    return batch.WithLease([&]() -> bool {
        if (!batch) return false;
        struct Section {
            void* header;
            void* frustum;
            PreparedSceneryLeaf* prepared;
            unsigned nodeCount;
            bool deferred;
            detail::CullResult result;
        };
        // The lease protects this bounded scratch from concurrent/nested culls.
        static Section jobs[128];
        static PreparedSceneryLeaf prepared[32768];
        const bool fused = reservedCount <= 32768;
        unsigned reservedOffset = 0;
        for (unsigned i = 0; i < count; ++i) {
            jobs[i].header = sections[i];
            jobs[i].frustum = At<void*>(listener, 0x80);
            jobs[i].nodeCount = sectionNodes[i];
            jobs[i].deferred = false;
            jobs[i].prepared = fused ? prepared + reservedOffset : nullptr;
            const unsigned capacity = sectionNodes[i] * 5;
            reservedOffset += capacity < 2048 ? capacity : 2048;
        }
        // Bound a packed task by the same complete-collector leaf limit used
        // for private reservations. Large sections retain individual jobs.
        struct CollectGroup {
            unsigned first, count, weight;
        };
        CollectGroup groups[128];
        unsigned groupCount = 0;
        for (unsigned i = 0; i < count; ++i) {
            const unsigned capacity = sectionNodes[i] * 5;
            const unsigned weight = capacity < 2048 ? capacity : 2048;
            if (groupCount && weight <= 128 &&
                groups[groupCount - 1].weight <= 128 - weight &&
                groups[groupCount - 1].count < 8) {
                auto& group = groups[groupCount - 1];
                ++group.count;
                group.weight += weight;
            } else groups[groupCount++] = {i, 1, weight};
        }
        // Keep the original minimum while exposing sections to every available
        // participant. Run may use fewer participants when sections are scarce.
        const unsigned participants = batch.ParticipantCount();
        if (groupCount < (participants > 3 ? participants : 3)) {
            groupCount = count;
            for (unsigned i = 0; i < count; ++i) {
                const unsigned capacity = sectionNodes[i] * 5;
                groups[i] = {i, 1, capacity < 2048 ? capacity : 2048};
            }
        }
        unsigned groupOrder[128], orderedGroups = 0;
        // Start indivisible large sections first; small bounded groups fill
        // gaps while those jobs finish. Publication never uses this order.
        for (unsigned i = 0; i < groupCount; ++i)
            if (groups[i].weight > 128) groupOrder[orderedGroups++] = i;
        for (unsigned i = 0; i < groupCount; ++i)
            if (groups[i].weight <= 128) groupOrder[orderedGroups++] = i;
        struct CollectContext {
            Section* jobs;
            const CollectGroup* groups;
            const unsigned* order;
            void* listener;
            bool fused;
            // At most 128 complete sections of 2048 leaves; overflow attempts
            // remain bounded even when the shared preparation scratch is full.
            std::atomic<unsigned> preparedCount{0};
        } collect{jobs, groups, groupOrder, listener, fused};
        batch.Run(groupCount, [](void* context, unsigned index) {
            auto& collect = *static_cast<CollectContext*>(context);
            const auto& group = collect.groups[collect.order[index]];
            for (unsigned section = group.first; section < group.first + group.count; ++section) {
                auto& job = collect.jobs[section];
                auto collectTree = [&] {
                    detail::CollectTreeCull(At<void*>(job.header, 0x28),
                        job.nodeCount, At<unsigned>(job.header, 0x24),
                        [&](const unsigned* low, const unsigned* high) {
                            return ClassifyFrustumBox(job.frustum, low, high);
                        }, job.result);
                };
                {
                    // Keep this scope per SECTION, including inside packed jobs.
                    // Classifier flags must not enter the preparation chain.
                    platform::render::detail::ScopedNativeFpEnvironment environment;
                    collectTree();
                }
                if (job.result.complete) {
                    if (!collect.fused) {
                        // Actual visible leaves can fit even when the conservative
                        // per-section reservations do not. Each result owns a disjoint
                        // range; publication still follows the original section order.
                        const unsigned offset = job.result.count
                            ? collect.preparedCount.fetch_add(job.result.count, std::memory_order_relaxed) : 0;
                        if (offset > 32768u || job.result.count > 32768u - offset) continue;
                        job.prepared = prepared + offset;
                    }
                    // Keep the existing large-section deferral boundary.
                    if (job.result.count >= 512) { job.deferred = true; continue; }
                    for (unsigned j = 0; j < job.result.count; ++j) {
                        const auto& leaf = job.result.leaves[j];
                        PrepareSceneryLeaf(job.header, leaf.index, collect.listener,
                                           leaf.state, job.prepared[j]);
                    }
                }
            }
        }, &collect);
        const bool overflow = !fused &&
            collect.preparedCount.load(std::memory_order_relaxed) > 32768u;
        bool deferred = false;
        for (unsigned i = 0; i < count; ++i) deferred |= jobs[i].deferred;
        if (overflow || deferred) {
            // Deferred ranges use their original private slices. An overflowing
            // compact attempt instead replays the original two-phase policy.
            // Bound scratch independently of the section's on-disk leaf count. A whole
            // section that does not fit retains its original serial reporting path.
            struct LeafRange {
                Section* section;
                unsigned first, last;
            };
            LeafRange ranges[128];
            unsigned preparedCount = 0, rangeCount = 0, leafCount = 0;
            for (unsigned i = 0; i < count; ++i) {
                auto& job = jobs[i];
                if (overflow) {
                    job.prepared = nullptr;
                    if (!job.result.complete ||
                        job.result.count > 32768u - preparedCount) continue;
                    job.prepared = prepared + preparedCount;
                    preparedCount += job.result.count;
                } else if (!job.deferred) continue;
                if (job.result.count) {
                    ranges[rangeCount++] = {&job, leafCount, leafCount + job.result.count};
                    leafCount += job.result.count;
                }
            }
            struct PrepareContext {
                const LeafRange* ranges;
                unsigned rangeCount, leafCount;
                void* listener;
            } prepare{ranges, rangeCount, leafCount, listener};
            // Derive independently claimed 128-leaf tasks from a compact prefix
            // table. No descriptor per 64-leaf chunk, nor a four-chunk claim that
            // can monopolize one participant for 256 consecutive preparations.
            batch.Run((leafCount + 127) / 128, [](void* context, unsigned index) {
                const auto& prepare = *static_cast<PrepareContext*>(context);
                unsigned first = index * 128;
                const unsigned last = first + 128 < prepare.leafCount ? first + 128 : prepare.leafCount;
                unsigned low = 0, high = prepare.rangeCount;
                while (low < high) {
                    const unsigned middle = low + (high - low) / 2;
                    if (prepare.ranges[middle].last <= first) low = middle + 1;
                    else high = middle;
                }
                unsigned rangeIndex = low;
                while (first < last) {
                    const auto& range = prepare.ranges[rangeIndex++];
                    auto& job = *range.section;
                    const unsigned end = range.last < last ? range.last : last;
                    for (unsigned j = first - range.first; j < end - range.first; ++j) {
                        const auto& leaf = job.result.leaves[j];
                        PrepareSceneryLeaf(job.header, leaf.index, prepare.listener,
                                           leaf.state, job.prepared[j]);
                    }
                    first = end;
                }
            }, &prepare);
        }
        unsigned visited = 0, leaves = 0, fallbacks = 0;
        for (unsigned i = 0; i < count; ++i) {
            auto& job = jobs[i];
            visited += job.result.nodes;
            if (!job.result.complete) {
                ++fallbacks;
                ScenerySectionHeader_TreeCull(job.header, listener);
                continue;
            }
            leaves += job.result.count;
            for (unsigned j = 0; j < job.result.count; ++j) {
                const auto& leaf = job.result.leaves[j];
                if (job.prepared) PublishSceneryLeaf(job.prepared[j], listener);
                else ReportLeaf(job.header, leaf.index, listener, leaf.state);
            }
        }
        platform::RecordCullBatch(count, visited, leaves, fallbacks, true);
        return true;
    });
}

// 0x00729760. The same walk written as recursion, with the node, the listener
// and the state as arguments. Here the frustum's answer is kept whole rather
// than narrowed to a byte.
void NFS_THISCALL Walk_729760(void* self, void* node, void* listener,
                              int state) {
    if (state == 1) {
        unsigned low[3];
        unsigned high[3];
        low[0] = At<unsigned>(node, 0x0);
        low[1] = At<unsigned>(node, 0x4);
        low[2] = At<unsigned>(node, 0x8);
        high[0] = At<unsigned>(node, 0xc);
        high[1] = At<unsigned>(node, 0x10);
        high[2] = At<unsigned>(node, 0x14);
        state = static_cast<int>(
            ClassifyFrustumBox(At<void*>(listener, 0x80), low, high));
    }
    if (state == 0) {
        return;
    }
    for (int index = 0; index < At<short>(node, 0x18); ++index) {
        const int child =
            At<short>(node, 0x1a + static_cast<unsigned>(index) * 2);
        if (child >= 0) {
            ReportLeaf(self, child, listener, state);
        } else {
            Walk_729760(self, At<unsigned char*>(self, 0x28) - child * 36,
                        listener, state);
        }
    }
}

// -------------------------------------------------------- list searches -----

// 0x007298B0. The circular list at +0x18, walked for the node whose
// word at +0x08 matches.
void* NFS_THISCALL FindNode_7298b0(void* self, int number) {
    void* const head = static_cast<unsigned char*>(self) + 0x18;
    void* node = At<void*>(self, 0x18);
    while (node != head) {
        if (At<short>(node, 0x8) == number) {
            return node;
        }
        node = At<void*>(node, 0x0);
    }
    return nullptr;
}

// 0x007298E0. The list at +0x20 walked for the first node whose own packed set
// at +0x1A holds the word. The original follows the match with a test of the
// index against zero which cannot fail -- the index only ever counts up from
// nought -- and the node is the answer.
void* NFS_THISCALL FindNode_7298e0(void* self, int number) {
    void* const head = static_cast<unsigned char*>(self) + 0x20;
    void* node = At<void*>(self, 0x20);
    while (node != head) {
        const int count = At<short>(node, 0x18);
        for (int index = 0; index < count; ++index) {
            if (At<short>(node, 0x1a + static_cast<unsigned>(index) * 2) ==
                static_cast<short>(number)) {
                return node;
            }
        }
        node = At<void*>(node, 0x0);
    }
    return nullptr;
}

// 0x00729930. The same list walked by name, case folded away.
void* NFS_THISCALL FindByName_729930(void* self, const char* name) {
    void* const head = static_cast<unsigned char*>(self) + 0x20;
    void* node = At<void*>(self, 0x20);
    while (node != head) {
        if (str::CompareNoCase(&At<char>(node, 0x8), name) == 0) {
            return node;
        }
        node = At<void*>(node, 0x0);
    }
    return nullptr;
}

// 0x00729970. The list at +0x30 walked by text, starting from `resume` when
// one is given and from the head otherwise. When `prefix` is set the compare is
// bounded by the length of the node's own text, which the original measures
// with the strlen it inlined; nfs::str::Length is that measurement and stands
// in for it here. The flag is read from its stack slot on every turn, as the
// original does.
void* NFS_THISCALL FindByText_729970(void* self, const char* text,
                                     void** resume, unsigned char prefix) {
    void* const head = static_cast<unsigned char*>(self) + 0x30;
    void* node = (resume != nullptr) ? *resume : At<void*>(self, 0x30);
    while (node != head) {
        const char* const name = &At<char>(node, 0xc);
        const int answer = (prefix != 0)
                               ? CompareBounded(name, text, str::Length(name))
                               : CompareWhole(name, text);
        if (answer == 0) {
            return node;
        }
        node = At<void*>(node, 0x0);
    }
    return nullptr;
}

// 0x00729AE0. Two lists in a row -- the one at +0x00 and the one at +0x08 --
// walked for the same word, first come first served.
void* NFS_THISCALL FindNode_729ae0(void* self, int number) {
    void* node = At<void*>(self, 0x0);
    while (node != self) {
        if (At<short>(node, 0x8) == number) {
            return node;
        }
        node = At<void*>(node, 0x0);
    }
    void* const second = static_cast<unsigned char*>(self) + 0x8;
    node = At<void*>(self, 0x8);
    while (node != second) {
        if (At<short>(node, 0x8) == number) {
            return node;
        }
        node = At<void*>(node, 0x0);
    }
    return nullptr;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Distance3Fn = decltype(::nfs::math::Distance3);

// 0x00729DA0. Every node of the list at 0x009AA3C0 whose position at +0x58 is
// nearer than the hundred at 0x00890FC8 to the point at +0x40 of the object
// 0x00919690 names gets a marker of kind 1 claimed for it, carrying that
// position and the two bytes 0x12 and 0x02. When the marker table is full
// nothing is written.
void Sweep_729da0() {
    void* const source = NFS_OBJ(bss_00919650, .field_40);
    float centre[3];
    centre[0] = At<float>(source, 0x40);
    centre[1] = At<float>(source, 0x44);
    centre[2] = At<float>(source, 0x48);
    auto* const head = &streamed_member_buckets::Heads()[8];
    void* node = head->next;
    while (node != head) {
        float here[3];
        here[0] = At<float>(node, 0x58);
        here[1] = At<float>(node, 0x5c);
        here[2] = At<float>(node, 0x60);
        if (::nfs::Named<Distance3Fn>(&::nfs::math::Distance3)(here,
                                             centre) < Constant(NFS_AT(earlySharedFloatHundred))) {
            void* const marker = ClaimMarker(1);
            if (marker != nullptr) {
                At<unsigned>(marker, 0x10) = At<unsigned>(node, 0x58);
                At<unsigned>(marker, 0x14) = At<unsigned>(node, 0x5c);
                At<unsigned>(marker, 0x18) = At<unsigned>(node, 0x60);
                At<unsigned char>(marker, 0x2c) = 0x12;
                At<unsigned char>(marker, 0x2d) = 0x2;
            }
        }
        node = At<void*>(node, 0x0);
    }
}

// 0x00729E40. Put the item at the tail of one of the nine lists in the table at
// 0x009AA380 and count it in the parallel table at 0x009A3A88. The list is the
// number at +0x48; a zero there means the list has not been chosen yet, and the
// item goes to list five when its value at +0x68 is exactly the zero at
// 0x00890968 and to list zero otherwise. A number already set is honoured only
// while it is between zero and eight -- anything outside that is dropped
// silently, which is the shape the two guards make.
void Enqueue_729e40(void* item) {
    int list = At<int>(item, 0x48);
    if (list == 0) {
        if (At<float>(item, 0x68) == Constant(NFS_AT(sharedFloatZero))) {
            list = 5;
            At<int>(item, 0x48) = 5;
        }
    } else {
        if (list < 0) {
            return;
        }
        if (list >= 9) {
            return;
        }
    }
    // The list number is hidden: the arm that sets it to five lets GCC
    // name both slots outright, and the original computes them.
    const unsigned slot = ::nfs::Opaque(static_cast<unsigned>(list));
    auto* const head = &streamed_member_buckets::Heads()[slot];
    void* const tail = At<void*>(head, 0x4);
    At<void*>(tail, 0x0) = item;
    At<void*>(head, 0x4) = item;
    At<void*>(item, 0x4) = tail;
    At<void*>(item, 0x0) = head;
    ++streamed_member_buckets::EnqueueCounts()[slot];
}

// 0x00729EA0. Take the node out of whatever list holds it. Nothing is written
// back into the node itself.
void Unlink_729ea0(void* node) {
    void* const next = At<void*>(node, 0x0);
    void* const previous = At<void*>(node, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
}

// 0x00729FE0. Re-weight every node of the list at 0x009AA3B0 against the camera
// the object at +0x40 carries.
//
// The camera's position is copied into the three words at 0x009A3B40 first,
// then the list is sorted with the comparator at 0x00729F30, and each node's
// own position at +0x58 gives a direction and a distance. The direction is
// normalised in place -- the original passes one address twice, which is what
// make alias knows about 0x0045F490 -- and its dot with the camera's axis at
// +0x50 goes into the node at +0x94.
//
// That dot survives only while it is at or below the zero at 0x00890968.
// Above it the field is overwritten by the distance ramped between the node's
// own two radii at +0x6C and +0x64: nothing inside the inner one, one outside
// the outer, and the fraction between. The three sums are associated as the
// coprocessor stack associates them.
void Update_729fe0(void* owner) {
    void* const camera = At<void*>(owner, 0x40);
    ::nfs::StoreWordAt(reinterpret_cast<std::uintptr_t>(&::nfs::world::PublishedSceneryCameraPosition().x), At<unsigned>(camera, 0x40));
    ::nfs::world::PublishedSceneryCameraPosition().y = At<float>(camera, 0x44);
    ::nfs::world::PublishedSceneryCameraPosition().z = At<float>(camera, 0x48);

    void* const again = At<void*>(owner, 0x40);
    float axis[3];
    axis[0] = At<float>(again, 0x50);
    axis[1] = At<float>(again, 0x54);
    axis[2] = At<float>(again, 0x58);

    auto* const head = &streamed_member_buckets::Heads()[6];
    SortList(head, CodeAddress(0x00729f30u));

    void* node = head->next;
    while (node != head) {
        float here[3];
        here[0] = At<float>(node, 0x58);
        here[1] = At<float>(node, 0x5c);
        here[2] = At<float>(node, 0x60);

        float direction[3];
        direction[0] = here[0] - ::nfs::world::PublishedSceneryCameraPosition().x;
        direction[1] = here[1] - ::nfs::world::PublishedSceneryCameraPosition().y;
        direction[2] = here[2] - ::nfs::world::PublishedSceneryCameraPosition().z;
        const float distance = SquareRoot(
            (direction[1] * direction[1] + direction[2] * direction[2]) +
            direction[0] * direction[0]);
        math::NormaliseThree(direction, direction);

        unsigned projected[3];
        ProjectPosition(owner, projected, here);
        At<unsigned>(node, 0x7c) = projected[0];
        At<unsigned>(node, 0x80) = projected[1];

        const float facing =
            (direction[2] * axis[2] + direction[0] * axis[0]) +
            direction[1] * axis[1];
        ::nfs::StoreWord<float>(node, 0x94, facing);
        if (facing > Constant(NFS_AT(sharedFloatZero))) {
            if (distance < At<float>(node, 0x6c)) {
                At<unsigned>(node, 0x94) = 0;
            } else if (distance < At<float>(node, 0x64)) {
                At<float>(node, 0x94) =
                    (distance - At<float>(node, 0x6c)) /
                    (At<float>(node, 0x64) - At<float>(node, 0x6c));
            } else {
                At<unsigned>(node, 0x94) = 0x3f800000u;
            }
        }
        node = At<void*>(node, 0x0);
    }
}

// ------------------------------------------------------------- sorting ------

// 0x0072B690. Three integers put in order through their addresses, largest
// first: second against first, then third against the new second, then second
// against first again. Every read comes back from memory in the order the
// original reads it, so passing the same address twice behaves the same way
// here as there.
void Sort3_72b690(int* first, int* second, int* third) {
    int high = *second;
    int low = *first;
    if (high < low) {
        *second = low;
        *first = high;
    }
    low = *second;
    high = *third;
    if (high < low) {
        *third = low;
        *second = high;
    }
    high = *second;
    low = *first;
    if (high < low) {
        *second = low;
        *first = high;
    }
}

// --------------------------------------------------------- not taken --------
//
// 0x00729A80 is left alone for a different reason: forwarders.cpp already
// reaches it through OriginalAt, on 0x0072C6A0. Replacing it would send that
// call back into our own code instead of into the original, which is what
// make abi is there to catch.
//


}  // namespace nfs::world

NFS_BIND_CODE(0x007287f0, nfs::world::Lookup_7287f0);
NFS_DIAGNOSTIC_CODE(0x007287f0, nfs::world::Lookup_7287f0);
NFS_BIND_CODE(0x00728920, nfs::world::Notify_728920);
NFS_DIAGNOSTIC_CODE(0x00728920, nfs::world::Notify_728920);
NFS_BIND_CODE(0x00728940, nfs::world::SetGridBit_728940);
NFS_DIAGNOSTIC_CODE(0x00728940, nfs::world::SetGridBit_728940);
NFS_BIND_CODE(0x00728990, nfs::world::ClearGridBit_728990);
NFS_DIAGNOSTIC_CODE(0x00728990, nfs::world::ClearGridBit_728990);
NFS_BIND_CODE(0x007289e0, nfs::world::TestGridBit_7289e0);
NFS_DIAGNOSTIC_CODE(0x007289e0, nfs::world::TestGridBit_7289e0);
NFS_BIND_CODE(0x00728bf0, nfs::world::LoadPrecullerBooBooScripts);
NFS_DIAGNOSTIC_CODE(0x00728bf0, nfs::world::LoadPrecullerBooBooScripts);
NFS_BIND_CODE(0x00728c00, nfs::world::LinkChunk_728c00);
NFS_DIAGNOSTIC_CODE(0x00728c00, nfs::world::LinkChunk_728c00);
NFS_BIND_CODE(0x00728c90, nfs::world::FindSceneryInfo);
NFS_DIAGNOSTIC_CODE(0x00728c90, nfs::world::FindSceneryInfo);
NFS_BIND_CODE(0x00728ce0, nfs::world::FindSceneryInstance);
NFS_DIAGNOSTIC_CODE(0x00728ce0, nfs::world::FindSceneryInstance);
NFS_BIND_CODE(0x00729060, nfs::world::Measure_729060);
NFS_DIAGNOSTIC_CODE(0x00729060, nfs::world::Measure_729060);
NFS_BIND_CODE(0x00729600, nfs::world::NotifyAll_729600);
NFS_DIAGNOSTIC_CODE(0x00729600, nfs::world::NotifyAll_729600);
NFS_BIND_CODE(0x00729640, nfs::world::ScenerySectionHeader_TreeCull);
NFS_DIAGNOSTIC_CODE(0x00729640, nfs::world::ScenerySectionHeader_TreeCull);
NFS_BIND_CODE(0x00729760, nfs::world::Walk_729760);
NFS_DIAGNOSTIC_CODE(0x00729760, nfs::world::Walk_729760);
NFS_BIND_CODE(0x007298b0, nfs::world::FindNode_7298b0);
NFS_DIAGNOSTIC_CODE(0x007298b0, nfs::world::FindNode_7298b0);
NFS_BIND_CODE(0x007298e0, nfs::world::FindNode_7298e0);
NFS_DIAGNOSTIC_CODE(0x007298e0, nfs::world::FindNode_7298e0);
NFS_BIND_CODE(0x00729930, nfs::world::FindByName_729930);
NFS_DIAGNOSTIC_CODE(0x00729930, nfs::world::FindByName_729930);
NFS_BIND_CODE(0x00729970, nfs::world::FindByText_729970);
NFS_DIAGNOSTIC_CODE(0x00729970, nfs::world::FindByText_729970);
NFS_BIND_CODE(0x00729ae0, nfs::world::FindNode_729ae0);
NFS_DIAGNOSTIC_CODE(0x00729ae0, nfs::world::FindNode_729ae0);
NFS_BIND_CODE(0x00729da0, nfs::world::Sweep_729da0);
NFS_DIAGNOSTIC_CODE(0x00729da0, nfs::world::Sweep_729da0);
NFS_BIND_CODE(0x00729e40, nfs::world::Enqueue_729e40);
NFS_DIAGNOSTIC_CODE(0x00729e40, nfs::world::Enqueue_729e40);
NFS_BIND_CODE(0x00729ea0, nfs::world::Unlink_729ea0);
NFS_DIAGNOSTIC_CODE(0x00729ea0, nfs::world::Unlink_729ea0);
NFS_BIND_CODE(0x00729fe0, nfs::world::Update_729fe0);
NFS_DIAGNOSTIC_CODE(0x00729fe0, nfs::world::Update_729fe0);
NFS_BIND_CODE(0x0072b690, nfs::world::Sort3_72b690);
NFS_DIAGNOSTIC_CODE(0x0072b690, nfs::world::Sort3_72b690);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x0065aa40, nfs::world::Unlink_729ea0);
NFS_DIAGNOSTIC_CODE(0x0065aa40, nfs::world::Unlink_729ea0);
