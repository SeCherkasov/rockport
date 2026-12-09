#include "game/ai/navigation/wroadsegment.h"
#include "game/race/objects/gameplay_object.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "game/memory/pools/objpool.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/legacy/class_008a1450.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/render/original_data/objects.h"
#include "game/containers/key_heap_ordering.h"
#include "game/containers/record_range32.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/transforms/transform.h"
#include "game/world/roads/roadspline.h"
#include "core/original_data/dead/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory
namespace nfs::sweep13 {
void NFS_THISCALL RemoveTaggedNode_79c410(void* self);
}  // namespace nfs::sweep13


namespace nfs::math {

void QuaternionToAffine(const void* quaternion, void* result);


}  // namespace nfs::math

namespace nfs::memory {

void HeapFree(void* block);

}  // namespace nfs::memory

namespace nfs::frontend {
bool NFS_THISCALL TestOrClaim_5dca70(void* self, unsigned key, unsigned mask);
}  // namespace nfs::frontend


namespace nfs::sweep23 {

unsigned NFS_THISCALL FindSlot_65dbc0(void* self, unsigned key, unsigned tag);

}  // namespace nfs::sweep23

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ::nfs::math::SquareRootRawFn;


template <unsigned Field>
void NFS_THISCALL HeapFreeFieldThenClear(void* self) {
    void* const value = At<void*>(self, Field);
    if (value != nullptr) {
        ::nfs::memory::HeapFree(value);
        At<void*>(self, Field) = nullptr;
    }
}

// One argument forwarded with a constant behind it. Three targets, three
// answers, so three of them rather than one.
template <unsigned Mask>
bool NFS_THISCALL ClaimWithMask(void* self, unsigned key) {
    return ::nfs::frontend::TestOrClaim_5dca70(self, key, Mask);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using QuaternionToAffineFn = decltype(::nfs::math::QuaternionToAffine);

template <unsigned Field>
void NFS_THISCALL AffineOfHeld(void* self, void* result) {
    CodeAt<QuaternionToAffineFn>(0x005ca910u)(
        *reinterpret_cast<const void**>(At<unsigned char*>(self, Field)),
        result);
}

}  // namespace nfs::shape21


namespace nfs::stl {

unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);

}  // namespace nfs::stl

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl

namespace nfs::dead {
using ::nfs::stl::RingNodeAt_45d380;


}  // namespace nfs::dead

namespace nfs::shape21 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RingNodeAt_45d380Fn = decltype(::nfs::stl::RingNodeAt_45d380);

}  // namespace nfs::shape21


namespace nfs::math {

void RunSettlingSpring(void* record);
void StepSpring(void* self);

}  // namespace nfs::math

namespace nfs::memory {

struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char*);

}  // namespace nfs::memory

namespace nfs::stl {

void NFS_THISCALL ElementFree_77d470(void* self);
void* NFS_THISCALL ListLinkTail(void* self, unsigned value);

}  // namespace nfs::stl

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math

namespace nfs::frontend {
void* SelectByName(const char* name, const void* key);
}  // namespace nfs::frontend

namespace nfs::shape21 {

// The head node of a ring, bought and made to point at itself three ways. The
// same shape as the eighteenth file's, without the two ignored arguments and
// without the answer: `ret` rather than `ret 8` is what tells the two apart,
// and the shape key does not carry the operand.
template <void* (*Allocate)(), unsigned Flag>
void NFS_THISCALL InitHeadNode(void* self) {
    void* const node = Allocate();
    At<void*>(self, 4) = node;
    At<unsigned char>(node, Flag) = 1;
    At<void*>(node, 4) = node;
    At<void*>(node, 0) = node;
    At<void*>(node, 8) = node;
    At<unsigned>(self, 8) = 0;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CopyMatrix4x4_444fe0Fn = decltype(::nfs::math::CopyMatrix4x4_444fe0);

// Four matrices in a row, copied one after another.
template <unsigned Field>
void NFS_THISCALL CopyFourMatrices(void* self, const unsigned char* source) {
    unsigned char* destination = static_cast<unsigned char*>(self) + Field;
    for (int remaining = 4; remaining != 0; --remaining) {
        ::nfs::Named<CopyMatrix4x4_444fe0Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(destination, source);
        source += 0x40;
        destination += 0x40;
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ListLinkTailFn = decltype(::nfs::stl::ListLinkTail);

}  // namespace nfs::shape21

NFS_BIND_CODE(0x00425010, nfs::shape21::InitHeadNode<&::nfs::containers::AllocateSentinel_41c8a0, 0xfu>);
NFS_DIAGNOSTIC_CODE(0x00425010, nfs::shape21::InitHeadNode<&::nfs::containers::AllocateSentinel_41c8a0, 0xfu>);

NFS_BIND_CODE(0x007a1830, nfs::shape21::CopyFourMatrices<0x370u>);
NFS_DIAGNOSTIC_CODE(0x007a1830, nfs::shape21::CopyFourMatrices<0x370u>);


namespace nfs::hash {

// Batch sixty-five. Fourteen shapes, two copies of each; the two that follow
// are written out instead of made a template because one of the two addresses
// each would take is ours and going through it would come back here.

// hash64buffer.cpp, both 0x00451A30 and 0x005CC2D0. The buffer arrives in eax.
unsigned long long __attribute__((regparm(1)))
Hash64Buffer(const void* buffer, unsigned length, unsigned seedLow,
             unsigned seedHigh);

}  // namespace nfs::hash

namespace nfs::stl {


}  // namespace nfs::stl

namespace nfs::shape21 {

// The hash of a buffer, answered as zero for an empty one. The buffer arrives
// in eax, which is what `regparm(1)` names -- and the alias carries that, for
// regparm is part of the function's type here.
//
// Both of the hash's addresses are ours, and that is the reason it goes by
// address and not by name: one body stands for 0x00451A30 and 0x005CC2D0 at
// once, so the relay has no single address to send it to. The original makes
// a plain `call`, and the call has to reach whatever stands at that address.
using Hash64BufferFn = decltype(::nfs::hash::Hash64Buffer);

template <unsigned Target>
unsigned long long HashOrZero(const void* buffer, unsigned length) {
    if (buffer == nullptr || length == 0u) {
        return 0ull;
    }
    return CodeAt<Hash64BufferFn>(Target)(buffer, length, 0x11223344u,
                                          0xabcdef00u);
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x00452330, nfs::shape21::HashOrZero<0x00451a30u>);
NFS_DIAGNOSTIC_CODE(0x00452330, nfs::shape21::HashOrZero<0x00451a30u>);
NFS_BIND_CODE(0x005ccbd0, nfs::shape21::HashOrZero<0x005cc2d0u>);
NFS_DIAGNOSTIC_CODE(0x005ccbd0, nfs::shape21::HashOrZero<0x005cc2d0u>);
namespace nfs::math {

// Batch sixty-six. Six shapes; where the shape's target is ours it is called
// by name, and the two that are reached through the relay at 0x00652B00 use
// its far end, 0x007C7250, one hop early.

void RotateByQuaternion(const void* turn, const void* vector, void* result);
void TransformFourVector(const float* vector, const void* matrix,
                         float* result);
void TransformPoint(const float* point, const void* matrix, float* result);

}  // namespace nfs::math

namespace nfs::memory {

void* HeapAlloc(unsigned size, unsigned flags);
void HeapFree(void* block);

}  // namespace nfs::memory

namespace nfs::str {

char* Copy(char* dst, const char* src);

}  // namespace nfs::str

namespace nfs::race {
void NFS_THISCALL Advance_5e1780(void* self);
}  // namespace nfs::race

namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);
}  // namespace nfs::math

namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The head of a global list is written into the object and stepped once,
// unless the caller's mask and the head's own halfword share a bit. Two more
// copies of this shape stand in shapes2.cpp; these two differ in that their
// step is ours and is reached by name.
void* NFS_THISCALL BeginMarkerCursor(void* self, unsigned mask) {
    ::nfs::StoreWord<unsigned>(self, 0, 0u);
    At<unsigned>(self, 4) = mask;
    void* const head = race::GameplayObjectRegistry::MarkerHead();
    At<void*>(self, 0) = head;
    if (head != nullptr && (mask & At<unsigned short>(head, 0x18)) == 0u) {
        race::Advance_5e1780(self);
    }
    return self;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TransformVector_401670Fn = decltype(
    ::nfs::math::TransformVector_401670);

template <unsigned Flags>
void* AllocWithFlags(unsigned size) {
    return ::nfs::memory::HeapAlloc(size, Flags);
}

}  // namespace nfs::shape22

NFS_BIND_CODE(0x005e7470,
            nfs::shape22::BeginMarkerCursor);
NFS_DIAGNOSTIC_CODE(0x005e7470,
            nfs::shape22::BeginMarkerCursor);
NFS_BIND_CODE(0x007331b0, nfs::shape22::AllocWithFlags<0x8u>);
NFS_DIAGNOSTIC_CODE(0x007331b0, nfs::shape22::AllocWithFlags<0x8u>);
namespace nfs::memory {

// Batch sixty-seven. Ten shapes; nothing here is wrapped in an unnamed
// namespace on purpose -- an unnamed one gives the symbol internal linkage,
// its demangled name grows an `(anonymous namespace)::` in the middle, and
// both `make abi` and `make regs` then fail to find it and pass the replacement
// over in silence.

struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char*);

}  // namespace nfs::memory

namespace nfs::str {

unsigned HashSeeded(const char* text, unsigned seed);

}  // namespace nfs::str

namespace nfs::world {
void* NFS_THISCALL Lookup10c98090_74d0d0(const void* self);
}  // namespace nfs::world

namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A name looked up through the field at +0x150 and hashed against a literal
// text. An object without that field answers zero and asks nothing.
template <auto Text>
unsigned HashFieldName(void* self) {
    const void* const holder = At<const void*>(self, 0x150);
    if (holder == nullptr) {
        return 0u;
    }
    const void* const name = ::nfs::world::Lookup10c98090_74d0d0(holder);
    return ::nfs::str::HashSeeded(reinterpret_cast<const char*>(Text.Address()),
                                  reinterpret_cast<unsigned>(name));
}

// A global made once and one bit cleared in its word at +0x14.
template <unsigned Size, unsigned Align, auto Tag, auto Slot>
void CreateGlobalThenClearBit() {
    void* const object =
        ::nfs::Named<void*(unsigned, unsigned, const char*, unsigned)>(&::nfs::memory::OpenNamedPool_4662e0)(
            Size, Align, reinterpret_cast<const char*>(Tag.Address()), 0u);
    *reinterpret_cast<void**>(Slot.Address()) = object;
    At<unsigned>(object, 0x14) &= 0xfffffffdu;
}

// Five arguments handed on unchanged to a method of a global object. The
// original never adds to the stack after the call, so the target takes all
// five off itself.
template <unsigned Global, unsigned Target>
void ForwardFiveToGlobal([[maybe_unused]] void* first,
                         [[maybe_unused]] void* second,
                         [[maybe_unused]] void* third,
                         [[maybe_unused]] void* fourth,
                         [[maybe_unused]] void* fifth) {
    static_assert(Global == 0x009885e0u && Target == 0x006ed0f0u);
    // Keep all five words raw and relay physical EAX/ECX/EDX/flags via bare RET.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "mov ecx,DWORD PTR [esp+0x10]\n\t"
        "mov edx,DWORD PTR [esp+0xc]\n\t"
        "push eax\n\t"
        "mov eax,DWORD PTR [esp+0xc]\n\t"
        "push ecx\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "push edx\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "mov ecx,DWORD PTR [" NFS_ASM_AT(bss_009885E0, +0x0, 0x009885e0) "]\n\t"
        "call " NFS_ASM_CODE(7262448) "\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The same, where the target is a body we have since replaced. The original
// still reaches it by a plain `call`, so the call has to go to whatever stands
// at the address; CodeAt is what says so, and OriginalAt on a replaced address
// would come straight back to us.


}  // namespace nfs::shape23

NFS_BIND_CODE(0x007532c0, nfs::shape23::HashFieldName<NFS_COPY_LOCATION(rdata_008B5024)>);
NFS_DIAGNOSTIC_CODE(0x007532c0, nfs::shape23::HashFieldName<NFS_COPY_LOCATION(rdata_008B5024)>);
NFS_BIND_CODE(0x007532f0, nfs::shape23::HashFieldName<NFS_COPY_LOCATION(rdata_008B5064)>);
NFS_DIAGNOSTIC_CODE(0x007532f0, nfs::shape23::HashFieldName<NFS_COPY_LOCATION(rdata_008B5064)>);
NFS_BIND_CODE(0x006ed4b0,
            nfs::shape23::ForwardFiveToGlobal<0x9885e0u, 0x6ed0f0u>);
NFS_DIAGNOSTIC_CODE(0x006ed4b0,
            nfs::shape23::ForwardFiveToGlobal<0x9885e0u, 0x6ed0f0u>);
namespace nfs::math {

// Batch sixty-eight. Nine shapes of two copies each and one lone copy whose
// twin is already ours under another name.


}  // namespace nfs::math

namespace nfs::world {
}  // namespace nfs::world

namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One bit of a word taken out of a table by the object's own index. The
// original ends on `neg/sbb/neg`, which is how MSVC 7.1 spells a bool.
template <auto Table>
bool NFS_THISCALL BitOfTableWord(void* self, unsigned bit) {
    const unsigned index = At<unsigned>(self, 0x80);
    const unsigned word = reinterpret_cast<const unsigned*>(Table.Address())[index];
    return (word & (1u << bit)) != 0u;
}

// A pair written into the caller's two words: the node stepped back by the
// offset of its own header, and the object itself. A null node stays null and
// is not stepped back.
template <unsigned Offset>
void* NFS_THISCALL MakePairFromNode(void* self, void* out) {
    unsigned char* const node = At<unsigned char*>(self, 0);
    void** const pair = static_cast<void**>(out);
    pair[0] = node == nullptr ? nullptr : node - Offset;
    pair[1] = self;
    return out;
}

}  // namespace nfs::shape24

namespace nfs::math {

// Batch sixty-nine. Twenty-five shapes, most of them a pair of copies; the
// twin of the first is left alone because it frees through a relay of ours.

void RunSettlingSpring(void* record);
void StepSpring(void* self);

}  // namespace nfs::math

namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The ring is anchored inside the record itself, so the head field doubles as
// the end marker and an empty ring answers with nothing.
template <unsigned Head, unsigned Key>
void* NFS_THISCALL FindNodeByKey(void* self, unsigned key) {
    const void* const anchor = static_cast<unsigned char*>(self) + Head;
    void* node = At<void*>(self, Head);
    while (node != anchor) {
        if (At<unsigned>(node, Key) == key) { return node; }
        node = *reinterpret_cast<void**>(node);
    }
    return nullptr;
}

// A pair made of the object and the base it sits on. A null object gives a
// null base, and the second half is then the same null.
template <unsigned Delta>
void** NFS_THISCALL PairFromSelf(void* self, void** out) {
    out[0] = (self != nullptr) ? static_cast<unsigned char*>(self) - Delta
                               : nullptr;
    out[1] = self;
    return out;
}

// How many records lie between the two ends. The stride is twenty-eight bytes,
// which the original says as a multiplication by 0x92492493 and a shift of
// four. An empty holder answers zero without looking at the far end.
template <unsigned Begin, unsigned End>
int NFS_THISCALL CountRecords(void* self) {
    unsigned char* const begin = At<unsigned char*>(self, Begin);
    if (begin == nullptr) { return 0; }
    return static_cast<int>((At<unsigned char*>(self, End) - begin) / 28);
}

}  // namespace nfs::shape25

namespace nfs::math {

unsigned RandomBelow(unsigned bound);

}  // namespace nfs::math

namespace nfs::stl {

unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);

}  // namespace nfs::stl

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl

namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RingNodeAt_45d380Fn = decltype(::nfs::stl::RingNodeAt_45d380);

// One node of the ring picked at random: the ring is measured by asking for
// the position of nothing, which walks it whole, and the number that comes
// back bounds the draw. The node found is handed on and the original throws
// the answer away.
template <unsigned Ring>
void* NFS_THISCALL PickRandomNode(void* self) {
    void* const ring = static_cast<unsigned char*>(self) + Ring;
    const unsigned count = ::nfs::stl::RingPositionOf(ring, nullptr);
    return ::nfs::Named<RingNodeAt_45d380Fn>(&::nfs::stl::RingNodeAt_45d380)(
        ring, ::nfs::math::RandomBelow(count));
}

// The same, with the base taking an argument and only one field cleared.
template <unsigned Construct, auto Vtable, unsigned Field>
void* NFS_THISCALL ConstructThenVtableAndZero(void* self, unsigned argument) {
    // CodeAt, not OriginalAt: one of the instantiations names 0x00586290,
    // which is ours since 14 September (frontend/screenbaseconstruct.cpp), and
    // a call inside a template has to land on whatever lives at the address.
    CodeAt<void NFS_THISCALL(void*, unsigned)>(Construct)(self, argument);
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, Field) = 0u;
    return self;
}

// The second argument is handed on by address, which is why the original
// writes it back into the caller's own slot first -- a copy of itself onto
// itself, and nothing more.
template <unsigned Target>
void* NFS_THISCALL ForwardWithAddress(void* self, void* first,
                                      unsigned second) {
    CodeAt<void NFS_THISCALL(void*, void*, unsigned, unsigned*)>(Target)(
        self, first, 1u, &second);
    return first;
}

}  // namespace nfs::shape26

NFS_BIND_CODE(0x007aa650, nfs::shape26::PickRandomNode<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x007aa650, nfs::shape26::PickRandomNode<0x2cu>);
NFS_BIND_CODE(0x007aa670, nfs::shape26::PickRandomNode<0x38u>);
NFS_DIAGNOSTIC_CODE(0x007aa670, nfs::shape26::PickRandomNode<0x38u>);
NFS_BIND_CODE(0x0058d5c0,
            nfs::shape26::ConstructThenVtableAndZero<0x586290u, NFS_COPY_LOCATION(rdata_008A15F4, 0xc),
                                                     0x2cu>);
NFS_DIAGNOSTIC_CODE(0x0058d5c0,
            nfs::shape26::ConstructThenVtableAndZero<0x586290u, NFS_COPY_LOCATION(rdata_008A15F4, 0xc),
                                                     0x2cu>);
namespace nfs::attrib {

// Batch seventy-one. Twenty-four shapes from the sixty-byte tier. Three groups
// are left out: one is an SEH funclet pair, one destroys through a template
// instantiation of ours that cannot be named from here, and one frees through
// a relay.

struct CollectionHandle;
struct CollectionRef;

}  // namespace nfs::attrib

namespace nfs::world {
}  // namespace nfs::world

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Four arguments handed straight on, the caller's own four taken off here.
template <unsigned Target>
void* NFS_STDCALL ForwardFour(void* first, void* second, void* third,
                              void* fourth) {
    return CodeAt<void*(void*, void*, void*, void*)>(Target)(
        first, second, third, fourth);
}

// The same, but the shape is given five and passes on the first four.
template <unsigned Target>
void* NFS_STDCALL ForwardFourOfFive(void* first, void* second, void* third,
                                    void* fourth, void*) {
    return CodeAt<void*(void*, void*, void*, void*)>(Target)(
        first, second, third, fourth);
}

// One object reset, one table of a thousand and twenty-four bytes emptied, and
// then out through a jump: the last call's answer is this one's.
template <unsigned Tail>
void* ResetThenClearThenTail() {
    ::nfs::world::TrackPathManager::Get().ClearBarrierFlags();
    ::nfs::ZeroWordsBlock(::nfs::world::VisibleSectionManager::Shared().field_6430, 0x100u);
    return CodeAt<void*()>(Tail)();
}

// The name of a code, three of them, everything else sharing the last.
template <auto One, auto Zero, auto Other>
const char* NameOfCode(int code) {
    if (code == 1) { return reinterpret_cast<const char*>(One.Address()); }
    return reinterpret_cast<const char*>(code == 0 ? Zero.Address() : Other.Address());
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RingNodeAt_45d380Fn = decltype(::nfs::stl::RingNodeAt_45d380);

}  // namespace nfs::shape27

NFS_BIND_CODE(0x006be790, nfs::shape27::ForwardFour<0x6d1930u>);
NFS_DIAGNOSTIC_CODE(0x006be790, nfs::shape27::ForwardFour<0x6d1930u>);
NFS_BIND_CODE(0x006be6e0, nfs::shape27::ForwardFourOfFive<0x6d1a40u>);
NFS_DIAGNOSTIC_CODE(0x006be6e0, nfs::shape27::ForwardFourOfFive<0x6d1a40u>);
NFS_BIND_CODE(0x0064b4d0,
            nfs::shape27::ResetThenClearThenTail<0x72c660u>);
NFS_DIAGNOSTIC_CODE(0x0064b4d0,
            nfs::shape27::ResetThenClearThenTail<0x72c660u>);
