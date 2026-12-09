#include "core/original_data/shared/text_tokens.h"
#include "game/world/original_data/scenery_effect_slots.h"
#include "core/field.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/render/scene/frame_matrices.h"
#include "platform/debug_break.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/streaming/section_number_tables.h"
#include "game/world/streaming/track_section_labels.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <cstddef>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
long double FrameBudget_65c770();
}  // namespace nfs::world



// One run of plain functions from 0x00723580 to 0x00725030, the bookkeeping
// side of the track streamer: the table of loaded regions at this+0x00 with a
// count at this+0x04 and a stride of 0x5C, the array of live region pointers
// at this+0x2C4 with its count at this+0x2C0, and the short-integer sets that
// carry region numbers around. Nothing here is a subsystem of its own -- what
// holds the run together is that every body reads a field or a global, decides
// something small, and hands the answer back. Three shapes repeat often enough
// to be written once with the offsets as template parameters: remove a word
// from a packed array, add a word to one if it is not there already, and walk
// a region table looking for a match.
//
// Where the far side is already ours it is called by name and the declaration
// below is the definition's head, copied word for word, so that a convention
// drifting apart between the two links is a build error rather than a wrong
// call. Where the far side is still the game's, the address is used.
//
// Two hops deserve naming. 0x00723F00 calls 0x004FCA70, which is nothing but
// `jmp 0x006CF2B0`; that relay carries our own jump now, so the far end is
// used directly.
// 0x00723DA0 ends in a tail jump onto 0x004FB760, which is ours as well and is
// a template instantiation rather than a plain name, so the specialisation is
// declared here and emitted by the file that registers it.

namespace nfs::leaf {
template <unsigned Off, unsigned Add>
void* NFS_THISCALL FieldPlus(void* self);
extern template void* NFS_THISCALL FieldPlus<0xcu, 0xa0u>(void*);
}  // namespace nfs::leaf

namespace nfs::math {
int PointInsideGrownRange(const float* low, const float* high,
                          const float* point, float margin);
bool NFS_REGPARM3 PointInsideRing(const void* point, int, int count,
                                  const void* ring);
int TableAngle(float a, float b);
}  // namespace nfs::math

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory

namespace nfs::str {
int ToLong(const char* text);
int CompareNoCaseN(const char* first, const char* second, int limit);
int Format(char* destination, const char* format, ...);
unsigned Length(const char* text);
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str

namespace nfs::world {
namespace {

constexpr int kReverseSectionCount = 0xaf0;
constexpr unsigned kSectionLabelBufferCount = 4;
using TrackSectionLabel = char[16];

struct ReverseSectionNumberCache {
    int sources[kReverseSectionCount];
    unsigned char initialized;
};

struct TrackSectionLabelRing {
    TrackSectionLabel buffers[kSectionLabelBufferCount];
    unsigned next;
};

static_assert(sizeof(int) == 4);
static_assert(offsetof(TrackSectionLabelRing, next) == 64);
static_assert(sizeof(TrackSectionLabelRing) == 68);

constinit ReverseSectionNumberCache reverseSectionNumberCache{};
alignas(16) constinit TrackSectionLabelRing trackSectionLabelRing{};

int* ReverseSectionSources() {
    return reverseSectionNumberCache.sources;
}

unsigned char& ReverseSectionCacheInitialized() {
    return reverseSectionNumberCache.initialized;
}

TrackSectionLabelRing& SectionLabels() {
    return trackSectionLabelRing;
}

constexpr int SceneryOverrideBucketCount = 0x100;
using SceneryOverrideBucketStarts = unsigned short[SceneryOverrideBucketCount + 1];
static_assert(sizeof(SceneryOverrideBucketStarts) == 0x202);

constinit SceneryOverrideBucketStarts sceneryOverrideBucketStarts{};

unsigned short* SceneryOverrideStarts() {
    return sceneryOverrideBucketStarts;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& AtConst(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The originals spell their fills out inline: rep stosd over the whole words
// and rep stosb over the remainder. Written as a C loop the run would go to
// memset at -O3, and the original makes no call there, so the two string
// operations stand here exactly as they stand there.
inline void FillZero(void* destination, unsigned bytes) {
    unsigned char* out = static_cast<unsigned char*>(destination);
    unsigned words = bytes >> 2;
    unsigned tail = bytes & 3u;
    __asm__ volatile("rep stosl"
                     : "+D"(out), "+c"(words)
                     : "a"(0u)
                     : "memory");
    __asm__ volatile("rep stosb"
                     : "+D"(out), "+c"(tail)
                     : "a"(0u)
                     : "memory");
}

}  // namespace

char* AcquireTrackSectionLabelBuffer() {
    auto& ring = SectionLabels();
    const unsigned turn = ring.next;
    auto* buffer = ring.buffers[turn & (kSectionLabelBufferCount - 1)];
    ring.next = turn + 1u;
    return buffer;
}

// ---------------------------------------------------------------------------
// The region table: count at +0x04, base at +0x00, records of 0x5C bytes.
// ---------------------------------------------------------------------------

// call 0x0065C770 / fstp st(0) / mov eax,1 / ret. The clock helper's answer
// arrives on the x87 stack and is popped without being looked at; the constant
// one is what goes back.
int Tick_723580() {
    static_cast<void>(::nfs::Named<long double()>(&::nfs::world::FrameBudget_65c770)());
    return 1;
}

// The byte at +0x10 read as a flag and answered inverted.
int NFS_THISCALL IsFlag10Clear_723590(void* self) {
    return At<unsigned char>(self, 0x10) == 0 ? 1 : 0;
}

// Two readings of the same pair of fields. With the flag set the answer is the
// field at +0x08 alone; with it clear the two fields are added and the second
// argument taken off. Only the low byte of the flag takes part -- the original
// tests al, not eax.
unsigned NFS_THISCALL Extent_7235e0(void* self, unsigned flag, unsigned bias) {
    if (static_cast<unsigned char>(flag) != 0) {
        return At<unsigned>(self, 0x8);
    }
    return At<unsigned>(self, 0xc) + At<unsigned>(self, 0x8) - bias;
}

// Read the byte at +0x0D and clear it in one go.
unsigned char NFS_THISCALL TakeFlag0d_723600(void* self) {
    const unsigned char value = At<unsigned char>(self, 0xd);
    At<unsigned char>(self, 0xd) = 0;
    return value;
}

// Linear scan of the region table on the word at +0x08 of each record. The
// answer is the record itself, not its index; not found is null.
void* NFS_THISCALL FindByWord8_723650(void* self, unsigned key) {
    auto* const obj = static_cast<TrackStreamer*>(self);
    const int count = obj->field_4;
    if (count <= 0) {
        return nullptr;
    }
    unsigned char* item = obj->field_0;
    for (int i = 0; i < count; ++i, item += 0x5c) {
        if (At<unsigned short>(item, 0x8) == static_cast<unsigned short>(key)) {
            return item;
        }
    }
    return nullptr;
}

// The same question asked of both tables in turn: first the array of live
// region pointers at +0x2C4, whose count is at +0x2C0, then the region table
// itself. Both are matched on the pointer at +0x4C of the record.
void* NFS_THISCALL FindByField4c_723680(void* self, void* key) {
    const int live = At<int>(self, 0x2c0);
    void** const slots = &At<void*>(self, 0x2c4);
    for (int i = 0; i < live; ++i) {
        if (At<void*>(slots[i], 0x4c) == key) {
            return slots[i];
        }
    }

    const int count = At<int>(self, 0x4);
    unsigned char* item = At<unsigned char*>(self, 0x0);
    for (int i = 0; i < count; ++i, item += 0x5c) {
        if (At<void*>(item, 0x4c) == key) {
            return item;
        }
    }
    return nullptr;
}

// A region number is a letter and a number: the quotient by a hundred plus
// 0x40 spells the letter, the remainder is the number. The alternate number is
// the one a fixed stride further along, and it is answered only when the
// letter is in 'A'..'T', the number is inside the stride, the original number
// is not in the table and the alternate one is. Anything else answers the
// number it was given.
int NFS_THISCALL AlternateNumber_7236e0(void* self, int code) {
    auto* const obj = static_cast<TrackStreamer*>(self);
    const int quotient = code / 100;
    const int remainder = code % 100;
    const signed char letter =
        static_cast<signed char>(static_cast<unsigned char>(quotient) + 0x40u);
    if (letter < 0x41 || letter > 0x54) {
        return code;
    }
    if (remainder < 1) {
        return code;
    }

    const int stride = Global<int>(NFS_AT(data_00903164));
    if (remainder >= stride) {
        return code;
    }
    const int alternate = stride + code;

    const int count = obj->field_4;
    unsigned char* item = obj->field_0 + 0x8;
    for (int i = 0; i < count; ++i, item += 0x5c) {
        if (*reinterpret_cast<unsigned short*>(item) ==
            static_cast<unsigned short>(code)) {
            return code;
        }
    }

    if (count <= 0) {
        return code;
    }
    unsigned char* probe = obj->field_0 + 0x8;
    for (int i = 0; i < count; ++i, probe += 0x5c) {
        if (*reinterpret_cast<unsigned short*>(probe) ==
            static_cast<unsigned short>(alternate)) {
            return alternate;
        }
    }
    return code;
}

// The size comes out of the descriptor rather than from the caller, and the
// flag word always carries the three low bits and the pool number 0x2000. A
// refused block breaks into the debugger; 0x0045CD20 is two bytes, `int3` and
// `ret`, and it is called rather than spelled out so that the frame the
// handler unwinds is the one the original leaves.
void* NFS_STDCALL AllocateFromDescriptor_723750(void* descriptor,
                                                unsigned flags) {
    void* const block =
        memory::HeapAlloc(At<unsigned>(descriptor, 0x18), flags | 0x2007u);
    if (block == nullptr) {
        ::nfs::platform::BreakIntoDebugger();
    }
    return block;
}

// True when the record points at the current thing and we are not already
// holding it.
bool NFS_THISCALL IsOtherCurrent_723780(void* self, void* record) {
    void* const held = At<void*>(record, 0x3c);
    if (held == nullptr) {
        return false;
    }
    void* const current = reinterpret_cast<void*>(::nfs::render::RenderFrameStamp());
    if (held != current) {
        return false;
    }
    return At<void*>(self, 0x2b4) != current;
}

// The one-line status the streamer prints. The clock helper is called for its
// side effect only, exactly as at 0x00723580, and the text is formatted into
// the fixed buffer at 0x009AB678 with no arguments at all -- the format string
// carries no conversions.
char* NFS_THISCALL Status_7237e0(void* self) {
    void* const current = reinterpret_cast<void*>(::nfs::render::RenderFrameStamp());
    if (At<void*>(self, 0x2b8) != current) {
        At<void*>(self, 0x2b8) = current;
    }
    static_cast<void>(::nfs::Named<long double()>(&::nfs::world::FrameBudget_65c770)());

    char* const text = reinterpret_cast<char*>(NFS_AT_INT(bss_009AB678));
    str::Format(text, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A44)));
    return text;
}

// ---------------------------------------------------------------------------
// The request slots: an array of 0x64-byte records at this+0xC0.
// ---------------------------------------------------------------------------

// The same slot filled from two floats instead of three words: the third field
// is zeroed rather than copied. Both floats are read before either is written,
// which is what the original's pair of `fld` ahead of its pair of `fstp` does.
void NFS_THISCALL FillSlotFromPair_723870(void* self, unsigned index,
                                          const float* source) {
    const float first = source[0];
    const float second = source[1];

    unsigned char* const slot =
        static_cast<unsigned char*>(self) + index * 0x64u + 0xc0u;
    At<float>(slot, 0x0) = first;
    At<float>(slot, 0x4) = second;
    ::nfs::StoreWord(slot, 0x08u, 0u);
    ::nfs::StoreWord(slot, 0x0cu, 0u);
    ::nfs::StoreWord(slot, 0x10u, 0u);
    ::nfs::StoreWord(slot, 0x14u, 0u);
    ::nfs::StoreWord(slot, 0x18u, 0u);
    slot[0x1c] = 1;
    slot[0x1d] = 0;
    At<unsigned>(slot, 0x24) = 0xffffffffu;
    At<unsigned short>(slot, 0x20) = 0;
    At<unsigned char>(self, 0x2b0) = 1;
}

// ---------------------------------------------------------------------------
// Live regions: the pointer array at this+0x2C4, its count at this+0x2C0.
// ---------------------------------------------------------------------------

// Hand out the three counters that sit together at this+0x34A8.
void NFS_THISCALL ReadCounters_723bb0(void* self, unsigned* first,
                                      unsigned* second, unsigned* third) {
    *first = At<unsigned>(self, 0x34a8);
    *second = At<unsigned>(self, 0x34ac);
    *third = At<unsigned>(self, 0x34b0);
}

// ---------------------------------------------------------------------------
// The six-byte record table at 0x009A3A64 and its first-byte index.
// ---------------------------------------------------------------------------

// Build the index that says where each leading byte starts. The records are
// six bytes each and already grouped by their first byte, so one pass over
// them fills 256 sixteen-bit starts at 0x009A3740 and leaves the end of the
// run in the word just past them at 0x009A3940.
void BuildSceneryOverrideHashTable() {
    const unsigned char* const records =
        reinterpret_cast<const unsigned char*>(NFS_OBJ(sceneryRecordTable));
    const int count = Global<int>(NFS_AT(bss_009A3A68));
    unsigned short* starts = SceneryOverrideStarts();
    // Keep the table base in a register for the indexed writes.
    __asm__("" : "+r"(starts));

    int index = 0;
    for (int lead = 0; lead < SceneryOverrideBucketCount; ++lead) {
        starts[lead] = static_cast<unsigned short>(index);
        while (index < count && records[index * 6] == lead) {
            ++index;
        }
    }
    starts[SceneryOverrideBucketCount] = static_cast<unsigned short>(index);
}

// Find the record whose first word is the key and whose second is the value.
// The index built above narrows the search to one leading byte, which is the
// key's own low byte; the run ends where the next leading byte starts.
void* FindRecord_723c40(unsigned key, unsigned value) {
    const unsigned char* const records =
        reinterpret_cast<const unsigned char*>(NFS_OBJ(sceneryRecordTable));
    const unsigned short* const starts = SceneryOverrideStarts();

    const unsigned lead = key & 0xffu;
    const unsigned char* cursor = records + starts[lead] * 6u;
    const unsigned char* const end = records + starts[lead + 1] * 6u;
    if (cursor >= end) {
        return nullptr;
    }

    for (; cursor < end; cursor += 6) {
        if (*reinterpret_cast<const unsigned short*>(cursor + 2) !=
            static_cast<unsigned short>(value)) {
            continue;
        }
        if (*reinterpret_cast<const unsigned short*>(cursor) ==
            static_cast<unsigned short>(key)) {
            return const_cast<unsigned char*>(cursor);
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// The bitmap of loaded cells.
// ---------------------------------------------------------------------------

// A point folded into a cell number: seven bits of each coordinate divided by
// thirty-two, the second one shifted above the first. The truncation is the
// CRT's _ftol, which rounds toward zero, and so is the cast here.
int NFS_STDCALL CellOfPoint_723cc0(const float* point) {
    const int second = static_cast<int>(point[1]);
    const int first = static_cast<int>(point[0]);
    return (((second >> 5) & 0x7f) << 7) + ((first >> 5) & 0x7f);
}

// The byte a bit number lives in, and the mask inside it. The shift is signed:
// the original writes `sar`, so a negative number keeps its sign.
void* NFS_THISCALL ByteOfBit_723cf0(void* self, int bit) {
    return static_cast<unsigned char*>(self) + (bit >> 3);
}

unsigned NFS_STDCALL MaskOfBit_723d00(int bit) {
    return 1u << (bit & 7);
}

// One of the startup message handlers. It answers its own message number and
// nothing else: 4096 bytes of bitmap at 0x00902160 go to zero, the two list
// heads at 0x009AB24C are pointed at themselves, and the first cell is marked.
int Reset_723d30(const unsigned* message) {
    if (message[0] != 0x34109u) {
        return 0;
    }
    FillZero(reinterpret_cast<void*>(NFS_AT_INT(data_00902160)), 0x400u * 4u);
    Global<unsigned>(NFS_AT(bss_009AB24C)) = NFS_AT(bss_009AB24C);
    Global<unsigned>(NFS_AT(bss_009AB24C, __builtin_offsetof(::nfs::copy::Bss_009AB24C, field_04))) = NFS_AT(bss_009AB24C);
    Global<unsigned char>(NFS_AT(data_00902160)) = 1;
    return 1;
}

// ---------------------------------------------------------------------------
// The table of loaded sections at 0x009A3BB0.
// ---------------------------------------------------------------------------

void* SectionData_723d80(unsigned index) {
    void* const section = reinterpret_cast<void**>(::nfs::world::VisibleSectionManager::Shared().SectionSlotAddress())[index];
    if (section == nullptr) {
        return nullptr;
    }
    return At<void*>(section, 0x4);
}

// The name of the first of four things a record holds, or "Unknown" when it
// holds none. The name itself comes out of 0x004FB760, which is the field at
// +0x0C of the thing offset by 0xA0; that address is ours, so it is called by
// name and not through OriginalAt.
const char* NameOfRecord_723da0(void* record) {
    for (int i = 0; i < 4; ++i) {
        void* const held = At<void*>(record, 0x28 + i * 4);
        if (held != nullptr) {
            return static_cast<const char*>(
                ::nfs::leaf::FieldPlus<0xcu, 0xa0u>(held));
        }
    }
    return reinterpret_cast<const char*>(NFS_AT_INT(unknownTitlecaseText));
}

// An entry of a section's own table: sixty-four bytes each, the array at +0x20
// and the count at +0x24 of what the section points at.
void* SectionEntry_723dd0(unsigned index, int slot) {
    void* const section = reinterpret_cast<void**>(::nfs::world::VisibleSectionManager::Shared().SectionSlotAddress())[index];
    if (section == nullptr) {
        return nullptr;
    }
    void* const table = At<void*>(section, 0x4);
    if (table == nullptr) {
        return nullptr;
    }
    if (slot < 0) {
        return nullptr;
    }
    if (slot >= At<int>(table, 0x24)) {
        return nullptr;
    }
    return At<unsigned char*>(table, 0x20) + (slot << 6);
}

// ---------------------------------------------------------------------------
// Sets of region numbers held as packed signed words.
// ---------------------------------------------------------------------------

// Where the number sits, or -1.
int IndexOfWord_723e10(const short* values, int count, int key) {
    for (int i = 0; i < count; ++i) {
        if (values[i] == key) {
            return i;
        }
    }
    return -1;
}

// A ring of recent numbers: a number already there is struck out and the count
// stands; a new one is written at the next place round the ring and the count
// goes up. The place is the count taken modulo the ring's length, which is why
// the length has to be handed in.
int ToggleIsInTable(short* values, int count, int length, int key) {
    for (int i = 0; i < count; ++i) {
        if (values[i] == key) {
            values[i] = -1;
            return count;
        }
    }
    values[count % length] = static_cast<short>(key);
    return count + 1;
}

// Point one thing at another: the heading between the two is worked out first
// and handed to 0x006BDD20 along with the fixed descriptor at 0x00987AB0, and
// only then is the position copied across and the scale set to one. The order
// matters -- the original reads all three coordinates after the call.
void PointAt_723ea0(void* target, const float* source, const float* origin) {
    unsigned word = reinterpret_cast<unsigned>(origin);
    // 0x00723EA0 keeps the origin in EAX through the two differences and
    // TableAngle. Its whole reply enters RotateZ; the position loads follow
    // that call in Y/Z/raw-X order, with the original interleaved stores.
    asm volatile(
        "subl $8, %%esp\n\t"
        "flds 4(%%esi)\n\t"
        "fsubs 4(%%eax)\n\t"
        "fstps 4(%%esp)\n\t"
        "flds (%%esi)\n\t"
        "fsubs (%%eax)\n\t"
        "fstps (%%esp)\n\t"
        "call " NFS_ASM_CODE(4579024) "\n\t"  // 0x0045DED0
        "pushl %%eax\n\t"
        "pushl $%c[worldTransform]\n\t"
        "pushl %%edi\n\t"
        "call " NFS_ASM_CODE(7068960) "\n\t"  // 0x006BDD20, RET 0
        "flds 4(%%esi)\n\t"
        "flds 8(%%esi)\n\t"
        "movl (%%esi), %%eax\n\t"
        "fxch %%st(1)\n\t"
        "addl $20, %%esp\n\t"
        "fstps 0x34(%%edi)\n\t"
        "movl %%eax, 0x30(%%edi)\n\t"
        "movl $0x3f800000, 0x3c(%%edi)\n\t"
        "fstps 0x38(%%edi)"
        : "+&a"(word)
        : "S"(source), "D"(target),
          [worldTransform] "i"(::nfs::render::defaultWorldTransform)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Ask 0x006CF2B0 about the pair of points the object carries at +0x28. The
// original copies them into two aligned stack slots first and hands over the
// copies. X stays a raw DWORD and Z/Y load and store through x87, in that
// order. The frustum answer is a full EAX integer classification, consumed
// here as a boolean; its third stack word is the optional matrix pointer.
int NFS_THISCALL AskAboutPair_723f00(void* self, void* holder) {
    const unsigned* const source = At<const unsigned*>(self, 0x28);
    if (source == nullptr) {
        return 0;
    }

    __attribute__((aligned(16))) unsigned first[3];
    __attribute__((aligned(16))) unsigned second[3];
    // 0x00723F10..47 moves X as a DWORD and the other two coordinates
    // through x87, with Z loaded before Y. Keep both points' original order.
    asm volatile(
        "flds 8(%[source])\n\t"
        "movl (%[source]), %%eax\n\t"
        "flds 4(%[source])\n\t"
        "movl %%eax, (%[first])\n\t"
        "fstps 4(%[first])\n\t"
        "fstps 8(%[first])\n\t"
        "movl 12(%[source]), %%edx\n\t"
        "flds 20(%[source])\n\t"
        "flds 16(%[source])\n\t"
        "movl %%edx, (%[second])\n\t"
        "fstps 4(%[second])\n\t"
        "fstps 8(%[second])"
        :
        : [source] "r"(source), [first] "r"(first), [second] "r"(second)
        : "eax", "edx", "st", "st(1)", "memory");

    void* const owner = At<void*>(holder, 0x80);
    const int answer =
        static_cast<::nfs::render::SceneView*>(owner)->ClassifyBounds(
            first, second, nullptr);
    if (answer == 0) {
        return 0;
    }
    return 1;
}

// Whether a node is to be drawn. Two flag bits of the thing at +0x08 answer it
// against the global mode word: 0x80000 hides the node while the mode is set,
// 0x40000 defers to the node's own bit 8 while the mode is clear, and anything
// else is drawn. The node arrives in eax -- MSVC handed it over in a register
// and no caller puts it on the stack.
bool NFS_REGPARM3 IsNodeVisible_723f70(void* node) {
    const unsigned flags = At<unsigned>(At<void*>(node, 0x8), 0x18);
    const unsigned mode = NFS_OBJ(bss_00982B9C);

    if ((flags & 0x80000u) != 0 && mode != 0) {
        return false;
    }
    if ((flags & 0x40000u) != 0 && mode == 0) {
        return ((flags >> 8) & 1u) != 0;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Region numbers across platforms.
// ---------------------------------------------------------------------------

// Translate a region number written for another platform. On "PC" nothing is
// translated. Letters 'X' and 'Y' are two fixed blocks and their number is the
// remainder added to a base. Everything else searches one of the two
// startup tables for a matching section. A miss returns the original code.
// The name is EA's, from World/VisibleSection.cpp.
int Get2PlayerSectionNumber(int code, const char* platform) {
    if (str::CompareNoCase(platform,
                           reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A87A4))) == 0) {
        return code;
    }

    const int quotient = code / 100;
    const int remainder = code % 100;
    const signed char letter =
        static_cast<signed char>(static_cast<unsigned char>(quotient) + 0x40u);
    if (letter == 0x59) {
        return static_cast<short>(remainder + 0x8fc);
    }
    if (letter == 0x58) {
        return static_cast<short>(remainder + 0x834);
    }

    const short* table = SectionNumberTables::Default();
    int count = SectionNumberTables::kDefaultPairs;
    if (str::CompareNoCase(platform,
                           reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A5C))) == 0) {
        table = SectionNumberTables::GameCube();
        count = SectionNumberTables::kGameCubePairs;
    }

    for (int i = 0; i < count; ++i) {
        if (table[i * 2] == code) {
            return table[i * 2 + 1];
        }
    }
    return code;
}

// The same translation the other way round and cached. On the first call the
// whole range is translated once and the answers written back to front into
// the reverse table, so that afterwards one read gives the number a
// translated one came from. A number nothing maps to answers itself.
int Get1PlayerSectionNumber(int code, const char* platform) {
    int* const table = ReverseSectionSources();
    auto& initialized = ReverseSectionCacheInitialized();
    if (initialized == 0) {
        FillZero(table, kReverseSectionCount * sizeof(*table));
        initialized = 1;
        for (int i = 0; i < kReverseSectionCount; ++i) {
            const int mapped = Get2PlayerSectionNumber(i, platform);
            if (mapped != i) {
                table[mapped] = i;
            }
        }
    }

    const int cached = table[code];
    return cached != 0 ? cached : code;
}

// The untranslated number pulled back by one stride when its remainder lands
// in the second stride rather than the first.
int UntranslateAdjusted_7243c0(int code, const char* platform) {
    int value = Get1PlayerSectionNumber(code, platform);
    const int remainder = value % 100;
    const int stride = Global<int>(NFS_AT(data_00903164));

    if (remainder >= stride && remainder < stride + stride) {
        value -= stride;
    }
    return value;
}

// A region number read back out of its text: one letter, folded to upper case
// when it is lower, and a number after it. The letter is worth a hundred, and
// the sum is cut to sixteen bits before it is checked, exactly as the original
// does with `movsx eax,ax`.
int ParseNumber_724400(const char* text) {
    if (text == nullptr) {
        return 0;
    }
    if (static_cast<int>(str::Length(text)) < 2) {
        return 0;
    }

    signed char lead = static_cast<signed char>(text[0]);
    if (lead >= 'a' && lead <= 'z') {
        lead = static_cast<signed char>(lead & 0x5f);
    }
    const int number = str::ToLong(text + 1);
    const int code = static_cast<short>(number + (lead - 0x40) * 100);

    if (code < 0) {
        return 0;
    }
    if (code >= 0xaf0) {
        return 0;
    }
    return code;
}

// A region number written out into the caller's buffer; nothing positive is
// written as "--".
char* FormatNumber_724450(char* destination, int code) {
    if (code <= 0) {
        destination[0] = '-';
        destination[1] = '-';
        destination[2] = '\0';
        return destination;
    }
    str::Format(destination, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A68)),
                static_cast<signed char>(
                    static_cast<unsigned char>(code / 100) + 0x40u),
                code % 100);
    return destination;
}

// The same, into the shared rotating buffer. The fifth call overwrites the
// first and the counter is never reset.
char* FormatNumberRotating_724490(int code) {
    char* const buffer = AcquireTrackSectionLabelBuffer();

    if (code <= 0) {
        buffer[0] = '-';
        buffer[1] = '-';
        buffer[2] = '\0';
        return buffer;
    }
    str::Format(buffer, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A68)),
                static_cast<signed char>(
                    static_cast<unsigned char>(code / 100) + 0x40u),
                code % 100);
    return buffer;
}

// A point against a region's shape: first the box at +0x0C and +0x14 grown by
// nothing, then the ring of corners at +0x24 whose count is the signed byte at
// +0x0A. Both are ours; the second takes its arguments in registers, and the
// register that carries no argument is the dummy of that convention.
bool NFS_THISCALL PointInsideRegion_7247a0(void* self, const float* point) {
    if (math::PointInsideGrownRange(&At<float>(self, 0xc),
                                    &At<float>(self, 0x14), point,
                                    0.0f) == 0) {
        return false;
    }
    return math::PointInsideRing(point, 0, At<signed char>(self, 0xa),
                                 static_cast<unsigned char*>(self) + 0x24);
}

// ---------------------------------------------------------------------------
// Packed word sets: a signed count at one offset, the words right after it.
// ---------------------------------------------------------------------------

// Whether the set holds the number.
bool NFS_THISCALL ContainsWord_724a50(void* self, int key) {
    const int count = At<short>(self, 0x10);
    const short* const values = &At<short>(self, 0x12);
    for (int i = 0; i < count; ++i) {
        if (values[i] == key) {
            return true;
        }
    }
    return false;
}

// Take a number out of the set: everything after it slides down by one, the
// count goes down and the freed word is cleared. A number that is not there
// leaves the set alone. The answer is the count either way.
//
// Half the family compares the whole thirty-two-bit argument against the
// sign-extended word, the other half only the low sixteen bits of it; a key
// that does not fit in a word therefore matches nothing in the first half and
// can match in the second, which is why the width is a parameter and not an
// implementation detail.
template <unsigned CountAt, unsigned ArrayAt, bool WideKey>
int NFS_THISCALL RemoveWord(void* self, int key) {
    if (At<short>(self, CountAt) <= 0) {
        return 0;
    }

    short* const values = &At<short>(self, ArrayAt);
    int index = 0;
    for (;;) {
        const bool hit = WideKey ? (values[index] == key)
                                 : (values[index] == static_cast<short>(key));
        if (hit) {
            break;
        }
        ++index;
        if (index >= At<short>(self, CountAt)) {
            return index;
        }
    }

    for (int i = index; i < At<short>(self, CountAt) - 1; ++i) {
        values[i] = values[i + 1];
    }
    At<short>(self, CountAt) =
        static_cast<short>(At<short>(self, CountAt) - 1);

    const int remaining = At<short>(self, CountAt);
    values[remaining] = 0;
    return remaining;
}

// Put a number into the set unless it is already there or the set is full.
// Only the low sixteen bits of the argument take part.
template <unsigned CountAt, unsigned ArrayAt, int Capacity>
void NFS_THISCALL AddWordUnique(void* self, unsigned key) {
    const int count = At<short>(self, CountAt);
    if (count >= Capacity) {
        return;
    }

    short* const values = &At<short>(self, ArrayAt);
    const short word = static_cast<short>(key);
    for (int i = 0; i < At<short>(self, CountAt); ++i) {
        if (values[i] == word) {
            return;
        }
    }
    values[count] = word;
    At<short>(self, CountAt) = static_cast<short>(count + 1);
}

// Sort the set ascending, in place. A bubble sort with the swapped flag, which
// is what the original writes: the outer pass starts over from the count each
// time and stops when a pass swaps nothing.
void NFS_THISCALL SortWords_724af0(void* self) {
    short* const values = &At<short>(self, 0x12);
    for (;;) {
        bool swapped = false;
        const int last = At<short>(self, 0x10) - 1;
        if (last <= 0) {
            return;
        }
        for (int i = 0; i < At<short>(self, 0x10) - 1; ++i) {
            if (values[i + 1] >= values[i]) {
                continue;
            }
            const short carry = values[i];
            values[i] = values[i + 1];
            values[i + 1] = carry;
            swapped = true;
        }
        if (!swapped) {
            return;
        }
    }
}

// The set written out as text, each number through the rotating buffer above
// and then appended with a trailing space. The running length is what the
// formatter answers, so the next number lands where the last one stopped. The
// second argument is not read at all; the original still takes it off the
// stack, so it stands here.
char* NFS_THISCALL FormatWordSet_724dd0(void* self, char* destination,
                                        unsigned) {
    int written = 0;
    const short* const values = &At<short>(self, 0x1a);

    for (int i = 0; i < At<short>(self, 0x18); ++i) {
        char* const buffer = AcquireTrackSectionLabelBuffer();

        const int code = values[i];
        if (code <= 0) {
            buffer[0] = '-';
            buffer[1] = '-';
            buffer[2] = '\0';
        } else {
            str::Format(buffer, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A68)),
                        static_cast<signed char>(
                            static_cast<unsigned char>(code / 100) + 0x40u),
                        code % 100);
        }

        written += str::Format(destination + written,
                               reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A68, 0x8)),
                               buffer);
    }
    return destination;
}

// The bits of a bitmap collected into a list of numbers. The bitmap is the
// object itself and is walked a word at a time so that an empty word skips
// thirty-two bits at once; the bits themselves are read a byte at a time,
// which is what the original's shift-and-mask spells out. Numbers past the
// caller's room are counted over rather than written -- the walk does not stop.
int NFS_THISCALL CollectSetBits_724e70(void* self, short* out, int capacity) {
    unsigned char* const bits = static_cast<unsigned char*>(self);
    int written = 0;

    for (int offset = 0; offset < 0x15e; offset += 4) {
        if (*reinterpret_cast<unsigned*>(bits + offset) == 0) {
            continue;
        }
        int number = offset * 8;
        for (int step = 0; step < 0x20; ++step, ++number) {
            const unsigned mask = 1u << (number & 7);
            if ((mask & bits[number >> 3]) == 0) {
                continue;
            }
            if (written >= capacity) {
                continue;
            }
            out[written] = static_cast<short>(number);
            ++written;
        }
    }
    return written;
}

// The order two records go in: by the word at +0x08 first, and by the name at
// +0x0C when those are equal. The answer is not a difference but a flag -- one
// when the first record comes first or the two are the same, zero when it does
// not -- and the name is compared byte by byte as unsigned.
int OrderRecords_724ee0(const void* left, const void* right) {
    const short first = AtConst<short>(left, 0x8);
    const short second = AtConst<short>(right, 0x8);
    if (first > second) {
        return 0;
    }
    if (first < second) {
        return 1;
    }

    const unsigned char* here = static_cast<const unsigned char*>(left) + 0xc;
    const unsigned char* there = static_cast<const unsigned char*>(right) + 0xc;
    for (;;) {
        if (*here != *there) {
            return *here < *there ? 1 : 0;
        }
        if (*here == 0) {
            return 1;
        }
        ++here;
        ++there;
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CompareNoCaseNFn = decltype(::nfs::str::CompareNoCaseN);

namespace {

struct SceneryGroupInfo {
    const char* prefix;
    unsigned unk_04;
};
static_assert(sizeof(SceneryGroupInfo) == 8);
static_assert(offsetof(SceneryGroupInfo, unk_04) == 4);
constexpr unsigned kSceneryGroupCount = 5;

constinit SceneryGroupInfo sceneryGroups[kSceneryGroupCount] = {
    {copy::rdata_008B2840.field_00, 1},
    {copy::rdata_008B2834.field_00, 1},
    {copy::rdata_008B2820.field_00, 1},
    {copy::rdata_008B2810.field_00, 1},
    {copy::rdata_008B2800.field_04, 0},
};

}  // namespace

const void* VisibleSectionManager_GetGroupInfo(const char* text) {
    const auto* const groups = sceneryGroups;
    for (unsigned i = 0; i != kSceneryGroupCount; ++i) {
        const char* const name = groups[i].prefix;
        if (::nfs::Named<CompareNoCaseNFn>(&::nfs::str::CompareNoCaseN)(
                text, name, static_cast<int>(str::Length(name))) == 0) {
            return &groups[i];
        }
    }
    return nullptr;
}

// Whether the pointer is one of the 256 held at this+0x6430.
bool NFS_THISCALL HoldsPointer_725030(void* self, void* value) {
    void** const table = &At<void*>(self, 0x6430);
    for (int i = 0; i < 0x100; ++i) {
        if (table[i] == value) {
            return true;
        }
    }
    return false;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00723580, nfs::world::Tick_723580);
NFS_DIAGNOSTIC_CODE(0x00723580, nfs::world::Tick_723580);
NFS_BIND_CODE(0x00723590, nfs::world::IsFlag10Clear_723590);
NFS_DIAGNOSTIC_CODE(0x00723590, nfs::world::IsFlag10Clear_723590);
NFS_BIND_CODE(0x007235e0, nfs::world::Extent_7235e0);
NFS_DIAGNOSTIC_CODE(0x007235e0, nfs::world::Extent_7235e0);
NFS_BIND_CODE(0x00723600, nfs::world::TakeFlag0d_723600);
NFS_DIAGNOSTIC_CODE(0x00723600, nfs::world::TakeFlag0d_723600);
NFS_BIND_CODE(0x00723650, nfs::world::FindByWord8_723650);
NFS_DIAGNOSTIC_CODE(0x00723650, nfs::world::FindByWord8_723650);
NFS_BIND_CODE(0x00723680, nfs::world::FindByField4c_723680);
NFS_DIAGNOSTIC_CODE(0x00723680, nfs::world::FindByField4c_723680);
NFS_BIND_CODE(0x007236e0, nfs::world::AlternateNumber_7236e0);
NFS_DIAGNOSTIC_CODE(0x007236e0, nfs::world::AlternateNumber_7236e0);
NFS_BIND_CODE(0x00723750, nfs::world::AllocateFromDescriptor_723750);
NFS_DIAGNOSTIC_CODE(0x00723750, nfs::world::AllocateFromDescriptor_723750);
NFS_BIND_CODE(0x00723780, nfs::world::IsOtherCurrent_723780);
NFS_DIAGNOSTIC_CODE(0x00723780, nfs::world::IsOtherCurrent_723780);
NFS_BIND_CODE(0x007237e0, nfs::world::Status_7237e0);
NFS_DIAGNOSTIC_CODE(0x007237e0, nfs::world::Status_7237e0);
NFS_BIND_CODE(0x00723870, nfs::world::FillSlotFromPair_723870);
NFS_DIAGNOSTIC_CODE(0x00723870, nfs::world::FillSlotFromPair_723870);
NFS_BIND_CODE(0x00723bb0, nfs::world::ReadCounters_723bb0);
NFS_DIAGNOSTIC_CODE(0x00723bb0, nfs::world::ReadCounters_723bb0);
NFS_BIND_CODE(0x00723bf0, nfs::world::BuildSceneryOverrideHashTable);
NFS_DIAGNOSTIC_CODE(0x00723bf0, nfs::world::BuildSceneryOverrideHashTable);
NFS_BIND_CODE(0x00723c40, nfs::world::FindRecord_723c40);
NFS_DIAGNOSTIC_CODE(0x00723c40, nfs::world::FindRecord_723c40);
NFS_BIND_CODE(0x00723cc0, nfs::world::CellOfPoint_723cc0);
NFS_DIAGNOSTIC_CODE(0x00723cc0, nfs::world::CellOfPoint_723cc0);
NFS_BIND_CODE(0x00723cf0, nfs::world::ByteOfBit_723cf0);
NFS_DIAGNOSTIC_CODE(0x00723cf0, nfs::world::ByteOfBit_723cf0);
NFS_BIND_CODE(0x00723d00, nfs::world::MaskOfBit_723d00);
NFS_DIAGNOSTIC_CODE(0x00723d00, nfs::world::MaskOfBit_723d00);
NFS_BIND_CODE(0x00723d30, nfs::world::Reset_723d30);
NFS_DIAGNOSTIC_CODE(0x00723d30, nfs::world::Reset_723d30);
NFS_BIND_CODE(0x00723d80, nfs::world::SectionData_723d80);
NFS_DIAGNOSTIC_CODE(0x00723d80, nfs::world::SectionData_723d80);
NFS_BIND_CODE(0x00723da0, nfs::world::NameOfRecord_723da0);
NFS_DIAGNOSTIC_CODE(0x00723da0, nfs::world::NameOfRecord_723da0);
NFS_BIND_CODE(0x00723dd0, nfs::world::SectionEntry_723dd0);
NFS_DIAGNOSTIC_CODE(0x00723dd0, nfs::world::SectionEntry_723dd0);
NFS_BIND_CODE(0x00723e10, nfs::world::IndexOfWord_723e10);
NFS_DIAGNOSTIC_CODE(0x00723e10, nfs::world::IndexOfWord_723e10);
NFS_BIND_CODE(0x00723e40, nfs::world::ToggleIsInTable);
NFS_DIAGNOSTIC_CODE(0x00723e40, nfs::world::ToggleIsInTable);
NFS_BIND_CODE(0x00723ea0, nfs::world::PointAt_723ea0);
NFS_DIAGNOSTIC_CODE(0x00723ea0, nfs::world::PointAt_723ea0);
NFS_BIND_CODE(0x00723f00, nfs::world::AskAboutPair_723f00);
NFS_DIAGNOSTIC_CODE(0x00723f00, nfs::world::AskAboutPair_723f00);
NFS_BIND_CODE(0x00723f70, nfs::world::IsNodeVisible_723f70);
NFS_DIAGNOSTIC_CODE(0x00723f70, nfs::world::IsNodeVisible_723f70);
NFS_BIND_CODE(0x007242a0, nfs::world::Get2PlayerSectionNumber);
NFS_DIAGNOSTIC_CODE(0x007242a0, nfs::world::Get2PlayerSectionNumber);
NFS_BIND_CODE(0x00724360, nfs::world::Get1PlayerSectionNumber);
NFS_DIAGNOSTIC_CODE(0x00724360, nfs::world::Get1PlayerSectionNumber);
NFS_BIND_CODE(0x007243c0, nfs::world::UntranslateAdjusted_7243c0);
NFS_DIAGNOSTIC_CODE(0x007243c0, nfs::world::UntranslateAdjusted_7243c0);
NFS_BIND_CODE(0x00724400, nfs::world::ParseNumber_724400);
NFS_DIAGNOSTIC_CODE(0x00724400, nfs::world::ParseNumber_724400);
NFS_BIND_CODE(0x00724450, nfs::world::FormatNumber_724450);
NFS_DIAGNOSTIC_CODE(0x00724450, nfs::world::FormatNumber_724450);
NFS_BIND_CODE(0x00724490, nfs::world::FormatNumberRotating_724490);
NFS_DIAGNOSTIC_CODE(0x00724490, nfs::world::FormatNumberRotating_724490);
NFS_BIND_CODE(0x007247a0, nfs::world::PointInsideRegion_7247a0);
NFS_DIAGNOSTIC_CODE(0x007247a0, nfs::world::PointInsideRegion_7247a0);
NFS_BIND_CODE(0x00724a50, nfs::world::ContainsWord_724a50);
NFS_DIAGNOSTIC_CODE(0x00724a50, nfs::world::ContainsWord_724a50);
NFS_BIND_CODE(0x00724a80, nfs::world::RemoveWord<0x10u, 0x12u, true>);
NFS_DIAGNOSTIC_CODE(0x00724a80, nfs::world::RemoveWord<0x10u, 0x12u, true>);
NFS_BIND_CODE(0x00724af0, nfs::world::SortWords_724af0);
NFS_DIAGNOSTIC_CODE(0x00724af0, nfs::world::SortWords_724af0);
NFS_BIND_CODE(0x00724b30, nfs::world::AddWordUnique<0xau, 0xcu, 0x80>);
NFS_DIAGNOSTIC_CODE(0x00724b30, nfs::world::AddWordUnique<0xau, 0xcu, 0x80>);
NFS_BIND_CODE(0x00724b90, nfs::world::AddWordUnique<0x10cu, 0x10eu, 0x20>);
NFS_DIAGNOSTIC_CODE(0x00724b90, nfs::world::AddWordUnique<0x10cu, 0x10eu, 0x20>);
NFS_BIND_CODE(0x00724bf0, nfs::world::RemoveWord<0xau, 0xcu, false>);
NFS_DIAGNOSTIC_CODE(0x00724bf0, nfs::world::RemoveWord<0xau, 0xcu, false>);
NFS_BIND_CODE(0x00724c60, nfs::world::RemoveWord<0x10cu, 0x10eu, false>);
NFS_DIAGNOSTIC_CODE(0x00724c60, nfs::world::RemoveWord<0x10cu, 0x10eu, false>);
NFS_BIND_CODE(0x00724cf0, nfs::world::RemoveWord<0x18u, 0x1au, true>);
NFS_DIAGNOSTIC_CODE(0x00724cf0, nfs::world::RemoveWord<0x18u, 0x1au, true>);
NFS_BIND_CODE(0x00724d60, nfs::world::RemoveWord<0x3au, 0x3cu, true>);
NFS_DIAGNOSTIC_CODE(0x00724d60, nfs::world::RemoveWord<0x3au, 0x3cu, true>);
NFS_BIND_CODE(0x00724dd0, nfs::world::FormatWordSet_724dd0);
NFS_DIAGNOSTIC_CODE(0x00724dd0, nfs::world::FormatWordSet_724dd0);
NFS_BIND_CODE(0x00724e70, nfs::world::CollectSetBits_724e70);
NFS_DIAGNOSTIC_CODE(0x00724e70, nfs::world::CollectSetBits_724e70);
NFS_BIND_CODE(0x00724ee0, nfs::world::OrderRecords_724ee0);
NFS_DIAGNOSTIC_CODE(0x00724ee0, nfs::world::OrderRecords_724ee0);
NFS_BIND_CODE(0x00724ff0, nfs::world::VisibleSectionManager_GetGroupInfo);
NFS_DIAGNOSTIC_CODE(0x00724ff0, nfs::world::VisibleSectionManager_GetGroupInfo);
NFS_BIND_CODE(0x00725030, nfs::world::HoldsPointer_725030);
NFS_DIAGNOSTIC_CODE(0x00725030, nfs::world::HoldsPointer_725030);
