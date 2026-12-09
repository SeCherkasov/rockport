#include "core/original_data/shared/intro_scene_gate.h"
#include "game/nis/blacklist_intro_nis_name.h"
#include "game/anim/scenes/scene_dispatch_tables.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/file/archives/resource_file.h"
#include "core/original_data/location.h"
#include "game/world/spatial/spacenode.h"
#include "game/memory/pools/slotpool.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/runtime/original_data/objects.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/pools/objpool.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
bool NFS_THISCALL EAGL4_DynamicLoader_GetNextSymbol(void* self, const char* name, int* place, void* result);
}  // namespace nfs::anim
namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory
namespace nfs::world {
void Delete_7514e0(void* node);
void NFS_THISCALL Destroy_753650(void* self);
}  // namespace nfs::world



// One run of 0x00444EB0..0x00447C50 -- the animation subsystem's own leaves,
// plus the small arithmetic the file they came from kept next to them.
//
// Nothing here is a family: what holds the block together is the address
// range, not a shape. Three things did repeat and are written once each --
// the guarded slot-pool opening (0x004454F0 and two more), the two-byte clear
// (0x004456E0 and 0x00445710) and the end-of-block address (0x004451A0 and its
// twin) -- and the rest is one body per address.
//
// The variable-length zero fill keeps its native string instructions.

namespace nfs::math {
void CrossProduct_444dc0(const float* a, const float* b, float* out);

}  // namespace nfs::math

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory


namespace nfs::str {
int CompareN(const char* left, const char* right, int count);
int Format(char* destination, const char* format, ...);
unsigned Hash(const char* text);
}  // namespace nfs::str

namespace nfs::memory {
}  // namespace nfs::memory

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// `rep stosd` then `rep stosb`, which is how the original spells a zero fill
// over a byte count it does not know. A loop here would become a call to
// memset, where the original calls nothing.
void FillZero(void* destination, unsigned count) {
    void* cursor = destination;
    unsigned words = count >> 2;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(words)
                     : "a"(0u)
                     : "memory");
    unsigned bytes = count & 3u;
    __asm__ volatile("rep stosb"
                     : "+D"(cursor), "+c"(bytes)
                     : "a"(0u)
                     : "memory");
}

// 0x00491E90 -- the attribute lookup both 0x004453B0 and 0x00447BD0 go
// through. `this` is the bank, the name selects the field, the third argument
// is a cursor the search advances, and the fourth points at sixteen bytes the
// call fills: the value lands at +0x00 and the object it belongs to at +0x08.
using FindFn = bool NFS_THISCALL(void* bank, const char* name, int* cursor,
                                 void* result);

// 0x00491F50 -- the same search with the sixteen bytes kept on its own stack;
// what comes back through the last argument is the +0x08 field of them.
using FindValueFn = bool NFS_THISCALL(void* bank, const char* name,
                                      int* cursor, unsigned* value);

const char* const kAnimationBank = reinterpret_cast<const char*>(NFS_AT_INT(rdata_00895478));

}  // namespace

// 0x00444EB0. The float scaled by the 65536.0f in .rdata, truncated toward
// zero by the CRT's _ftol, and divided by 360 -- a turn expressed as a
// sixteen-bit angle. The division is MSVC's reciprocal multiply with the
// add-back and the sign correction, which is what a signed `/ 360` is.
int bDegToShort(float value) {
    const float scaled = value * Global<const float>(::nfs::math::FixedPoint16ScaleAddress());
    return static_cast<int>(static_cast<long long>(scaled)) / 360;
}

// 0x00444EE0. Two floats scaled. The second element is read before the first
// is written, so the call survives destination == source; written the other
// way round it would not.
float* ScalePair_444ee0(float* destination, const float* source, float scale) {
    const float second = source[1];
    destination[0] = scale * source[0];
    destination[1] = second * scale;
    return destination;
}

// 0x00444F50. Four words into a block. Only the first goes through the
// coprocessor -- the other three are moved as they stand, whatever they hold.
float* StoreFour_444f50(float* destination, float first, unsigned second,
                        unsigned third, unsigned fourth) {
    unsigned* const words = reinterpret_cast<unsigned*>(destination);
    destination[0] = first;
    words[1] = second;
    words[2] = third;
    words[3] = fourth;
    return destination;
}

// 0x00444F70. Sixteen bytes copied, every one of the four read before any is
// written, so destination == source is allowed. Two travel through the
// coprocessor and two do not, which is the original's own division of labour.
float* CopyFour_444f70(float* destination, const float* source) {
    const unsigned* const in = reinterpret_cast<const unsigned*>(source);
    unsigned* const out = reinterpret_cast<unsigned*>(destination);
    const float second = source[1];
    const unsigned fourth = in[3];
    const float third = source[2];
    const unsigned first = in[0];
    destination[1] = second;
    out[0] = first;
    destination[2] = third;
    out[3] = fourth;
    return destination;
}

// 0x00445100. One bit out of the bitmap at +0x04. The answer is the masked
// byte, not a zero-or-one: the caller tests it, it does not store it. The
// shift that picks the byte is arithmetic, so a negative index reaches below
// the bitmap rather than above it.
unsigned NFS_THISCALL TestBit_445100(void* self, int index) {
    const unsigned char* const bits = At<const unsigned char*>(self, 0x4);
    const unsigned byte = bits[index >> 3];
    return byte & (1u << (index & 7));
}

// 0x00445160. The address eight bytes past the object, rounded up to the
// alignment the caller names. `dec`/`not` on the alignment is -alignment for
// the powers of two this is called with.
unsigned NFS_THISCALL AlignEnd_445160(void* self, unsigned align) {
    const unsigned base = reinterpret_cast<unsigned>(self);
    return (base + align + 7) & ~(align - 1);
}

// 0x00445170. What 0x004451A0 answers, less what 0x00445160 answers: the room
// left in the block once the aligned header is taken off it.
unsigned NFS_THISCALL Remaining_445170(void* self, unsigned align) {
    const unsigned base = reinterpret_cast<unsigned>(self);
    const unsigned aligned = (base + align + 7) & ~(align - 1);
    return At<unsigned>(self, 0x4) - aligned + base + 8;
}

// 0x004451A0 and its twin 0x004451B0. The end of the block: the object, its
// eight-byte header and the length kept at +0x04.
unsigned NFS_THISCALL End_4451a0(void* self) {
    return At<unsigned>(self, 0x4) + reinterpret_cast<unsigned>(self) + 8;
}

// 0x004452A0. The record at an index, records of 0x70 bytes starting 0x10 in.
unsigned NFS_THISCALL RecordAt_4452a0(void* self, unsigned index) {
    return reinterpret_cast<unsigned>(self) + 0x10 + index * 0x70;
}

// 0x004452C0. Twelve times the argument, spelled lea/shl.
unsigned TimesTwelve_4452c0(unsigned count) {
    return count * 12u;
}

// 0x004452D0. The same twelve times the field at +0x08.
unsigned NFS_THISCALL FieldTimesTwelve_4452d0(void* self) {
    return At<unsigned>(self, 0x8) * 12u;
}

// 0x004453B0. The "AnimationBank" field of a bank, searched from the cursor
// the caller supplies. The value slot is left untouched on the way in: the
// original opens four bytes and passes them without writing them, and reaches
// them only through the `and` that the search's own answer drives. A miss
// gives zero because `neg`/`sbb` turns the false into a zero mask.
unsigned Lookup_4453b0(void* bank, int* cursor) {
    unsigned value;
    const bool found =
        ::nfs::CodeAt<FindValueFn>(0x00491f50u)(bank, kAnimationBank, cursor, &value);
    return found ? value : 0u;
}

// 0x004453E0. The same lookup started from the beginning, the cursor being a
// zero of its own rather than the caller's.
unsigned Lookup_4453e0(void* bank) {
    int cursor = 0;
    unsigned value;
    const bool found =
        ::nfs::CodeAt<FindValueFn>(0x00491f50u)(bank, kAnimationBank, &cursor, &value);
    return found ? value : 0u;
}

// The slot pool opened once and remembered: a byte says whether it has been
// opened, a word holds it, and every call runs the pool through the adapter at
// 0x00466340 whether it opened it or not. Three addresses share the shape and
// differ in the four numbers and the name.
template <auto Ready, auto Slot, unsigned Size, unsigned Count,
          auto Name>
void* OpenPoolOnce() {
    if (Global<unsigned char>(Ready.Address()) == 0) {
        Global<void*>(Slot.Address()) =
            ::nfs::Named<void*(unsigned, unsigned, const char*, unsigned)>(&::nfs::memory::OpenNamedPool_4662e0)(Size, Count, reinterpret_cast<const char*>(Name.Address()), 0u);
        Global<unsigned char>(Ready.Address()) = 1;
    }
    return reinterpret_cast<::nfs::memory::SlotPool*>(Global<void*>(Slot.Address()))->Allocate();
}

// 0x004455F0. A linear scan of the pairs at +0xC9C for a key, answering the
// word that follows the one that matched. The miss is -1, and it is reached
// from the empty case as well: the count at +0x14 is read signed and a count
// of zero or less falls straight through to it.
unsigned NFS_THISCALL FindByKey_4455f0(void* self, unsigned key) {
    const int count = At<int>(self, 0x14);
    for (int index = 0; index < count; ++index) {
        if (At<unsigned>(self, 0xc9c + static_cast<unsigned>(index) * 8) == key) {
            return At<unsigned>(self, 0xca0 + static_cast<unsigned>(index) * 8);
        }
    }
    return 0xffffffffu;
}

// Two bytes cleared, and the object handed back. 0x004456E0 does it at the
// front of the object and 0x00445710 at +0x2C.
template <unsigned Offset>
void* NFS_THISCALL ClearTwoBytes(void* self) {
    At<unsigned char>(self, Offset) = 0;
    At<unsigned char>(self, Offset + 1) = 0;
    return self;
}

// 0x00445780. One word stored at +0x3C and the other two handed on to
// 0x0064ABE0 with the same `this`: ResourceFile owns the allocation settings.
void NFS_THISCALL StoreThenForward_445780(void* self, unsigned first,
                                          unsigned second, void* third) {
    At<unsigned>(self, 0x3c) = first;
    static_cast<file::ResourceFile*>(self)->SetAllocation(
        second, static_cast<const char*>(third));
}

// Native startup seeds a one-slot dispatch on this static animation record.
struct AnimationStartupDispatch { unsigned table; };

__attribute__((naked, noipa))
void InitializeAnimationStartupDispatch() {
    asm volatile("movl $%c[table],%c[object]\n\tret"
                 : : [object] "i"(NFS_AT(data_008EC438)),
                     [table] "i"(NFS_AT(animationStartupDispatch)) : "memory");
}

__attribute__((naked, noipa))
AnimationStartupDispatch* NFS_THISCALL DeleteAnimationStartupDispatch(AnimationStartupDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(animationStartupDispatch), &memory::runtime::ReleaseUnspecified);
}

// 0x00445A30. Which name the intro sequence should be loaded under. The flag
// word at 0x009260C0 shuts the whole thing off; the caller's own flag hands
// the name straight back; otherwise a name beginning with the ten characters
// of "IntroNisBL" is answered with "IntroNis07" and anything else with itself.
// Both strings are the image's own -- the answer is compared by address
// further up, so a copy of ours would not do.
const char* NFS_STDCALL PickName_445a30(unsigned flag, const char* name,
                                        unsigned* out) {
    *out = 0;
    if (::nfs::IntroSceneGate() != 0) {
        return nullptr;
    }
    if (flag != 0) {
        *out = 0;
        return name;
    }
    *out = 0;
    if (str::CompareN(name, ::nfs::nis::BlacklistIntroNisName(), 10) == 0) {
        return reinterpret_cast<const char*>(NFS_AT_INT(data_008EC278));
    }
    return name;
}

// 0x00445C50. The pool at 0x0090D9DC through the same adapter, with no
// opening step: this one is opened elsewhere.
void* Adapt_445c50() {
    return reinterpret_cast<::nfs::memory::SlotPool*>(NFS_OBJ(data_0090D9DC, .field_00))->Allocate();
}

// 0x00445DE0. The flag word spelled out into the caller's buffer, one name per
// bit and a closing ")" whether any bit was set or not. The buffer is zeroed
// over the length given first, and every append reads the buffer back as one
// of its own arguments -- "%s%s," with the buffer twice, which is how the
// original grows a list in place.
void NFS_STDCALL FormatFlags_445de0(unsigned flags, char* buffer,
                                    unsigned size) {
    const char* const separator = reinterpret_cast<const char*>(NFS_AT_INT(rdata_008934BC));
    FillZero(buffer, size);
    if ((flags & 0x8u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_008934C4)));
    }
    if ((flags & 0x10u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_008934A0)));
    }
    if ((flags & 0x20u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089348C)));
    }
    if ((flags & 0x40u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_00893478)));
    }
    if ((flags & 0x80u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089345C)));
    }
    if ((flags & 0x100u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_00893440)));
    }
    if ((flags & 0x200u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_00893424)));
    }
    if ((flags & 0x400u) != 0) {
        str::Format(buffer, separator, buffer,
                    reinterpret_cast<const char*>(NFS_AT_INT(rdata_00893400)));
    }
    str::Format(buffer, separator, buffer,
                reinterpret_cast<const char*>(NFS_AT_INT(rdata_008933E8, 0x14)));
}

// 0x004465A0. The hash of "CHARACTERSHADOW" looked up once and remembered at
// 0x0090D9E8.
unsigned StoreLookup_4465a0() {
    const unsigned key = str::Hash(reinterpret_cast<const char*>(NFS_AT_INT(rdata_00893508)));
    const unsigned found =
        ::nfs::CodeAt<unsigned(unsigned, unsigned, unsigned)>(0x00503400u)(key, 1u, 0u);
    Global<unsigned>(NFS_AT(data_0090D9E8)) = found;
    return found;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CrossProduct_444dc0Fn = decltype(::nfs::math::CrossProduct_444dc0);
using ::nfs::math::SquareRootRawFn;

// 0x004470E0. An orthonormal frame built from a direction and a reference: the
// direction is copied into the middle vector, the first vector is their cross
// product normalised, and the third is the cross of the first two. The fourth
// word of each of the three is zeroed.
//
// The normalisation asks twice. A squared length equal to the zero in .rdata
// gives that zero as the scale; otherwise the root is taken and compared to
// the same zero, and only a root that differs from it is divided into the one
// next to it. Both comparisons are the original's, in the original's order:
// the second is not implied by the first.
void BuildBasis_4470e0(const float* direction, const float* reference,
                       float* out) {
    const float zero = Global<const float>(NFS_AT(sharedFloatZero));
    float* const middle = out + 4;

    middle[0] = direction[0];
    middle[1] = direction[1];
    middle[2] = direction[2];
    middle[3] = 0.0f;
    ::nfs::Named<CrossProduct_444dc0Fn>(&::nfs::math::CrossProduct_444dc0)(middle, reference, out);
    out[3] = 0.0f;

    const float length =
        out[0] * out[0] + out[1] * out[1] + out[2] * out[2];
    float scale;
    if (length == zero) {
        scale = zero;
    } else {
        const float root = ::nfs::Named<SquareRootRawFn>(&::nfs::math::SquareRootRaw)(length);
        scale = (root == zero) ? zero : Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) / root;
    }

    out[0] = scale * out[0];
    out[1] = scale * out[1];
    out[2] = scale * out[2];

    ::nfs::Named<CrossProduct_444dc0Fn>(&::nfs::math::CrossProduct_444dc0)(out, middle, out + 8);
    out[11] = 0.0f;
}

// 0x004471C0. A heap block whose flags are the low nibble of 0x00904A00 with
// 0x2000 set. Two arguments come off the stack and only the first is looked
// at.
void* NFS_THISCALL CarLoader_AllocateUserMemory(void* /*self*/, unsigned size, unsigned) {
    const unsigned flags = (NFS_OBJ(carStreamingHeapWord) & 0xfu) | 0x2000u;
    return memory::HeapAlloc(size, flags);
}

// 0x00447BD0. The "Skeleton" field of the bank at +0x1C: its name is kept at
// +0x10 and hashed into +0x14, the object it belongs to goes to +0x24 and
// +0x08 records whether there was one.
//
// The sixteen bytes the search fills are opened here rather than by the search
// -- this is 0x00491E90 directly, not the 0x00491F50 wrapper -- and only two of
// the four words are cleared beforehand, the two that are read afterwards.


}  // namespace nfs::anim

NFS_BIND_CODE(0x00444eb0, nfs::anim::bDegToShort);
NFS_DIAGNOSTIC_CODE(0x00444eb0, nfs::anim::bDegToShort);
NFS_BIND_CODE(0x00444ee0, nfs::anim::ScalePair_444ee0);
NFS_DIAGNOSTIC_CODE(0x00444ee0, nfs::anim::ScalePair_444ee0);
NFS_BIND_CODE(0x00444f50, nfs::anim::StoreFour_444f50);
NFS_DIAGNOSTIC_CODE(0x00444f50, nfs::anim::StoreFour_444f50);
NFS_BIND_CODE(0x00444f70, nfs::anim::CopyFour_444f70);
NFS_DIAGNOSTIC_CODE(0x00444f70, nfs::anim::CopyFour_444f70);
NFS_BIND_CODE(0x00445100, nfs::anim::TestBit_445100);
NFS_DIAGNOSTIC_CODE(0x00445100, nfs::anim::TestBit_445100);
NFS_BIND_CODE(0x00445160, nfs::anim::AlignEnd_445160);
NFS_DIAGNOSTIC_CODE(0x00445160, nfs::anim::AlignEnd_445160);
NFS_BIND_CODE(0x00445170, nfs::anim::Remaining_445170);
NFS_DIAGNOSTIC_CODE(0x00445170, nfs::anim::Remaining_445170);
NFS_BIND_CODE(0x004451a0, nfs::anim::End_4451a0);
NFS_DIAGNOSTIC_CODE(0x004451a0, nfs::anim::End_4451a0);
NFS_BIND_CODE(0x004451b0, nfs::anim::End_4451a0);
NFS_DIAGNOSTIC_CODE(0x004451b0, nfs::anim::End_4451a0);
NFS_BIND_CODE(0x004452a0, nfs::anim::RecordAt_4452a0);
NFS_DIAGNOSTIC_CODE(0x004452a0, nfs::anim::RecordAt_4452a0);
NFS_BIND_CODE(0x004452c0, nfs::anim::TimesTwelve_4452c0);
NFS_DIAGNOSTIC_CODE(0x004452c0, nfs::anim::TimesTwelve_4452c0);
NFS_BIND_CODE(0x004452d0, nfs::anim::FieldTimesTwelve_4452d0);
NFS_DIAGNOSTIC_CODE(0x004452d0, nfs::anim::FieldTimesTwelve_4452d0);
NFS_BIND_CODE(0x004453b0, nfs::anim::Lookup_4453b0);
NFS_DIAGNOSTIC_CODE(0x004453b0, nfs::anim::Lookup_4453b0);
NFS_BIND_CODE(0x004453e0, nfs::anim::Lookup_4453e0);
NFS_DIAGNOSTIC_CODE(0x004453e0, nfs::anim::Lookup_4453e0);
NFS_BIND_CODE(0x004454f0, nfs::anim::OpenPoolOnce<NFS_COPY_LOCATION(data_0090D9B4), NFS_COPY_LOCATION(data_0090D9B0), 0x3cu, 0x51u, NFS_COPY_LOCATION(rdata_00893368)>);
NFS_DIAGNOSTIC_CODE(0x004454f0, nfs::anim::OpenPoolOnce<NFS_COPY_LOCATION(data_0090D9B4), NFS_COPY_LOCATION(data_0090D9B0), 0x3cu, 0x51u, NFS_COPY_LOCATION(rdata_00893368)>);
NFS_BIND_CODE(0x004455f0, nfs::anim::FindByKey_4455f0);
NFS_DIAGNOSTIC_CODE(0x004455f0, nfs::anim::FindByKey_4455f0);
NFS_BIND_CODE(0x004456e0, nfs::anim::ClearTwoBytes<0x0u>);
NFS_DIAGNOSTIC_CODE(0x004456e0, nfs::anim::ClearTwoBytes<0x0u>);
NFS_BIND_CODE(0x00445710, nfs::anim::ClearTwoBytes<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00445710, nfs::anim::ClearTwoBytes<0x2cu>);
NFS_BIND_CODE(0x00445780, nfs::anim::StoreThenForward_445780);
NFS_DIAGNOSTIC_CODE(0x00445780, nfs::anim::StoreThenForward_445780);
NFS_BIND_CODE(0x00445a30, nfs::anim::PickName_445a30);
NFS_DIAGNOSTIC_CODE(0x00445a30, nfs::anim::PickName_445a30);
NFS_BIND_CODE(0x00445c50, nfs::anim::Adapt_445c50);
NFS_DIAGNOSTIC_CODE(0x00445c50, nfs::anim::Adapt_445c50);
NFS_BIND_CODE(0x00445de0, nfs::anim::FormatFlags_445de0);
NFS_DIAGNOSTIC_CODE(0x00445de0, nfs::anim::FormatFlags_445de0);
NFS_BIND_CODE(0x004465a0, nfs::anim::StoreLookup_4465a0);
NFS_DIAGNOSTIC_CODE(0x004465a0, nfs::anim::StoreLookup_4465a0);
NFS_BIND_CODE(0x004470e0, nfs::anim::BuildBasis_4470e0);
NFS_DIAGNOSTIC_CODE(0x004470e0, nfs::anim::BuildBasis_4470e0);
NFS_BIND_CODE(0x004471c0, nfs::anim::CarLoader_AllocateUserMemory);
NFS_DIAGNOSTIC_CODE(0x004471c0, nfs::anim::CarLoader_AllocateUserMemory);
NFS_BIND_CODE(0x00447690, nfs::anim::OpenPoolOnce<NFS_COPY_LOCATION(data_0090DA6C), NFS_COPY_LOCATION(data_0090DA68), 0x14u, 0x8u, NFS_COPY_LOCATION(rdata_008935A8)>);
NFS_DIAGNOSTIC_CODE(0x00447690, nfs::anim::OpenPoolOnce<NFS_COPY_LOCATION(data_0090DA6C), NFS_COPY_LOCATION(data_0090DA68), 0x14u, 0x8u, NFS_COPY_LOCATION(rdata_008935A8)>);
NFS_BIND_CODE(0x004493d0, nfs::anim::DeleteAnimationStartupDispatch);
NFS_DIAGNOSTIC_CODE(0x004493d0, nfs::anim::DeleteAnimationStartupDispatch);
NFS_BIND_CODE(0x0088df50, nfs::anim::InitializeAnimationStartupDispatch);
NFS_DIAGNOSTIC_CODE(0x0088df50, nfs::anim::InitializeAnimationStartupDispatch);
