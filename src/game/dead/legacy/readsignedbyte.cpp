#include "core/hook.h"
#include "game/file/streams/static_streams.h"
#include "core/original_data/dead/objects.h"
#include "game/lua/original_data/objects.h"
#include "game/runtime/thread_record.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/net/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "game/thread/original_data/objects.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The argument comes back with everything outside the mask taken off it.
template <unsigned Mask>
unsigned MaskArgument(unsigned value) {
    return value & Mask;
}

// Bits are struck out of a field and nothing else happens.
template <unsigned Field, unsigned Mask>
void NFS_THISCALL ClearBits(void* self) {
    At<unsigned>(self, Field) &= Mask;
}

// No, whatever was asked, and three arguments deep.
inline unsigned NFS_STDCALL AlwaysZeroThree(void*, void*, void*) {
    return 0u;
}

// One less in the counter.
template <auto Global>
void DecrementGlobal() {
    --*reinterpret_cast<unsigned*>(Global.Address());
}

// The bit whose number the object keeps in a byte. The masking of the count is
// what the instruction does anyway -- `shl` on this machine takes the low five
// bits of cl -- and writing it out keeps the shift defined without adding one.
template <unsigned Field>
unsigned NFS_THISCALL BitOfField(void* self) {
    return 1u << (At<unsigned char>(self, Field) & 31u);
}

// The first word of whatever the field holds, and nothing for an empty field.
template <unsigned Field>
unsigned NFS_THISCALL FirstWordOfField(void* self) {
    void* field = At<void*>(self, Field);
    return field == nullptr ? 0u : *static_cast<unsigned*>(field);
}

// The object goes on and the argument does not. The original calls without
// pushing anything and ends in `ret 4`, which reads at first as a target that
// cleans nothing -- but all five targets open with `mov esi,ecx` and end in a
// bare `ret`, so they are methods of no arguments at all, and the argument on
// the stack is the wrapper's alone to drop. Written as stdcall this shape lost
// the object; `make livein` said so for four of the five, the fifth being the
// one target that loads ecx from a global before reading it.
template <unsigned Target>
unsigned NFS_THISCALL CallSameArgs(void* self, void*) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

// Three fields cleared, at offsets that have nothing to do with each other.
template <unsigned First, unsigned Second, unsigned Third>
void NFS_THISCALL ClearThreeFields(void* self) {
    At<unsigned>(self, First) = 0u;
    At<unsigned>(self, Second) = 0u;
    At<unsigned>(self, Third) = 0u;
}

// The two arguments added, and taken off the stack here.
inline unsigned NFS_STDCALL AddTwo(unsigned a, unsigned b) {
    return a + b;
}

// The two arguments exclusive-ored.
inline unsigned NFS_STDCALL XorTwo(unsigned a, unsigned b) {
    return a ^ b;
}

// An element of the array the field points at, by number.
template <unsigned Field>
unsigned NFS_THISCALL ElementOfField(void* self, unsigned index) {
    return At<unsigned*>(self, Field)[index];
}

// Whether the bits under the mask are exactly that number. The original works
// on `al` alone, so nothing above the low byte of the field takes part.
template <unsigned Field, unsigned Mask, unsigned Value>
unsigned NFS_THISCALL FieldBitsEqual(void* self) {
    return (At<unsigned char>(self, Field) & Mask) == Value ? 1u : 0u;
}

// The argument is put in the field and the object comes back.
template <unsigned Field>
void* NFS_THISCALL StoreField(void* self, void* value) {
    At<void*>(self, Field) = value;
    return self;
}

// Whether the field holds anything.
template <unsigned Field>
unsigned NFS_THISCALL FieldIsSet(void* self) {
    return At<unsigned>(self, Field) != 0u ? 1u : 0u;
}

// Whether the count in the field is above zero, which is a signed question.
template <unsigned Field>
unsigned NFS_THISCALL FieldIsPositive(void* self) {
    return At<int>(self, Field) > 0 ? 1u : 0u;
}

// The cursor moves on to the link the node keeps four bytes in, and the object
// comes back.
inline void* NFS_THISCALL AdvanceCursor(void* self) {
    unsigned char* node = At<unsigned char*>(self, 0);
    At<unsigned char*>(self, 0) = *reinterpret_cast<unsigned char**>(node + 4);
    return self;
}

// Whether the byte holds anything. The original writes `al` and nothing above
// it, which is what the return type says.
template <unsigned Field>
unsigned char NFS_THISCALL ByteFieldIsSet(void* self) {
    return At<unsigned char>(self, Field) != 0u ? 1 : 0;
}

// Whether the field holds exactly that number, `al` and nothing above it again.
template <unsigned Field, unsigned Value>
unsigned char NFS_THISCALL FieldEqualsValue(void* self) {
    return At<unsigned>(self, Field) == Value ? 1 : 0;
}

// The two arguments multiplied, and taken off the stack here.
inline unsigned NFS_STDCALL MulTwo(unsigned a, unsigned b) {
    return a * b;
}

// One more in the counter; the object comes back untouched.
template <auto Global>
void* NFS_THISCALL IncrementGlobalReturnSelf(void* self) {
    ++*reinterpret_cast<unsigned*>(Global.Address());
    return self;
}

// A byte of the argument into the first byte of the object.
inline void NFS_THISCALL StoreByte(void* self, unsigned char value) {
    At<unsigned char>(self, 0) = value;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00405550, nfs::shape9::FieldIsSet<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x00405550, nfs::shape9::FieldIsSet<0x1cu>);
NFS_BIND_CODE(0x00445350, nfs::shape9::ElementOfField<0x14u>);
NFS_DIAGNOSTIC_CODE(0x00445350, nfs::shape9::ElementOfField<0x14u>);
NFS_BIND_CODE(0x0045c7c0, nfs::shape9::MaskArgument<0xfu>);
NFS_DIAGNOSTIC_CODE(0x0045c7c0, nfs::shape9::MaskArgument<0xfu>);
NFS_BIND_CODE(0x004fde00, nfs::shape9::FieldBitsEqual<0x18u, 0x2u, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x004fde00, nfs::shape9::FieldBitsEqual<0x18u, 0x2u, 0x2u>);
NFS_BIND_CODE(0x005e0500, nfs::shape9::MulTwo);
NFS_DIAGNOSTIC_CODE(0x005e0500, nfs::shape9::MulTwo);
NFS_BIND_CODE(0x005e0be0, nfs::shape9::XorTwo);
NFS_DIAGNOSTIC_CODE(0x005e0be0, nfs::shape9::XorTwo);
NFS_BIND_CODE(0x005e1230, nfs::shape9::AddTwo);
NFS_DIAGNOSTIC_CODE(0x005e1230, nfs::shape9::AddTwo);
NFS_BIND_CODE(0x00735ed0, nfs::shape9::AlwaysZeroThree);
NFS_DIAGNOSTIC_CODE(0x00735ed0, nfs::shape9::AlwaysZeroThree);
NFS_BIND_CODE(0x00735ee0, nfs::shape9::AlwaysZeroThree);
NFS_DIAGNOSTIC_CODE(0x00735ee0, nfs::shape9::AlwaysZeroThree);
NFS_BIND_CODE(0x0073c600, nfs::shape9::FirstWordOfField<0x8u>);
NFS_DIAGNOSTIC_CODE(0x0073c600, nfs::shape9::FirstWordOfField<0x8u>);

}  // namespace
