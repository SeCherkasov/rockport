#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/hook.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/original_data/location.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/anim/legacy/class_008958b8.h"
#include "game/anim/legacy/class_00895a38.h"
#include "game/anim/legacy/class_00895c98.h"
#include "game/anim/original_data/objects.h"
#include "game/anim/resources/sized_allocation_freelists.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep05 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// Group A: per-kind constructors. Each zeroes a fixed field set, stamps the
// kind's vtable pointer at +0 and (where present) a numeric kind id at +8.
// Two pairs turned out byte-identical past the vtable/kind-id constants --
// MSVC 7.1 instantiated the same constructor body once per kind and never
// folded the copies -- so those two pairs share one template each; the rest
// differ in field count or field width and are written out individually.

// Twins: 0x00496B00 (vtable_00895868, kind 0x11) and 0x004977A0
// (vtable_00895908, kind 0x13). Zeroes +4/+c/+10/+14/+20/+24/+28/+2c, sets
// +18/+1c to -1, stamps vtable at +0 and KindId at +8.
template <auto Vtable, unsigned KindId>
void* NFS_THISCALL ConstructKindA(void* self) {
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = KindId;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0xffffffffu;
    At<unsigned>(self, 0x1c) = 0xffffffffu;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    return self;
}

// 0x00497080 (vtable_008958b8, kind 0x12): shape of ConstructKindA plus four
// extra trailing zero fields, and +0x28 is -1 here instead of 0 -- not a twin
// of ConstructKindA, a related but larger variant.
void* NFS_THISCALL Construct_497080(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_008958B8*>(self);
    obj->field_0 = NFS_AT(rdata_00895868, 0x50);
    obj->field_4 = 0;
    obj->field_8 = 0x12u;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0xffffffffu;
    At<unsigned>(self, 0x1c) = 0xffffffffu;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0xffffffffu;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
    return self;
}

// 0x00499900 (vtable_00895a38, kind 0x6).
void* NFS_THISCALL Construct_499900(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_00895A38*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00895A38);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x28) = 0xffffffffu;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    obj->field_7d = 0;
    obj->field_7c = 0;
    At<unsigned>(self, 0x8) = 0x6u;
    return self;
}

// 0x0049A320 (vtable_00895ac8, kind 0xe).
void* NFS_THISCALL Construct_49a320(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00895AC8);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned short>(self, 0x10) = 0;
    At<unsigned char>(self, 0x15) = 1;
    At<unsigned>(self, 0x8) = 0xeu;
    return self;
}

// 0x0049C890 (vtable_00895c48, kind 0x2): +0x10 is a byte set to 1, not the
// word-zero of ConstructKindB.
void* NFS_THISCALL Construct_49c890(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00895C48);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned char>(self, 0x10) = 1;
    At<unsigned>(self, 0x8) = 0x2u;
    return self;
}

// 0x0049CB60 (vtable_00895cd8, kind 0x7).
void* NFS_THISCALL Construct_49cb60(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_00895C98*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(animationKind07Dispatch);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned char>(self, 0x18) = 0;
    obj->field_19 = 1;
    At<unsigned>(self, 0x8) = 0x7u;
    return self;
}

// 0x0049CE10 (vtable_00895d58, kind 0x10): +0x10 is a full dword zero, not
// the word-zero of ConstructKindB or the byte-1 of Construct_49c890.
void* NFS_THISCALL Construct_49ce10(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(animationKind10Dispatch);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x8) = 0x10u;
    return self;
}

// 0x0049A4D0 (vtable_00895b20, kind 0x8) and 0x0049C230 (vtable_00895c00,
// kind 0x9) are a related pair -- 0x0049C230's field set is 0x0049A4D0's
// shifted down by 0x10 and missing its last field -- but not an exact twin,
// so both are written out in full rather than forced into one template.
void* NFS_THISCALL Construct_49a4d0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(animationKind08Dispatch);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0xffffff9cu;
    At<unsigned>(self, 0x48) = 0x3f800000u;
    At<unsigned>(self, 0x4c) = 0;
    At<unsigned>(self, 0x50) = 0;
    At<unsigned>(self, 0x54) = 0xffffff9cu;
    At<unsigned char>(self, 0x68) = 0;
    At<unsigned>(self, 0x7c) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x8) = 0x8u;
    return self;
}

void* NFS_THISCALL Construct_49c230(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(cyclicPosePairDispatch);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0xffffff9cu;
    At<unsigned>(self, 0x38) = 0x3f800000u;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x44) = 0xffffff9cu;
    At<unsigned char>(self, 0x58) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x8) = 0x9u;
    return self;
}

// 0x0048D320 (called by 0x004A5EC0): test bit `index` of a bitset array
// pointed to by self.
bool NFS_THISCALL TestBit_48d320(void* self, int index) {
    const int word = index >> 5;  // `sar eax,0x5`, not `shr`
    return (At<unsigned>(self, static_cast<unsigned>(word) * 4u) &
            (1u << (static_cast<unsigned>(index) & 0x1fu))) != 0;
}

// ---------------------------------------------------------------------------
// Group H: seven copies of the same "count as float" accessor -- vtable
// slot 4 of five different kind vtables, plus two more reached only by
// address. `this+0xc` names another object; if that object's field@0x8 (an
// array pointer) is null, the count is a plain word field at FieldOffset;
// otherwise the count is (array[word-field-value - 1] + 1). Written to the
// float out-param, and returning true (AL=1) the way the original leaves it.

template <unsigned FieldOffset, bool WrapToWord>
bool NFS_THISCALL FloatOfCount(void* self, float* out) {
    unsigned char* obj = At<unsigned char*>(self, 0xc);
    unsigned char* array = At<unsigned char*>(obj, 0x8);
    unsigned value;
    if (array == nullptr) {
        value = At<unsigned short>(obj, FieldOffset);
    } else {
        const unsigned count = At<unsigned short>(obj, FieldOffset);
        const unsigned raw = At<unsigned short>(array, count * 2u - 4u);
        value = WrapToWord ? static_cast<unsigned short>(raw + 1u) : (raw + 1u);
    }
    *out = static_cast<float>(static_cast<int>(value));
    return true;
}
namespace {

// ---------------------------------------------------------------------------
// Group B: bit-packed record-layout arithmetic. A kind descriptor stores a
// bit width `bw` and one or more element counts as small fields; these
// functions compute the byte span a variable-width sub-array occupies, or
// the address of one block within it. `RoundDownEven` mirrors the
// `and x, 0xFFFFFFFE` the original ends each formula with.

inline unsigned RoundDownEven(unsigned x) { return x & ~1u; }

}  // namespace

// 0x00494AC0: end of the last block for count-at-byte6, bw-at-0x10, with the
// numerator being the word capacity at +4. Quotient/remainder come from an
// actual DIV (not a shift) even though the divisor is a power of two.
void* NFS_THISCALL EndOfBlocks3_494ac0(void* self) {
    const unsigned bw = At<unsigned char>(self, 0x10);
    const unsigned cap = At<unsigned short>(self, 0x4);
    const unsigned count = At<unsigned char>(self, 0x6);
    const unsigned divisor = 1u << bw;
    const unsigned quotient = cap / divisor;
    const unsigned remainder = cap % divisor;
    const unsigned span = RoundDownEven(((1u << bw) + 1u) * count * 3u + 1u);
    unsigned char* result = static_cast<unsigned char*>(self) + span * quotient + count * 3u * 4u + 0x12u;
    if (remainder != 0) {
        result += (remainder + 1u) * count * 3u;
    }
    return result;
}

// 0x00494B10: 0x00494AC0's result, plus the byte at +7, rounded down even.
void* NFS_THISCALL EndOfBlocks3Aligned_494b10(void* self) {
    unsigned char* result = static_cast<unsigned char*>(EndOfBlocks3_494ac0(self));
    const unsigned extra = At<unsigned char>(self, 0x7);
    return reinterpret_cast<unsigned char*>(RoundDownEven(
        static_cast<unsigned>(reinterpret_cast<unsigned>(result) + extra + 1u)));
}

// 0x00494E00: outStart = self+0x10; outEnd = outStart + byte@6 * 0xe.
void NFS_THISCALL ComputeRange_494e00(void* self, void** outStart, void** outEnd) {
    unsigned char* start = static_cast<unsigned char*>(self) + 0x10;
    *outStart = start;
    const unsigned count = At<unsigned char>(self, 0x6);
    *outEnd = start + count * 0xeu;
}

// 0x00496FB0: end-of-blocks for the byte-count-at-6 BlockSpan3 family
// (numerator: word capacity at +4, via DIV), tail multiplier count*16, with
// the remainder correction but *no* count-zero correction (unlike
// 0x00494FA0/0x00495C40).
void* NFS_THISCALL EndOfBlocks3Shift_496fb0(void* self) {
    const unsigned bw = At<unsigned char>(self, 0x10);
    const unsigned cap = At<unsigned short>(self, 0x4);
    const unsigned count = At<unsigned char>(self, 0x6);
    const unsigned divisor = 1u << bw;
    const unsigned quotient = cap / divisor;
    const unsigned remainder = cap % divisor;
    const unsigned span = RoundDownEven(((1u << bw) + 1u) * count * 3u + 1u);
    unsigned char* result = static_cast<unsigned char*>(self) + span * quotient + (count << 4) + 0x12u;
    if (remainder != 0) {
        result += (remainder + 1u) * count * 3u;
    }
    return result;
}

// 0x00497000: 0x00496FB0's result, plus the byte at +7, rounded down even
// (mirrors 0x00494B10's relationship to 0x00494AC0).
void* NFS_THISCALL EndOfBlocks3ShiftAligned_497000(void* self) {
    unsigned char* result = static_cast<unsigned char*>(EndOfBlocks3Shift_496fb0(self));
    const unsigned extra = At<unsigned char>(self, 0x7);
    return reinterpret_cast<unsigned char*>(RoundDownEven(
        static_cast<unsigned>(reinterpret_cast<unsigned>(result) + extra + 1u)));
}

// 0x0049C990 (called by 0x0049C8F0): scatters `count` (word@+4) values from
// an internal dword table into the caller's array, permuted through a word
// index table at self+8. The internal table's base is computed the same
// roundabout way the original builds it.
unsigned NFS_THISCALL ScatterByIndexTable_49c990(void* self, unsigned n, unsigned* out) {
    const unsigned count = At<unsigned short>(self, 0x4);
    const unsigned roundedCountPlus1 = (count + 1u) & ~1u;
    unsigned char* base = static_cast<unsigned char*>(self)
        + (roundedCountPlus1 + count * n * 2u + 4u) * 2u;
    for (unsigned i = 0; i < count; ++i) {
        const unsigned srcIndex = At<unsigned short>(self, i * 2u + 8u);
        const unsigned value = At<unsigned>(base, i * 4u);
        out[srcIndex] = value;
    }
    return count;
}

// ---------------------------------------------------------------------------
// Group J: assorted setters, initializers and flag-to-index mappings.

// Twins: 0x00494770 (vtable_00895770 slot 16) and 0x0049A280
// (vtable_00895a38 slot 32). Byte-identical: self+0xc=value, self+0x10 and
// +0x14 zeroed. The original leaves eax=0 at return (the last of the two
// zero-writes), not `this`.
unsigned NFS_THISCALL SetValueResetTail(void* self, unsigned value) {
    At<unsigned>(self, 0xc) = value;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    return 0u;
}

// 0x0049D7A0 (vtable_00895ac8 slot 16): copies a pointer and a word from
// `source`, inverts source's low flag bit into +0x14, and reuses
// FlagToIndex_49a3d0's mapping into +0x15 -- returning that index in eax,
// not `this` (the original leaves eax set from the last branch it took).
unsigned char NFS_THISCALL InitFromSourceFlags_49d7a0(void* self, const void* source) {
    At<const void*>(self, 0xc) = source;
    At<unsigned short>(self, 0x10) = 0;
    At<unsigned short>(self, 0x12) = At<unsigned short>(source, 0x6);
    const unsigned char sourceFlags = At<unsigned char>(source, 0x8);
    At<unsigned char>(self, 0x14) = static_cast<unsigned char>((~sourceFlags) & 1u);
    unsigned char index;
    if (sourceFlags & 0x8u) {
        index = 1u;
    } else if (sourceFlags & 0x10u) {
        index = 2u;
    } else if (sourceFlags & 0x20u) {
        index = 4u;
    } else {
        index = (sourceFlags & 0x40u) ? 8u : 1u;
    }
    At<unsigned char>(self, 0x15) = index;
    return index;
}

// ---------------------------------------------------------------------------
// Group K: a small bump/freelist allocator, two independent schemes sharing
// one bump pointer (ds:0x00911760). The size-class scheme keys a freelist-
// head table (ds:0x00911768) and a block-size table (ds:0x008ee4e8, word
// per class) by a caller-supplied class index; the shift scheme keys a
// second freelist-head table (ds:0x00911360) by `size >> 4` and stores the
// class index as a tag 4 bytes before the block it allocates. All six are
// vtable_00895528 slots (or, for 0x0049CF40, an unreferenced plain leaf);
// none of the bodies ever read `this` even where the slot makes them
// thiscall by dispatch convention, so `self` is accepted and ignored.

// 0x0049CF10 (vtable_00895528 slot 19): bytes-in-use in the whole arena.
unsigned NFS_THISCALL FreelistUsedBytes_cf10(void* self) {
    (void)self;
    return *::nfs::Opaque(&::nfs::anim::AnimationPoolCursor()) -
           reinterpret_cast<unsigned>(*::nfs::Opaque(&::nfs::anim::AnimationPoolBase()));
}

// 0x0049CF80 (vtable_00895528 slot 23): pop a block off `sizeClass`'s
// freelist, priming it first (bump-allocate then push, same as
// PrimeFreelistSlot_cf40) when the list is empty.
void* NFS_THISCALL AllocateFromFreelistOrBump_cf80(void* self, unsigned sizeClass) {
    (void)self;
    unsigned* freelistHeads = nfs::OpaqueAt<unsigned>(NFS_AT(bss_00911768));
    unsigned head = freelistHeads[sizeClass];
    if (head == 0) {
        const unsigned short blockSize = nfs::OpaqueAt<unsigned short>(NFS_AT(data_008EE4E8))[sizeClass];
        unsigned* bumpPtrVar = ::nfs::Opaque(&::nfs::anim::AnimationPoolCursor());
        const unsigned newNode = *bumpPtrVar;
        *reinterpret_cast<unsigned*>(newNode) = head;
        freelistHeads[sizeClass] = newNode;
        *bumpPtrVar = newNode + blockSize;
        head = freelistHeads[sizeClass];
    }
    const unsigned next = *reinterpret_cast<unsigned*>(head);
    freelistHeads[sizeClass] = next;
    return reinterpret_cast<void*>(head);
}

// 0x0049CFD0 (vtable_00895528 slot 21): allocate by raw byte size, class
// index = size>>4, from the shift-indexed freelist (ds:0x00911360); a fresh
// block is bump-allocated at size classIndex*16+0x14 with its class index
// tag written at the block's own base, and the returned pointer skips that
// tag (bump+4).
void* NFS_THISCALL AllocateSized_cfd0(void* self, unsigned size) {
    (void)self;
    const unsigned classIndex = (size >> 4) & 0xffu;
    auto& classFreelist = ::nfs::anim::SizedAllocationFreeLists();
    const unsigned head = classFreelist[classIndex];
    if (head != 0) {
        classFreelist[classIndex] = *reinterpret_cast<unsigned*>(head);
        return reinterpret_cast<void*>(head);
    }
    unsigned* bumpPtrVar = ::nfs::Opaque(&::nfs::anim::AnimationPoolCursor());
    const unsigned bump = *bumpPtrVar;
    *reinterpret_cast<unsigned*>(bump) = classIndex;
    *bumpPtrVar = bump + classIndex * 16u + 0x14u;
    return reinterpret_cast<unsigned char*>(bump) + 4;
}

// 0x0049D1C0 (vtable_00895528 slot 24): push `block` onto `sizeClass`'s
// freelist (the FreeToFreelist_d1c0 counterpart of
// AllocateFromFreelistOrBump_cf80's pop).
void NFS_THISCALL FreeToFreelist_d1c0(void* self, unsigned sizeClass, void* block) {
    (void)self;
    unsigned* freelistHeads = nfs::OpaqueAt<unsigned>(NFS_AT(bss_00911768));
    *static_cast<unsigned*>(block) = freelistHeads[sizeClass];
    freelistHeads[sizeClass] = reinterpret_cast<unsigned>(block);
}

// 0x0049D1E0 (vtable_00895528 slot 22): push `block` onto the shift-indexed
// freelist, reading the class index from the tag AllocateSized_cfd0 stored
// 4 bytes before it.
void NFS_THISCALL FreeSized_d1e0(void* self, void* block) {
    (void)self;
    unsigned char* blockBytes = static_cast<unsigned char*>(block);
    const unsigned classIndex = *reinterpret_cast<unsigned*>(blockBytes - 4);
    auto& classFreelist = ::nfs::anim::SizedAllocationFreeLists();
    *reinterpret_cast<unsigned*>(blockBytes) = classFreelist[classIndex];
    classFreelist[classIndex] = reinterpret_cast<unsigned>(block);
}

// Twins: 0x00495080 (vtable_008957C8 slot 16) and 0x00495D20
// (vtable_00895818 slot 16). +0xc = value, +0x10 and +0x1c both set to -1.
// The original leaves eax=-1 at return (the constant it built for both
// writes), not `this`.
unsigned NFS_THISCALL SetValueNegateTail(void* self, unsigned value) {
    At<unsigned>(self, 0xc) = value;
    At<unsigned>(self, 0x10) = 0xffffffffu;
    At<unsigned>(self, 0x1c) = 0xffffffffu;
    return 0xffffffffu;
}

// 0x00498F20 (vtable_00895908 slot 40): zeroes the dword `outPtr` points at
// and returns true. `this` is unused -- the body never reads ecx.
bool NFS_THISCALL ZeroOutParamReturnTrue_498f20(void* self, unsigned* outPtr) {
    (void)self;
    *outPtr = 0;
    return true;
}


}  // namespace nfs::sweep05

// ---------------------------------------------------------------------------
// Installation: one NFS_BIND_CODE per restored address, 116 total.

// Group A: per-kind constructors.
NFS_BIND_CODE(0x00496B00, nfs::sweep05::ConstructKindA<NFS_COPY_LOCATION(rdata_00895868), 0x11u>);
NFS_DIAGNOSTIC_CODE(0x00496B00, nfs::sweep05::ConstructKindA<NFS_COPY_LOCATION(rdata_00895868), 0x11u>);
NFS_BIND_CODE(0x004977A0, nfs::sweep05::ConstructKindA<NFS_COPY_LOCATION(rdata_00895908), 0x13u>);
NFS_DIAGNOSTIC_CODE(0x004977A0, nfs::sweep05::ConstructKindA<NFS_COPY_LOCATION(rdata_00895908), 0x13u>);
NFS_BIND_CODE(0x00497080, nfs::sweep05::Construct_497080);
NFS_DIAGNOSTIC_CODE(0x00497080, nfs::sweep05::Construct_497080);
NFS_BIND_CODE(0x00499900, nfs::sweep05::Construct_499900);
NFS_DIAGNOSTIC_CODE(0x00499900, nfs::sweep05::Construct_499900);
NFS_BIND_CODE(0x0049A320, nfs::sweep05::Construct_49a320);
NFS_DIAGNOSTIC_CODE(0x0049A320, nfs::sweep05::Construct_49a320);
NFS_BIND_CODE(0x0049C890, nfs::sweep05::Construct_49c890);
NFS_DIAGNOSTIC_CODE(0x0049C890, nfs::sweep05::Construct_49c890);
NFS_BIND_CODE(0x0049CB60, nfs::sweep05::Construct_49cb60);
NFS_DIAGNOSTIC_CODE(0x0049CB60, nfs::sweep05::Construct_49cb60);
NFS_BIND_CODE(0x0049CE10, nfs::sweep05::Construct_49ce10);
NFS_DIAGNOSTIC_CODE(0x0049CE10, nfs::sweep05::Construct_49ce10);
NFS_BIND_CODE(0x0049A4D0, nfs::sweep05::Construct_49a4d0);
NFS_DIAGNOSTIC_CODE(0x0049A4D0, nfs::sweep05::Construct_49a4d0);
NFS_BIND_CODE(0x0049C230, nfs::sweep05::Construct_49c230);
NFS_DIAGNOSTIC_CODE(0x0049C230, nfs::sweep05::Construct_49c230);
NFS_BIND_CODE(0x0048D320, nfs::sweep05::TestBit_48d320);
NFS_DIAGNOSTIC_CODE(0x0048D320, nfs::sweep05::TestBit_48d320);

// Group H: count-as-float accessor, seven vtable copies.
NFS_BIND_CODE(0x004950A0, nfs::sweep05::FloatOfCount<0xcu, true>);
NFS_DIAGNOSTIC_CODE(0x004950A0, nfs::sweep05::FloatOfCount<0xcu, true>);
NFS_BIND_CODE(0x00495D40, nfs::sweep05::FloatOfCount<0xcu, true>);
NFS_DIAGNOSTIC_CODE(0x00495D40, nfs::sweep05::FloatOfCount<0xcu, true>);
NFS_BIND_CODE(0x00496BB0, nfs::sweep05::FloatOfCount<0x4u, false>);
NFS_DIAGNOSTIC_CODE(0x00496BB0, nfs::sweep05::FloatOfCount<0x4u, false>);
NFS_BIND_CODE(0x00497120, nfs::sweep05::FloatOfCount<0x4u, false>);
NFS_DIAGNOSTIC_CODE(0x00497120, nfs::sweep05::FloatOfCount<0x4u, false>);
NFS_BIND_CODE(0x00497A30, nfs::sweep05::FloatOfCount<0x4u, false>);
NFS_DIAGNOSTIC_CODE(0x00497A30, nfs::sweep05::FloatOfCount<0x4u, false>);
NFS_BIND_CODE(0x0049AE80, nfs::sweep05::FloatOfCount<0x10u, true>);
NFS_DIAGNOSTIC_CODE(0x0049AE80, nfs::sweep05::FloatOfCount<0x10u, true>);
NFS_BIND_CODE(0x0049BDC0, nfs::sweep05::FloatOfCount<0x14u, false>);
NFS_DIAGNOSTIC_CODE(0x0049BDC0, nfs::sweep05::FloatOfCount<0x14u, false>);
NFS_BIND_CODE(0x00494AC0, nfs::sweep05::EndOfBlocks3_494ac0);
NFS_DIAGNOSTIC_CODE(0x00494AC0, nfs::sweep05::EndOfBlocks3_494ac0);
NFS_BIND_CODE(0x00494B10, nfs::sweep05::EndOfBlocks3Aligned_494b10);
NFS_DIAGNOSTIC_CODE(0x00494B10, nfs::sweep05::EndOfBlocks3Aligned_494b10);
NFS_BIND_CODE(0x00494E00, nfs::sweep05::ComputeRange_494e00);
NFS_DIAGNOSTIC_CODE(0x00494E00, nfs::sweep05::ComputeRange_494e00);
NFS_BIND_CODE(0x00496FB0, nfs::sweep05::EndOfBlocks3Shift_496fb0);
NFS_DIAGNOSTIC_CODE(0x00496FB0, nfs::sweep05::EndOfBlocks3Shift_496fb0);
NFS_BIND_CODE(0x00497000, nfs::sweep05::EndOfBlocks3ShiftAligned_497000);
NFS_DIAGNOSTIC_CODE(0x00497000, nfs::sweep05::EndOfBlocks3ShiftAligned_497000);
NFS_BIND_CODE(0x0049C990, nfs::sweep05::ScatterByIndexTable_49c990);
NFS_DIAGNOSTIC_CODE(0x0049C990, nfs::sweep05::ScatterByIndexTable_49c990);

// Group J: assorted setters, initializers, flag-to-index mappings.
NFS_BIND_CODE(0x00494770, nfs::sweep05::SetValueResetTail);
NFS_DIAGNOSTIC_CODE(0x00494770, nfs::sweep05::SetValueResetTail);
NFS_BIND_CODE(0x0049A280, nfs::sweep05::SetValueResetTail);
NFS_DIAGNOSTIC_CODE(0x0049A280, nfs::sweep05::SetValueResetTail);
NFS_BIND_CODE(0x0049D7A0, nfs::sweep05::InitFromSourceFlags_49d7a0);
NFS_DIAGNOSTIC_CODE(0x0049D7A0, nfs::sweep05::InitFromSourceFlags_49d7a0);

// Group K: bump/freelist allocator.
NFS_BIND_CODE(0x0049CF10, nfs::sweep05::FreelistUsedBytes_cf10);
NFS_DIAGNOSTIC_CODE(0x0049CF10, nfs::sweep05::FreelistUsedBytes_cf10);
NFS_BIND_CODE(0x0049CF80, nfs::sweep05::AllocateFromFreelistOrBump_cf80);
NFS_DIAGNOSTIC_CODE(0x0049CF80, nfs::sweep05::AllocateFromFreelistOrBump_cf80);
NFS_BIND_CODE(0x0049CFD0, nfs::sweep05::AllocateSized_cfd0);
NFS_DIAGNOSTIC_CODE(0x0049CFD0, nfs::sweep05::AllocateSized_cfd0);
NFS_BIND_CODE(0x0049D1C0, nfs::sweep05::FreeToFreelist_d1c0);
NFS_DIAGNOSTIC_CODE(0x0049D1C0, nfs::sweep05::FreeToFreelist_d1c0);
NFS_BIND_CODE(0x0049D1E0, nfs::sweep05::FreeSized_d1e0);
NFS_DIAGNOSTIC_CODE(0x0049D1E0, nfs::sweep05::FreeSized_d1e0);
NFS_BIND_CODE(0x00495080, nfs::sweep05::SetValueNegateTail);
NFS_DIAGNOSTIC_CODE(0x00495080, nfs::sweep05::SetValueNegateTail);
NFS_BIND_CODE(0x00495D20, nfs::sweep05::SetValueNegateTail);
NFS_DIAGNOSTIC_CODE(0x00495D20, nfs::sweep05::SetValueNegateTail);
NFS_BIND_CODE(0x00498F20, nfs::sweep05::ZeroOutParamReturnTrue_498f20);
NFS_DIAGNOSTIC_CODE(0x00498F20, nfs::sweep05::ZeroOutParamReturnTrue_498f20);
