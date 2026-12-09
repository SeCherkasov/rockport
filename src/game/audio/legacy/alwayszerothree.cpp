#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Yes, whatever was asked.
inline unsigned char NFS_STDCALL RigidBody_DoPenetration(void*) {
    return 1;
}

// No, whatever was asked, and three arguments deep.
inline unsigned NFS_STDCALL AlwaysZeroThree(void*, void*, void*) {
    return 0u;
}

// A half-word out of the object the field points at. The original writes only
// `ax` and leaves the top half of the register holding part of the pointer it
// came from, so the callers can be reading no more than the half-word -- which
// is what the return type says.
template <unsigned Field, unsigned Offset>
unsigned short NFS_THISCALL ReadWordOfField(void* self) {
    return *reinterpret_cast<unsigned short*>(At<unsigned char*>(self, Field)
                                              + Offset);
}

// One more in the field, and that is also the answer.
template <unsigned Field>
unsigned NFS_THISCALL IncrementField(void* self) {
    return ++At<unsigned>(self, Field);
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

// Whether the field holds exactly that number, `al` and nothing above it again.
template <unsigned Field, unsigned Value>
unsigned char NFS_THISCALL FieldEqualsValue(void* self) {
    return At<unsigned>(self, Field) == Value ? 1 : 0;
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x0049ae50, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x0049ae50, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_BIND_CODE(0x0049bd90, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x0049bd90, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_BIND_CODE(0x004a06e0, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x004a06e0, nfs::shape9::ReadWordOfField<0xcu, 0x2u>);
NFS_BIND_CODE(0x004b4c20, nfs::shape9::ClearThreeFields<0x38u, 0x3cu, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x004b4c20, nfs::shape9::ClearThreeFields<0x38u, 0x3cu, 0x40u>);
NFS_BIND_CODE(0x004c7f90, nfs::shape9::CallSameArgs<0x4c4b90u>);
NFS_DIAGNOSTIC_CODE(0x004c7f90, nfs::shape9::CallSameArgs<0x4c4b90u>);
NFS_BIND_CODE(0x006ff7c0, nfs::shape9::RigidBody_DoPenetration);
NFS_DIAGNOSTIC_CODE(0x006ff7c0, nfs::shape9::RigidBody_DoPenetration);
NFS_BIND_CODE(0x006ff8a0, nfs::shape9::AlwaysZeroThree);
NFS_DIAGNOSTIC_CODE(0x006ff8a0, nfs::shape9::AlwaysZeroThree);
NFS_BIND_CODE(0x006ff8b0, nfs::shape9::AlwaysZeroThree);
NFS_DIAGNOSTIC_CODE(0x006ff8b0, nfs::shape9::AlwaysZeroThree);
NFS_BIND_CODE(0x006ffc20, nfs::shape9::AlwaysZeroThree);
NFS_DIAGNOSTIC_CODE(0x006ffc20, nfs::shape9::AlwaysZeroThree);
NFS_BIND_CODE(0x006ffc30, nfs::shape9::AlwaysZeroThree);
NFS_DIAGNOSTIC_CODE(0x006ffc30, nfs::shape9::AlwaysZeroThree);
NFS_BIND_CODE(0x00700820, nfs::shape9::FieldEqualsValue<0x4u, 0xffffffffu>);
NFS_DIAGNOSTIC_CODE(0x00700820, nfs::shape9::FieldEqualsValue<0x4u, 0xffffffffu>);
NFS_BIND_CODE(0x00707a80, nfs::shape9::FieldEqualsValue<0xcu, 0x9u>);
NFS_DIAGNOSTIC_CODE(0x00707a80, nfs::shape9::FieldEqualsValue<0xcu, 0x9u>);

}  // namespace
