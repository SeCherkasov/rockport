#include "game/world/weather/rain_drop_state.h"
#include "game/math/scalar/random_state.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/render/lighting/xbox360_environment.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/world/legacy/palette_quantizer_state.h"
#include "game/message/events/nis_visual_state.h"
#include "game/memory/runtime_memory.h"
#include "game/file/archives/resource_address_collection.h"
#include "game/render/geometry/buffer_allocation.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/streaming/carloader.h"
#include "game/world/legacy/rain.h"
#include "game/world/legacy/simple_model_animation_axes.h"
#include "game/world/parameters/parameteraccessorblendbydistance.h"
#include "game/world/parameters/parameteraccessorblend.h"
#include "game/world/render/world_model.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
long double FrameBudget_65c770();
}  // namespace nfs::world



// The 0x0073A500..0x0073DE00 block: plain leaves of the world-object and
// track-record code that sits above the attribute system.
//
// They belong together because they share four small habits, and each of them
// decides how the C++ below is written.
//
// Several of them reach the same element twice over: a direct pointer at
// +0x08, and, when that is null, an entry of the table at +0x10 indexed by the
// count at +0x14. The four that do it are written against one helper, because
// the original's second half is byte for byte the same in all four -- what
// differs is only what each does with the element it found.
//
// The colour arithmetic (0x0073AD90, 0x0073AFA0) runs on the x87 stack and
// only rounds where the original stores: the products are held as
// `long double`, which is what names the x87 register on this target, and the
// truncation is spelled as the conversion that _ftol stands for rather than as
// a call to it.
//
// PaletteQuantizerState owns the three tables initialized by initnet.
//
// The C runtime's malloc and free are reached one hop early, at 0x007C66D0 and
// 0x007C7250: the five-byte relays at 0x00652AD0, 0x00652B00 and 0x00652B10
// are ours since msvc/relay.cpp, and a thiscall relay cannot carry the cdecl
// argument these call sites push anyway.

namespace nfs::leaf {
template <unsigned Off, unsigned Add>
void* NFS_THISCALL FieldPlus(void* self);
}  // namespace nfs::leaf

namespace nfs::math {
long double BezierAt(float t, const void* control);
long double RandomScaled(float scale);
void NFS_THISCALL AdvanceBothPointsAlongDelta(void* self, float step);
}  // namespace nfs::math

namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory


namespace nfs::str {
unsigned Hash(const char* text);
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str

namespace nfs::time {
unsigned NFS_THISCALL TicksSinceEpoch(void* /*self*/);
}  // namespace nfs::time

namespace nfs::render {
}  // namespace nfs::render

namespace nfs::net {
unsigned AnyPending_78eba0();
}  // namespace nfs::net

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

// A float the game keeps in its own image, read where the original reads it.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x007C4B80 is the CRT's _ftol: it truncates st(0) toward zero into the
// register pair, and every caller in this file keeps only eax. The conversion
// to long long spells that rounding, so the calls are written as the
// conversion they stand for.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

// `fild` of a dword followed by `fadd 4294967296.0` when the sign bit is set:
// MSVC's unsigned-to-float, written out because that is what the branch is.
long double AsUnsigned(int value) {
    long double result = static_cast<long double>(value);
    if (value < 0) {
        result += Constant(NFS_AT(sharedUnsigned32WrapFloat));
    }
    return result;
}

// 0x00652AD0 -> 0x007C66D0, the runtime's malloc.
void* CrtAlloc(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// 0x00652B10 -> 0x007C7250, the runtime's free.
void CrtFree(void* block) { ::nfs::memory::runtime::Release(block); }

// The element four of the leaves below start from: the direct pointer at
// +0x08 when it is set, otherwise the entry of the table at +0x10 that the
// count at +0x14 picks -- one past that count, sixteen bytes to the entry.
// The table entry is handed back untested; each caller tests it itself, or
// does not.
void* CurrentElement(void* self) {
    void* const direct = At<void*>(self, 0x8);
    if (direct != nullptr) {
        return direct;
    }
    unsigned char* const table = At<unsigned char*>(self, 0x10);
    if (table == nullptr) {
        return nullptr;
    }
    const unsigned step = (At<unsigned>(self, 0x14) + 1u) << 4;
    return *reinterpret_cast<void**>(table + step);
}

// The other lookup this block repeats: a word out of the array at +0x10 of
// the object at +0x0C, taken as an offset from the base at +0x18. A null sum
// means the field is absent, and the two users answer that differently.
unsigned char* DescribedField(void* self, int index) {
    void* const description = At<void*>(self, 0xc);
    if (description == nullptr) {
        return nullptr;
    }
    unsigned char* const base = At<unsigned char*>(self, 0x18);
    if (base == nullptr) {
        return nullptr;
    }
    const int* const offsets = At<const int*>(description, 0x10);
    return base + offsets[index];
}

// The same shape without the two guards: a word out of the array at +0x10,
// added to a base the caller hands in.
unsigned char* OffsetField(void* self, int index, unsigned char* base) {
    const int* const offsets = At<const int*>(self, 0x10);
    return base + offsets[index];
}

// One channel of the modulation at 0x0073AD90: `fild` the second operand,
// scale it by 1/255, multiply the first operand in as an integer, truncate.
unsigned char ModulateByte(unsigned first, unsigned second) {
    long double value =
        static_cast<long double>(static_cast<int>(second)) *
        Constant(NFS_AT(sharedUnsignedByteNormalizationScale));
    value *= static_cast<long double>(static_cast<int>(first));
    return static_cast<unsigned char>(TruncateToInt(value));
}

}  // namespace

// -------------------------------------------------------------- gather -----

// 0x0073A530. Append what the object holds to the caller's array: first
// whatever the sub-object at +0x0C contributes, then, if the one at +0x10 is
// there, its word at +0x3C. The answer is the index one past the last write,
// which is also what the untouched path hands back unchanged.
int NFS_STDCALL Gather_73a530(void* self, unsigned* out, int index) {
    void* const nested = At<void*>(self, 0xc);
    if (nested != nullptr) {
        index = static_cast<render::BufferAllocation*>(nested)->AppendAddresses(out, index);
    }
    void* const value = At<void*>(self, 0x10);
    if (value != nullptr) {
        out[index] = At<unsigned>(value, 0x3c);
        ++index;
    }
    return index;
}

// 0x0073A710 reads output/index after the registry callback, including the
// unchanged index on a miss. Keep those original argument cells live.
__attribute__((naked, noinline)) int NFS_STDCALL Append_73a710(
        void*, unsigned*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret $12"
                 :: "i"(&file::ResourceAddressCollection::AppendReferenceBorrowed)
                 : "memory");
}

int NFS_THISCALL InRange_73a6c0(void* self, void* record) {
    return file::ResourceAddressCollection::ContainsReference(self, record);
}

// -------------------------------------------------------------- report -----

// 0x0073A570. Format the loader's counter into the scratch buffer at
// 0x009B3720 and hand the buffer back.
//
// The call to 0x0065C770 is made for what it does, not for what it answers:
// the original drops the value off the x87 stack with `fstp st(0)` and never
// looks at it.
char* Report_73a570() {
    // Ours now (FrameBudget_65c770) -- CodeAt, not OriginalAt.
    ::nfs::Named<long double()>(&::nfs::world::FrameBudget_65c770)();
    str::Format(reinterpret_cast<char*>(NFS_AT(bss_009B3720)),
                reinterpret_cast<const char*>(NFS_AT(rdata_008B4A68)),
                NFS_OBJ(bss_00925968));
    return reinterpret_cast<char*>(NFS_AT(bss_009B3720));
}

// -------------------------------------------------------------- colour -----

// 0x0073AD90. Multiply two packed colours channel by channel, the second
// operand scaled by 1/255 first, each product truncated toward zero back into
// a byte. All four channels go through the same three x87 instructions; only
// the byte each of them picks differs, and the original picks them out of
// order (channel two, one, zero, three) because that is the order the register
// halves became free in.
unsigned ScaleColours(unsigned first, unsigned second) {
    unsigned char bytes[4];
    bytes[2] = ModulateByte((first >> 16) & 0xffu, (second >> 16) & 0xffu);
    bytes[1] = ModulateByte((first >> 8) & 0xffu, (second >> 8) & 0xffu);
    bytes[0] = ModulateByte(first & 0xffu, second & 0xffu);
    bytes[3] = ModulateByte((first >> 24) & 0xffu, (second >> 24) & 0xffu);
    return static_cast<unsigned>(bytes[0]) |
           (static_cast<unsigned>(bytes[1]) << 8) |
           (static_cast<unsigned>(bytes[2]) << 16) |
           (static_cast<unsigned>(bytes[3]) << 24);
}

// 0x0073AFA0. Unpack the low three channels of a colour into weights of one
// each in [0, 1] and hand them, with the sample array, to the blend at
// 0x0073AE60. The fourth weight is written as a zero dword and the count says
// three, so it is never read -- the original still writes it and so does this.
unsigned RemapColour(unsigned colour, const void* samples) {
    float weights[4];
    weights[0] = static_cast<float>(
        static_cast<long double>(static_cast<int>(colour & 0xffu)) *
        Constant(NFS_AT(sharedUnsignedByteNormalizationScale)));
    weights[1] = static_cast<float>(
        static_cast<long double>(static_cast<int>((colour >> 8) & 0xffu)) *
        Constant(NFS_AT(sharedUnsignedByteNormalizationScale)));
    weights[2] = static_cast<float>(
        static_cast<long double>(static_cast<int>((colour >> 16) & 0xffu)) *
        Constant(NFS_AT(sharedUnsignedByteNormalizationScale)));
    weights[3] = 0.0f;
    return ::nfs::CodeAt<unsigned(const void*, const float*, int, int)>(0x0073ae60u)(samples, weights, 3, 1);
}

// -------------------------------------------------------------- describe ---

// 0x0073B440. The slot the index picks out of the array at +0x17C, described
// by 0x007493A0 against the object's own first word and the signed byte at
// +0x07. An empty slot answers zero without asking.
int GetVinylLayerHash(void* self, int index) {
    void* const slot =
        At<void*>(self, 0x17c + static_cast<unsigned>(index) * 4u);
    if (slot == nullptr) {
        return 0;
    }
    const int tag = At<signed char>(self, 0x7);
    return ::nfs::CodeAt<int(void*, void*, int)>(0x007493a0u)(
        slot, At<void*>(self, 0x0), tag);
}

// -------------------------------------------------------------- cursor -----

// 0x0073B800. Set a cursor over the two point fields of the record at +0x0C of
// the description -- +0x20 and +0x30 -- with the walker at +0x70 of the second
// argument, then take one step forward. A null second argument leaves all
// three words zero and takes no step.
void* NFS_THISCALL Construct_73b800(void* self, void* description,
                                    void* walker) {
    if (walker == nullptr) {
        At<void*>(self, 0x0) = nullptr;
        At<void*>(self, 0x4) = nullptr;
        At<void*>(self, 0x8) = nullptr;
        return self;
    }
    At<unsigned char*>(self, 0x0) = At<unsigned char*>(description, 0xc) + 0x20;
    At<unsigned char*>(self, 0x8) = static_cast<unsigned char*>(walker) + 0x70;
    At<unsigned char*>(self, 0x4) = At<unsigned char*>(description, 0xc) + 0x30;
    math::AdvanceBothPointsAlongDelta(self, 1.0f);
    return self;
}

// 0x0073B850. One step back, and only while the cursor still has a walker.
void NFS_THISCALL Retreat_73b850(void* self) {
    if (At<void*>(self, 0x8) != nullptr) {
        math::AdvanceBothPointsAlongDelta(self, -1.0f);
    }
}

// -------------------------------------------------------------- element ----

// 0x0073B880. The element itself, handed back as the lookup found it.
void* NFS_THISCALL Current_73b880(void* self) { return CurrentElement(self); }

// 0x0073B8E0. The element's word at +0x08.
void* NFS_THISCALL CurrentField_73b8e0(void* self) {
    void* const element = CurrentElement(self);
    if (element == nullptr) {
        return nullptr;
    }
    return At<void*>(element, 0x8);
}

// 0x0073B910. The element's field at +0x0C offset by 0xA0, which is what
// 0x004FB760 answers; the original reaches it by a bare jump, so nothing
// happens between that answer and the return.
void* NFS_THISCALL CurrentPlus_73b910(void* self) {
    void* const element = CurrentElement(self);
    if (element == nullptr) {
        return nullptr;
    }
    return leaf::FieldPlus<0xcu, 0xa0u>(element);
}

// -------------------------------------------------------------- records ----

// 0x0073BC00. Lay out the record table for a fresh count.
//
// Three passes over it, and the counts of the first two are the ones the
// original's `rep stos` carry: the credit table at 0x009AEE70 goes to zero, the
// debt table at 0x009AEA70 to one share of 0x10000 each, and every record of
// the table at 0x009AF388 gets the same fraction of 0x1000 in all four of its
// words. The record table is walked by a moving pointer, five words to the
// record, which is how the original walks it.
void initnet(void* picture, int length, int count, int factor) {
    using ::nfs::world::PaletteQuantizerState;
    Global<int>(PaletteQuantizerState::CountAddress()) = count;
    NFS_OBJ(bss_009B0788) = picture;
    Global<int>(NFS_AT(bss_009AF284)) = length;
    Global<int>(NFS_AT(bss_009AF280)) = factor;
    if (count <= 0) {
        return;
    }
    ::nfs::ZeroWordsBlock(PaletteQuantizerState::CreditWords(),
                          static_cast<unsigned>(count));
    const auto share = static_cast<unsigned>(0x10000 / count);
    auto* debt = PaletteQuantizerState::DebtWords();
    for (int index = 0; index < count; ++index) {
        debt[index] = share;
    }
    auto* record = reinterpret_cast<int*>(
        PaletteQuantizerState::Address(PaletteQuantizerState::Third));
    for (int index = 0; index < count; ++index) {
        const int value = (index << 12) / count;
        record[1] = value;
        record[0] = value;
        record[-1] = value;
        record[-2] = value;
        record += 5;
    }
}

// 0x0073BC90. Halve every record's four words four times over -- the shift is
// arithmetic, so a negative word keeps its sign -- and stamp the record's own
// index into its fifth word. Both bases are the original's, and the words on
// either side of them are reached as displacements, not as addresses of their
// own.
void Halve_73bc90() {
    const int count = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
    if (count <= 0) {
        return;
    }
    int* index_word = reinterpret_cast<int*>(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::PaletteIndex));
    int* record = reinterpret_cast<int*>(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::Second));
    // The original carries both bases in registers across the loop. Keep
    // their indexed writes distinct from other views of this global array.
    __asm__("" : "+r"(index_word));
    __asm__("" : "+r"(record));
    for (int index = 0; index < count; ++index) {
        record[-1] >>= 4;
        record[0] >>= 4;
        record[1] >>= 4;
        record[2] >>= 4;
        *index_word = index;
        record += 5;
        index_word += 5;
    }
}

// 0x0073C4B0. The low byte of four of a record's words, or four zeroes when
// the index names no record. The bound is the live count at 0x00904A10 and the
// index is read signed, so a negative one is out of range as well.
void Read_73c4b0(int index, unsigned char* first, unsigned char* second,
                 unsigned char* third, unsigned char* fourth) {
    if (index < 0 || index >= Global<int>(::nfs::world::PaletteQuantizerState::CountAddress())) {
        *first = 0u;
        *second = 0u;
        *third = 0u;
        *fourth = 0u;
        return;
    }
    const unsigned offset = static_cast<unsigned>(index) * 0x14u;
    *first = Global<unsigned char>(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::Third) + offset);
    *second = Global<unsigned char>(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::Second) + offset);
    *third = Global<unsigned char>(::nfs::world::PaletteQuantizerState::Address() + offset);
    *fourth = Global<unsigned char>(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::Fourth) + offset);
}

// -------------------------------------------------------------- leaves -----

// 0x0073C590. Whether the object's first sixteen-bit word is zero. The
// original compares against a register it has just cleared and answers in al.
bool NFS_THISCALL IsWordZero_73c590(void* self) {
    return At<unsigned short>(self, 0x0) == 0u;
}

// 0x0073C630 and 0x0073C650. A word out of the array the object keeps at
// Offset, or all-ones when there is no array.
template <unsigned Offset>
int NFS_THISCALL IndexAt(void* self, int index) {
    const int* const table = At<const int*>(self, Offset);
    if (table == nullptr) {
        return -1;
    }
    return table[index];
}

// 0x0073D1A0. The index-th record of the table at +0x14, eighteen bytes to the
// record -- which the original reaches as x*9 doubled rather than as a
// multiply.
void* NFS_THISCALL RecordAt_73d1a0(void* self, int index) {
    return At<unsigned char*>(self, 0x14) + static_cast<unsigned>(index) * 18u;
}

// 0x0073D090. Three words: the argument, then two zeroes.
void* NFS_THISCALL Construct_73d090(void* self, void* first) {
    At<void*>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    return self;
}

// 0x0073DC80. The same with a fourth word, and the three zeroes written back
// to front.
void* NFS_THISCALL Construct_73dc80(void* self, void* first) {
    At<void*>(self, 0x0) = first;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    return self;
}

// 0x0073DB10. Three words and three flag bytes: the two at +0x0C and +0x0D
// set, the one at +0x0E clear.
void* NFS_THISCALL Construct_73db10(void* self, void* first) {
    At<void*>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned char>(self, 0xd) = 1u;
    At<unsigned char>(self, 0xe) = 0u;
    At<unsigned char>(self, 0xc) = 1u;
    return self;
}

// 0x0073DD70. Both bounds set to the same value and the accumulator cleared.
void NFS_THISCALL Reset_73dd70(void* self, unsigned value) {
    At<unsigned>(self, 0x8) = value;
    At<unsigned>(self, 0xc) = value;
    At<unsigned>(self, 0x4) = 0u;
}

// 0x0073D920. Two words out of the object hanging at +0x40 of the object at
// +0x40, and a constant yes. The original re-reads the intermediate pointer
// between the two loads rather than keeping it.
int ReadPair_73d920(void* self, unsigned* first, unsigned* second) {
    *first = At<unsigned>(At<void*>(self, 0x40), 0x40);
    *second = At<unsigned>(At<void*>(self, 0x40), 0x44);
    return 1;
}

// -------------------------------------------------------------- fields -----

// 0x0073D510 and 0x0073D530. A field of a record: the array at +0x10 gives an
// offset, the caller gives the base. A sum of zero means the field is absent,
// and the two answer that with 0.0f and with null.
float NFS_THISCALL FloatAt_73d510(void* self, int index, unsigned char* base) {
    unsigned char* const field = OffsetField(self, index, base);
    if (field == nullptr) {
        return Constant(NFS_AT(sharedFloatZero));
    }
    return *reinterpret_cast<const float*>(field);
}

void* NFS_THISCALL PointerAt_73d530(void* self, int index,
                                    unsigned char* base) {
    unsigned char* const field = OffsetField(self, index, base);
    if (field == nullptr) {
        return nullptr;
    }
    return *reinterpret_cast<void**>(field);
}

// 0x0073D7D0 and 0x0073D810, vtable slots of 0x008B4C60 and 0x008B5170. The
// same field, with the description at +0x0C and the base at +0x18 taken from
// the object rather than from the caller.
float NFS_THISCALL FloatAt_73d7d0(void* self, int index) {
    unsigned char* const field = DescribedField(self, index);
    if (field == nullptr) {
        return Constant(NFS_AT(sharedFloatZero));
    }
    return *reinterpret_cast<const float*>(field);
}

void* NFS_THISCALL PointerAt_73d810(void* self, int index) {
    unsigned char* const field = DescribedField(self, index);
    if (field == nullptr) {
        return nullptr;
    }
    return *reinterpret_cast<void**>(field);
}

// 0x0073D760. The address of a cell of the two-dimensional table the object at
// +0x08 describes: the row count at +0x18, the row stride at +0x1C and the
// column count at +0x20, against the three pointers at +0x0C, +0x10 and +0x14.
// Any of the six being zero, or either index being out of range, answers null;
// both bounds are read signed.
void* NFS_THISCALL Locate_73d760(void* self, int row, int column) {
    void* const shape = At<void*>(self, 0x8);
    const int rows = At<int>(shape, 0x18);
    if (rows == 0) {
        return nullptr;
    }
    const int stride = At<int>(shape, 0x1c);
    if (stride == 0) {
        return nullptr;
    }
    const int columns = At<int>(shape, 0x20);
    if (columns == 0) {
        return nullptr;
    }
    if (At<void*>(self, 0xc) == nullptr) {
        return nullptr;
    }
    const int* const offsets = At<const int*>(self, 0x10);
    if (offsets == nullptr) {
        return nullptr;
    }
    unsigned char* const base = At<unsigned char*>(self, 0x14);
    if (base == nullptr) {
        return nullptr;
    }
    if (row >= rows) {
        return nullptr;
    }
    if (column >= columns) {
        return nullptr;
    }
    return base + offsets[column] + stride * row;
}

// -------------------------------------------------------------- buffers ----

// 0x0073D850, vtable slots 2 and 9 of 0x008B5170. Give the buffer at +0x1C
// back to the runtime and clear the three words that described it. The slot is
// cleared only on the path that freed something; the other two words are
// cleared either way, which is where the original's `je` lands.
void NFS_THISCALL ParameterAccessorBlend_ClearData(void* self) {
    auto* const blendObject = static_cast<::nfs::world::ParameterAccessorBlend*>(self);
    void* const buffer = blendObject->field_1c;
    if (buffer != nullptr) {
        CrtFree(buffer);
        blendObject->field_1c = nullptr;
    }
    At<unsigned>(self, 0x20) = 0u;
    blendObject->field_18 = 0u;
}

// 0x0073D880, vtable slot 5 of 0x008B5170. Take a buffer of the size the
// description at +0x08 of the object at +0x0C asks for. The size is read
// signed and a non-positive one asks for nothing.
void* NFS_THISCALL ParameterAccessorBlend_SetUpForNewLayer(void* self) {
    auto* const blendObject = static_cast<::nfs::world::ParameterAccessorBlend*>(self);
    void* const description = At<void*>(self, 0xc);
    if (description == nullptr) {
        return nullptr;
    }
    void* const shape = At<void*>(description, 0x8);
    if (shape == nullptr) {
        return nullptr;
    }
    const int size = At<int>(shape, 0x1c);
    if (size <= 0) {
        return reinterpret_cast<void*>(static_cast<unsigned>(size));
    }
    void* const buffer = CrtAlloc(static_cast<unsigned>(size));
    blendObject->field_1c = buffer;
    return buffer;
}

// 0x0073D8C0, vtable slot 12 of 0x008B5170. The same, with the three words at
// +0x24, +0x28 and +0x2C cleared first -- on every path, the failing ones
// included: the original writes them before it tests anything.
void* NFS_THISCALL ParameterAccessorBlendByDistance_SetUpForNewLayer(void* self) {
    auto* const obj = static_cast<ParameterAccessorBlendByDistance*>(self);
    void* const description = At<void*>(self, 0xc);
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x28) = 0u;
    obj->field_2c = 0u;
    if (description == nullptr) {
        return nullptr;
    }
    void* const shape = At<void*>(description, 0x8);
    if (shape == nullptr) {
        return nullptr;
    }
    const int size = At<int>(shape, 0x1c);
    if (size <= 0) {
        return reinterpret_cast<void*>(static_cast<unsigned>(size));
    }
    void* const buffer = CrtAlloc(static_cast<unsigned>(size));
    At<void*>(self, 0x1c) = buffer;
    return buffer;
}

// -------------------------------------------------------------- names ------

// 0x0073D2C0. Publish the names used by the two SimpleModelAnim axes.
unsigned SimpleModelAnim_Init() {
    auto& axes = SimpleModelAnimationAxes();
    axes[0].nameHash = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B4AC0)));
    axes[1].nameHash = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B4AA0, 0x8)));
    return axes[1].nameHash;
}

// 0x0073D4E0. Stop at the first match in table order.
bool IsKnownName_73d4e0(unsigned key) {
    for (const auto& axis : SimpleModelAnimationAxes()) {
        if (axis.nameHash == key) return true;
    }
    return false;
}

// -------------------------------------------------------------- phase ------

// 0x0073C980. Where in a five-hundred-second cycle the clock stands, as a
// fraction of a millisecond count.
//
// With neither the flag at 0x009B0FB9 nor anything pending, the answer is the
// constant at 0x008F8308 and the clock is not read at all. Otherwise the
// count at 0x009B0FE4 is folded modulo 0x1F7, scaled to milliseconds, offset
// by 0x009B0FC0 and added to the tick, and what is left modulo 0x7ACD8 is the
// answer.
//
// The original loads 0x009B42A4 into ecx just before the tick call and
// overwrites it with the answer on the next instruction. 0x0078B2C0 reads
// nothing out of ecx -- it is a call through the import slot and a subtraction
// -- so the load is dead and is not reproduced.
long double Phase_73c980() {
    if (NFS_OBJ(onlineManagerStorage, .field_19) == 0u &&
        net::AnyPending_78eba0() == 0u) {
        return Constant(NFS_AT(data_008F8308));
    }
    const unsigned remainder = NFS_OBJ(onlineManagerStorage, .field_44) % 0x1f7u;
    const unsigned offset =
        remainder * 0x3e8u - NFS_OBJ(onlineManagerStorage, .field_1C[1]);
    const unsigned position = (time::TicksSinceEpoch(nullptr) + offset) % 0x7acd8u;
    return AsUnsigned(static_cast<int>(position)) * Constant(NFS_AT(earlySharedFloat0p001));
}

// -------------------------------------------------------------- angles -----

// 0x0073CC80. Turn a fraction into the pair of angles the object keeps at
// +0x33E8 and +0x294: three hundred and fifty steps over the distance from
// one, truncated, and the same many steps short of 0x15E. The fraction comes
// from the caller only while the switch at 0x009B0A30 is clear; with it set,
// the one at 0x00904A14 is used instead. Both are copied as words and read
// back as floats, which is what the store and the following `fsub` say.
//
// The tail is a second, unrelated difference: one less whatever stands at
// +0x33EC, written to +0x33F0.
void NFS_THISCALL Setup_73cc80(void* self, float fraction) {
    if (NFS_OBJ(bss_009B0A30) != 0u) {
        ::nfs::StoreWord(self, 0x28c, Global<unsigned>(NFS_AT(data_00904A14)));
    } else {
        At<float>(self, 0x28c) = fraction;
    }
    const int steps = TruncateToInt(
        (static_cast<long double>(Constant(NFS_AT(sharedUnitAndBaseInterface))) -
         At<float>(self, 0x28c)) *
        Constant(NFS_AT(rdata_008B4A98)));
    At<int>(self, 0x33e8) = steps;
    At<int>(self, 0x294) = 0x15e - steps;
    At<float>(self, 0x33f0) =
        static_cast<float>(static_cast<long double>(Constant(NFS_AT(sharedUnitAndBaseInterface))) -
                           At<float>(self, 0x33ec));
}

// 0x0073CCF0. Scale the angle at +0x294 by the caller's factor into the pair
// of arrays at +0x33E4 and +0x33EC. The angle is converted as unsigned --
// `fild` and, on the sign bit, one turn of 2^32 added back.
void NFS_THISCALL Rain::StoreDriftAngle(Rain* self, int slot, float factor) {
    const int scaled =
        TruncateToInt(AsUnsigned(At<int>(self, 0x294)) * factor);
    At<float>(self, 0x33ec + static_cast<unsigned>(slot) * 4u) = factor;
    At<int>(self, 0x33e4 + static_cast<unsigned>(slot) * 4u) = scaled;
}

// -------------------------------------------------------------- seeding ----

// 0x0073CD30 initializes the list and advances the shared random stream.
void* NFS_THISCALL Construct_73cd30(void* self) {
    RainDropList list;
    SeedRainDropList(list, math::RandomSeed());
    __builtin_memcpy(self, &list, sizeof(list));
    return self;
}

// 0x0073CFA0. Read one seeded record out: its two words, the ratio of its two
// floats, its tag, and -- only when the caller asked for it -- the word that
// follows the record. The last one reaches one word past the record's own
// twenty-eight bytes, which is the first word of the next; the original reads
// it there and so does this.
void NFS_THISCALL Read_73cfa0(void* self, int index, unsigned* first,
                              unsigned* second, float* ratio, unsigned* tag,
                              unsigned* next) {
    unsigned char* const record =
        static_cast<unsigned char*>(self) + static_cast<unsigned>(index) * 0x1cu;
    *first = At<unsigned>(record, 0x4);
    *second = At<unsigned>(record, 0x8);
    *ratio = static_cast<float>(static_cast<long double>(At<float>(record, 0xc)) /
                                static_cast<long double>(At<float>(record, 0x10)));
    *tag = At<unsigned>(record, 0x14);
    if (next != nullptr) {
        *next = At<unsigned>(record, 0x1c);
    }
}

// 0x0073D060. The object's two words and the pair of live floats at 0x00904B3C
// and 0x00904B40. Those two are read out of the game's writable data, not
// folded in as literals: the original loads them every call.
void NFS_THISCALL Read_73d060(void* self, unsigned* first, unsigned* second,
                              float* third, float* fourth) {
    *first = At<unsigned>(self, 0x4);
    *second = At<unsigned>(self, 0x8);
    *third = Constant(::nfs::message::PixelationFirstSizeAddress());
    *fourth = Constant(::nfs::message::PixelationSecondSizeAddress());
}

// -------------------------------------------------------------- curves -----

// 0x0073DBE0. The value of a curve at the time this object has accumulated.
//
// The running value is one of two counters -- the flag at +0x0C picks which --
// scaled by 0.00025 and reduced by the accumulator at +0x04. Two conditions
// can throw the accumulator away before the value is used, and the original
// works both out on flags it set before the x87 arithmetic began, which is why
// the byte tests read as if they came first:
//
//   +0x0D set:  the caller's time below the shape's bound at +0x4C clears it;
//   +0x0E set:  a running value at or above the span at +0x08 clears it.
//
// Then the value picks one of three answers, all scaled by the shape's word at
// +0x48: at or below zero the word at +0x04, at or above the span the word at
// +0x34, and between them the curve at 0x0073DAB0 over the fraction.
//
// Which C++ comparison each `fcom`/`fnstsw` pair stands for is settled by
// where the unordered case goes, because C0 is set both by "below" and by
// "unordered" and the parity tests separate them. `test ah,0x41` with `jp`
// sends "above" and "unordered" the same way, so its complement is `<=`;
// `test ah,0x1` with `jne` sends "below" and "unordered" the same way, so its
// complement is `>=`. Both spellings answer false on a NaN, which is what the
// branches do.
//
// All three answers leave the coprocessor as they were made: every exit ends
// `fmul`, `ret 0x4` (0x0073DC47, 0x0073DC5C, 0x0073DC72), so the product is
// never rounded here. The one caller, 0x0074BC20, takes it wide.
long double NFS_THISCALL VisualLookEffect_UpdateActive(void* self, float time) {
    const long double counter =
        At<unsigned char>(self, 0xc) != 0u
            ? static_cast<long double>(NFS_OBJ(publishedWorldClockTicks))
            : static_cast<long double>(NFS_OBJ(publishedWallClockTicks));
    const long double value =
        counter * Constant(NFS_AT(sharedQuarterMillisecond)) - At<float>(self, 0x4);
    auto field = [self](unsigned offset) {
        return render::xbox360_environment::ReadVisualEffectFieldAtOffset(
            *At<attrib::CollectionHandle*>(self, 0), offset);
    };
    const float* shape = field(0);
    if (At<unsigned char>(self, 0xd) != 0u) {
        if (time < *field(0x4c)) {
            At<unsigned>(self, 0x4) = 0u;
        }
    }
    if (At<unsigned char>(self, 0xe) != 0u) {
        if (value >= At<float>(self, 0x8)) {
            At<unsigned>(self, 0x4) = 0u;
        }
    }
    shape = field(0);
    if (value <= Constant(NFS_AT(sharedFloatZero))) {
        return static_cast<long double>(*field(0x48)) *
               shape[1];
    }
    if (value >= At<float>(self, 0x8)) {
        return static_cast<long double>(*field(0x48)) *
               shape[13];
    }
    const float fraction = static_cast<float>(value / At<float>(self, 0x8));
    return math::BezierAt(fraction, shape) * *field(0x48);
}

// 0x0073DCB0. One step of the same curve, kept in the object at +0x08.
//
// An accumulator of zero at +0x04 means there is nothing to do and the stored
// value stands. Otherwise the distance from one is measured against the
// shape's word at +0x44: past it, the value snaps to the target at +0x0C and
// the accumulator is cleared; before zero, nothing happens; between them the
// distance becomes a fraction of that word and the curve is evaluated over it,
// mirrored when the value is above the target.
float NFS_THISCALL VisualLookEffectTarget_Update(void* self) {
    if (At<float>(self, 0x4) != 0.0f) {
        auto field = [self](unsigned offset) {
            return render::xbox360_environment::ReadVisualEffectFieldAtOffset(
                *At<attrib::CollectionHandle*>(self, 0), offset);
        };
        const float* const shape = field(0);
        float distance = static_cast<float>(
            static_cast<long double>(Constant(NFS_AT(data_008F8308))) -
            At<float>(self, 0x4));
        if (distance > *field(0x44)) {
            ::nfs::StoreWord(self, 0x8, At<unsigned>(self, 0xc));
            const float snapped = At<float>(self, 0x8);
            At<unsigned>(self, 0x4) = 0u;
            return snapped;
        }
        if (distance >= Constant(NFS_AT(sharedFloatZero))) {
            distance = static_cast<float>(static_cast<long double>(distance) /
                                          *field(0x44));
            if (At<float>(self, 0x8) > At<float>(self, 0xc)) {
                distance = static_cast<float>(
                    static_cast<long double>(Constant(NFS_AT(sharedUnitAndBaseInterface))) - distance);
            }
            At<float>(self, 0x8) = math::BezierAt(distance, shape);
        }
    }
    return At<float>(self, 0x8);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073a530, nfs::world::Gather_73a530);
NFS_DIAGNOSTIC_CODE(0x0073a530, nfs::world::Gather_73a530);
NFS_BIND_CODE(0x0073a570, nfs::world::Report_73a570);
NFS_DIAGNOSTIC_CODE(0x0073a570, nfs::world::Report_73a570);
NFS_BIND_CODE(0x0073a6c0, nfs::world::InRange_73a6c0);
NFS_DIAGNOSTIC_CODE(0x0073a6c0, nfs::world::InRange_73a6c0);
NFS_BIND_CODE(0x0073a710, nfs::world::Append_73a710);
NFS_DIAGNOSTIC_CODE(0x0073a710, nfs::world::Append_73a710);
NFS_BIND_CODE(0x0073ad90, nfs::world::ScaleColours);
NFS_DIAGNOSTIC_CODE(0x0073ad90, nfs::world::ScaleColours);
NFS_BIND_CODE(0x0073afa0, nfs::world::RemapColour);
NFS_DIAGNOSTIC_CODE(0x0073afa0, nfs::world::RemapColour);
NFS_BIND_CODE(0x0073b440, nfs::world::GetVinylLayerHash);
NFS_DIAGNOSTIC_CODE(0x0073b440, nfs::world::GetVinylLayerHash);
NFS_BIND_CODE(0x0073b800, nfs::world::Construct_73b800);
NFS_DIAGNOSTIC_CODE(0x0073b800, nfs::world::Construct_73b800);
NFS_BIND_CODE(0x0073b850, nfs::world::Retreat_73b850);
NFS_DIAGNOSTIC_CODE(0x0073b850, nfs::world::Retreat_73b850);
NFS_BIND_CODE(0x0073b880, nfs::world::Current_73b880);
NFS_DIAGNOSTIC_CODE(0x0073b880, nfs::world::Current_73b880);
NFS_BIND_CODE(0x0073b8e0, nfs::world::CurrentField_73b8e0);
NFS_DIAGNOSTIC_CODE(0x0073b8e0, nfs::world::CurrentField_73b8e0);
NFS_BIND_CODE(0x0073b910, nfs::world::CurrentPlus_73b910);
NFS_DIAGNOSTIC_CODE(0x0073b910, nfs::world::CurrentPlus_73b910);
NFS_BIND_CODE(0x0073bc00, nfs::world::initnet);
NFS_DIAGNOSTIC_CODE(0x0073bc00, nfs::world::initnet);
NFS_BIND_CODE(0x0073bc90, nfs::world::Halve_73bc90);
NFS_DIAGNOSTIC_CODE(0x0073bc90, nfs::world::Halve_73bc90);
NFS_BIND_CODE(0x0073c4b0, nfs::world::Read_73c4b0);
NFS_DIAGNOSTIC_CODE(0x0073c4b0, nfs::world::Read_73c4b0);
NFS_BIND_CODE(0x0073c590, nfs::world::IsWordZero_73c590);
NFS_DIAGNOSTIC_CODE(0x0073c590, nfs::world::IsWordZero_73c590);
NFS_BIND_CODE(0x0073c630, nfs::world::IndexAt<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0073c630, nfs::world::IndexAt<0xcu>);
NFS_BIND_CODE(0x0073c650, nfs::world::IndexAt<0x10u>);
NFS_DIAGNOSTIC_CODE(0x0073c650, nfs::world::IndexAt<0x10u>);
NFS_BIND_CODE(0x0073c980, nfs::world::Phase_73c980);
NFS_DIAGNOSTIC_CODE(0x0073c980, nfs::world::Phase_73c980);
NFS_BIND_CODE(0x0073cc80, nfs::world::Setup_73cc80);
NFS_DIAGNOSTIC_CODE(0x0073cc80, nfs::world::Setup_73cc80);
NFS_BIND_CODE(0x0073ccf0, nfs::world::Rain::StoreDriftAngle);
NFS_DIAGNOSTIC_CODE(0x0073ccf0, nfs::world::Rain::StoreDriftAngle);
NFS_BIND_CODE(0x0073cd30, nfs::world::Construct_73cd30);
NFS_DIAGNOSTIC_CODE(0x0073cd30, nfs::world::Construct_73cd30);
NFS_BIND_CODE(0x0073cfa0, nfs::world::Read_73cfa0);
NFS_DIAGNOSTIC_CODE(0x0073cfa0, nfs::world::Read_73cfa0);
NFS_BIND_CODE(0x0073d060, nfs::world::Read_73d060);
NFS_DIAGNOSTIC_CODE(0x0073d060, nfs::world::Read_73d060);
NFS_BIND_CODE(0x0073d090, nfs::world::Construct_73d090);
NFS_DIAGNOSTIC_CODE(0x0073d090, nfs::world::Construct_73d090);
NFS_BIND_CODE(0x0073d1a0, nfs::world::RecordAt_73d1a0);
NFS_DIAGNOSTIC_CODE(0x0073d1a0, nfs::world::RecordAt_73d1a0);
NFS_BIND_CODE(0x0073d2c0, nfs::world::SimpleModelAnim_Init);
NFS_DIAGNOSTIC_CODE(0x0073d2c0, nfs::world::SimpleModelAnim_Init);
NFS_BIND_CODE(0x0073d4e0, nfs::world::IsKnownName_73d4e0);
NFS_DIAGNOSTIC_CODE(0x0073d4e0, nfs::world::IsKnownName_73d4e0);
NFS_BIND_CODE(0x0073d510, nfs::world::FloatAt_73d510);
NFS_DIAGNOSTIC_CODE(0x0073d510, nfs::world::FloatAt_73d510);
NFS_BIND_CODE(0x0073d530, nfs::world::PointerAt_73d530);
NFS_DIAGNOSTIC_CODE(0x0073d530, nfs::world::PointerAt_73d530);
NFS_BIND_CODE(0x0073d760, nfs::world::Locate_73d760);
NFS_DIAGNOSTIC_CODE(0x0073d760, nfs::world::Locate_73d760);
NFS_BIND_CODE(0x0073d7d0, nfs::world::FloatAt_73d7d0);
NFS_DIAGNOSTIC_CODE(0x0073d7d0, nfs::world::FloatAt_73d7d0);
NFS_BIND_CODE(0x0073d810, nfs::world::PointerAt_73d810);
NFS_DIAGNOSTIC_CODE(0x0073d810, nfs::world::PointerAt_73d810);
NFS_BIND_CODE(0x0073d850, nfs::world::ParameterAccessorBlend_ClearData);
NFS_DIAGNOSTIC_CODE(0x0073d850, nfs::world::ParameterAccessorBlend_ClearData);
NFS_BIND_CODE(0x0073d880, nfs::world::ParameterAccessorBlend_SetUpForNewLayer);
NFS_DIAGNOSTIC_CODE(0x0073d880, nfs::world::ParameterAccessorBlend_SetUpForNewLayer);
NFS_BIND_CODE(0x0073d8c0, nfs::world::ParameterAccessorBlendByDistance_SetUpForNewLayer);
NFS_DIAGNOSTIC_CODE(0x0073d8c0, nfs::world::ParameterAccessorBlendByDistance_SetUpForNewLayer);
NFS_BIND_CODE(0x0073d920, nfs::world::ReadPair_73d920);
NFS_DIAGNOSTIC_CODE(0x0073d920, nfs::world::ReadPair_73d920);
NFS_BIND_CODE(0x0073db10, nfs::world::Construct_73db10);
NFS_DIAGNOSTIC_CODE(0x0073db10, nfs::world::Construct_73db10);
NFS_BIND_CODE(0x0073dbe0, nfs::world::VisualLookEffect_UpdateActive);
NFS_DIAGNOSTIC_CODE(0x0073dbe0, nfs::world::VisualLookEffect_UpdateActive);
NFS_BIND_CODE(0x0073dc80, nfs::world::Construct_73dc80);
NFS_DIAGNOSTIC_CODE(0x0073dc80, nfs::world::Construct_73dc80);
NFS_BIND_CODE(0x0073dcb0, nfs::world::VisualLookEffectTarget_Update);
NFS_DIAGNOSTIC_CODE(0x0073dcb0, nfs::world::VisualLookEffectTarget_Update);
NFS_BIND_CODE(0x0073dd70, nfs::world::Reset_73dd70);
NFS_DIAGNOSTIC_CODE(0x0073dd70, nfs::world::Reset_73dd70);

// Two neighbours of this run live elsewhere: 0x0073C020, which reads eax, edx
// and edi as arguments beside three stack words, in world/neuquantalter.cpp;
// and 0x0073DDA0, an SEH frame (`mov eax,fs:0`) around six frees and three
// attribute-handle releases, in world/worldhelpers2.cpp.
