#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/anim/original_data/objects.h"
#include "game/race/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/dead/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Two arguments, and the first of them is the object the call is made on.
template <unsigned Target>
unsigned CallOnFirstOfTwo(void* self, void* arg) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*)>(Target)(self, arg);
}

// The range is handed on with the count the caller did not pass.
template <unsigned Target>
void CountedRange(unsigned* first, unsigned* last, void* extra) {
    CodeAt<void(void*, void*, unsigned, void*)>(Target)(
        first, last, static_cast<unsigned>(last - first), extra);
}

// Two floats are asked for through pointers to the caller's own stack and only
// the first of them is the answer. Same shape as ComputePair, with the two
// pointers the other way round.
template <unsigned Target>
float ComputePairSwapped(void* arg) {
    float out[2];
    // `CodeAt`, not `OriginalAt`: the original makes a plain `call Target`
    // here, and some of the targets are addresses we have since replaced.
    CodeAt<void(void*, float*, float*)>(Target)(arg, &out[0], &out[1]);
    return out[0];
}

// The same, with the two arguments read the other way round and so handed on
// in the order they came.
template <unsigned First, unsigned Target>
unsigned NFS_THISCALL LeadWithConstKept(void* self, void* a, void* b) {
    return CodeAt<unsigned NFS_THISCALL(void*, unsigned, void*, void*)>(
        Target)(self, First, a, b);
}

// Two arguments handed on unchanged; the caller of the original cleans them and
// so does the target.
template <unsigned Target>
unsigned NFS_STDCALL ForwardTwo(void* a, void* b) {
    return CodeAt<unsigned(void*, void*)>(Target)(a, b);
}

// The name is asked for by its hash, and the answer is written into the slot
// the argument came in on -- which is the caller's, so the target may change it.
// The object rides through in ecx the same way it does in LeadWithConst: the
// body does not touch the register, and 0x5e74c0 opens with `mov esi,ecx`.
template <unsigned Hash, unsigned Target>
unsigned NFS_THISCALL AskByHash(void* self, void* value) {
    return CodeAt<unsigned NFS_THISCALL(void*, unsigned, void**, unsigned)>(
        Target)(self, Hash, &value, 0u);
}

// The table pointer is written and the object is the answer -- a constructor
// with nothing else in it.
template <auto Vtable>
void* NFS_THISCALL SetVtable(void* self) {
    At<unsigned>(self, 0) = Vtable.Address();
    return self;
}

// The field is written and the object is handed on with nothing else. The call
// takes no stack argument of its own, which is why nothing is taken off after.
template <unsigned Field, unsigned Target>
unsigned NFS_THISCALL SetThenCall(void* self, void* value) {
    At<void*>(self, Field) = value;
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

// One constant argument and nothing else.
template <unsigned Arg, unsigned Target>
unsigned CallWithConst() {
    return CodeAt<unsigned(unsigned)>(Target)([]() -> unsigned {
        if constexpr (Arg == 0x009b40ecu) {
            return NFS_AT(bss_009B40EC);
        } else if constexpr (Arg == 0x008b74a0u) {
            return NFS_AT(rdata_008B74A0);
        } else if constexpr (Arg == 0x008b74b0u) {
            return NFS_AT(rdata_008B74B0);
        } else {
            static_assert(Arg == 0x00000000u);
            return Arg;
        }
    }());
}

// A byte goes into a field.
template <unsigned Field>
void NFS_THISCALL StoreByte(void* self, unsigned char value) {
    At<unsigned char>(self, Field) = value;
}

// Whether the byte in the field is set, as a whole word.
template <unsigned Field>
unsigned NFS_THISCALL ByteIsSet(void* self) {
    return At<unsigned char>(self, Field) != 0 ? 1u : 0u;
}

// Whether the mask meets anything in the byte. The original spells the answer
// with `neg`/`sbb`/`neg`, which is the same one and zero.
template <unsigned Field>
unsigned NFS_THISCALL BitIsSet(void* self, unsigned char mask) {
    return (At<unsigned char>(self, Field) & mask) != 0 ? 1u : 0u;
}

// Two fields cleared. The zero the original clears them with stays in eax.
template <unsigned First, unsigned Second>
unsigned NFS_THISCALL ClearTwoFields(void* self) {
    At<unsigned>(self, First) = 0u;
    At<unsigned>(self, Second) = 0u;
    return 0u;
}

// A constant into a field.
template <unsigned Field, unsigned Value>
void NFS_THISCALL StoreConstant(void* self) {
    At<unsigned>(self, Field) = Value;
}

// The list is walked a given number of steps, and the walk stops early at its
// end. A count of zero answers with the first node.
template <unsigned Field>
void* NFS_THISCALL StepList(void* self, unsigned count) {
    void* node = At<void*>(self, Field);
    if (node == nullptr) {
        return nullptr;
    }
    for (unsigned i = 0; i != count; ++i) {
        node = At<void*>(node, 4);
        if (node == nullptr) {
            return nullptr;
        }
    }
    return node;
}

// The node in the slot, or the object's own first word when the slot names the
// object itself, stepped back to the record in front of it.
inline void* NFS_THISCALL NodeBeforeUnless(void* self, void** slot) {
    void* node = *slot;
    if (node == self) {
        node = *reinterpret_cast<void**>(self);
    }
    if (node == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(node) - 4;
}

// The cursor is moved back by a count of records. The original negates and
// shifts, which is the same as subtracting the shifted count.
template <unsigned Shift>
void* NFS_THISCALL StepBack(void* self, int count) {
    At<unsigned char*>(self, 0) -= static_cast<unsigned>(count) << Shift;
    return self;
}

// Three arguments into three fields and nothing else.
inline void* NFS_THISCALL StoreThree(void* self, void* a, void* b, void* c) {
    At<void*>(self, 0x8) = a;
    At<void*>(self, 0xc) = b;
    At<void*>(self, 0x10) = c;
    return self;
}

// Whether the mask meets anything in the field. Only the low byte of the answer
// is written, as in the original.
template <unsigned Field>
unsigned char NFS_THISCALL FieldMeetsMask(void* self, unsigned mask) {
    return (At<unsigned>(self, Field) & mask) != 0 ? 1 : 0;
}

// A field of the object the argument points at.
template <unsigned Field>
unsigned FieldOf(void* object) {
    return At<unsigned>(object, Field);
}

// The field grows by the argument.
template <unsigned Field>
void NFS_THISCALL AddToField(void* self, unsigned amount) {
    At<unsigned>(self, Field) += amount;
}

// A constructor: an empty field, the table, and a kind.
template <auto Vtable, unsigned Value>
void* NFS_THISCALL ConstructKindAt(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<unsigned>(self, 0x8) = Value;
    return self;
}

// A constructor: a word of its own, two empty fields and an empty byte.
template <unsigned First, unsigned A, unsigned B, unsigned C>
void* NFS_THISCALL ConstructWordAndClear(void* self) {
    At<unsigned>(self, 0) = First;
    At<unsigned>(self, A) = 0u;
    At<unsigned>(self, B) = 0u;
    At<unsigned char>(self, C) = 0;
    return self;
}

// The value of a global.
template <auto Global>
unsigned GlobalValue() {
    return *reinterpret_cast<unsigned*>(Global.Address());
}

// A constructor: the table and three empty fields.
template <auto Vtable, unsigned A, unsigned B, unsigned C>
void* NFS_THISCALL ConstructAndClearThree(void* self) {
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, A) = 0u;
    At<unsigned>(self, B) = 0u;
    At<unsigned>(self, C) = 0u;
    return self;
}

// A constructor that fills two fields with a word meant to be recognised in a
// dump rather than read as a number, and then writes the table.
template <unsigned A, unsigned B, auto Vtable>
void* NFS_THISCALL ConstructWithPoison(void* self) {
    At<unsigned>(self, A) = 0xabadcafeu;
    At<unsigned>(self, B) = 0xabadcafeu;
    At<unsigned>(self, 0) = Vtable.Address();
    return self;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x004045c0, nfs::shape5::StoreByte<0x52u>);
NFS_DIAGNOSTIC_CODE(0x004045c0, nfs::shape5::StoreByte<0x52u>);
NFS_BIND_CODE(0x00434ec0, nfs::shape5::CountedRange<0x432bf0u>);
NFS_DIAGNOSTIC_CODE(0x00434ec0, nfs::shape5::CountedRange<0x432bf0u>);
NFS_BIND_CODE(0x00451320, nfs::shape5::StoreByte<0xau>);
NFS_DIAGNOSTIC_CODE(0x00451320, nfs::shape5::StoreByte<0xau>);
NFS_BIND_CODE(0x00451740, nfs::shape5::SetVtable<NFS_COPY_LOCATION(rdata_00893C2C)>);
NFS_DIAGNOSTIC_CODE(0x00451740, nfs::shape5::SetVtable<NFS_COPY_LOCATION(rdata_00893C2C)>);
NFS_BIND_CODE(0x00463d10, nfs::shape5::CallOnFirstOfTwo<0x45f210u>);
NFS_DIAGNOSTIC_CODE(0x00463d10, nfs::shape5::CallOnFirstOfTwo<0x45f210u>);
NFS_BIND_CODE(0x004f8fe0, nfs::shape5::CountedRange<0x4f7720u>);
NFS_DIAGNOSTIC_CODE(0x004f8fe0, nfs::shape5::CountedRange<0x4f7720u>);
NFS_BIND_CODE(0x00564bf0, nfs::shape5::ComputePairSwapped<0x515520u>);
NFS_DIAGNOSTIC_CODE(0x00564bf0, nfs::shape5::ComputePairSwapped<0x515520u>);
NFS_BIND_CODE(0x005d16b0, nfs::shape5::ForwardTwo<0x5cdd50u>);
NFS_DIAGNOSTIC_CODE(0x005d16b0, nfs::shape5::ForwardTwo<0x5cdd50u>);
NFS_BIND_CODE(0x005e9ba0, nfs::shape5::AskByHash<0x462f2e36u, 0x5e74c0u>);
NFS_DIAGNOSTIC_CODE(0x005e9ba0, nfs::shape5::AskByHash<0x462f2e36u, 0x5e74c0u>);
NFS_BIND_CODE(0x005e9bc0, nfs::shape5::AskByHash<0xe4211f4fu, 0x5e74c0u>);
NFS_DIAGNOSTIC_CODE(0x005e9bc0, nfs::shape5::AskByHash<0xe4211f4fu, 0x5e74c0u>);
NFS_BIND_CODE(0x007118e0, nfs::shape5::CountedRange<0x70fc90u>);
NFS_DIAGNOSTIC_CODE(0x007118e0, nfs::shape5::CountedRange<0x70fc90u>);
NFS_BIND_CODE(0x007376a0, nfs::shape5::FieldMeetsMask<0x1624u>);
NFS_DIAGNOSTIC_CODE(0x007376a0, nfs::shape5::FieldMeetsMask<0x1624u>);
NFS_BIND_CODE(0x007376b0, nfs::shape5::FieldMeetsMask<0x1620u>);
NFS_DIAGNOSTIC_CODE(0x007376b0, nfs::shape5::FieldMeetsMask<0x1620u>);
NFS_BIND_CODE(0x007624e0, nfs::shape5::BitIsSet<0x1u>);
NFS_DIAGNOSTIC_CODE(0x007624e0, nfs::shape5::BitIsSet<0x1u>);
NFS_BIND_CODE(0x007a7cb0, nfs::shape5::NodeBeforeUnless);
NFS_DIAGNOSTIC_CODE(0x007a7cb0, nfs::shape5::NodeBeforeUnless);
NFS_BIND_CODE(0x007a8fc0, nfs::shape5::CallWithConst<0x8b74a0u, 0x7a8f20u>);
NFS_DIAGNOSTIC_CODE(0x007a8fc0, nfs::shape5::CallWithConst<0x8b74a0u, 0x7a8f20u>);
NFS_BIND_CODE(0x007a8fd0, nfs::shape5::CallWithConst<0x8b74b0u, 0x7a8f20u>);
NFS_DIAGNOSTIC_CODE(0x007a8fd0, nfs::shape5::CallWithConst<0x8b74b0u, 0x7a8f20u>);

}  // namespace
