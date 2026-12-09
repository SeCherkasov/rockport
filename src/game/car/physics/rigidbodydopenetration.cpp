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

// Three fields cleared, at offsets that have nothing to do with each other.
template <unsigned First, unsigned Second, unsigned Third>
void NFS_THISCALL ClearThreeFields(void* self) {
    At<unsigned>(self, First) = 0u;
    At<unsigned>(self, Second) = 0u;
    At<unsigned>(self, Third) = 0u;
}

// Whether the byte holds anything. The original writes `al` and nothing above
// it, which is what the return type says.
template <unsigned Field>
unsigned char NFS_THISCALL ByteFieldIsSet(void* self) {
    return At<unsigned char>(self, Field) != 0u ? 1 : 0;
}

// A number two pointers deep, in st(0) the way a float comes back.
template <unsigned Field, unsigned Offset>
float NFS_THISCALL FloatThroughTwoFields(void* self) {
    void* first = At<void*>(self, Field);
    void* second = *static_cast<void**>(first);
    return At<float>(second, Offset);
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x00670e80, nfs::shape9::RigidBody_DoPenetration);
NFS_DIAGNOSTIC_CODE(0x00670e80, nfs::shape9::RigidBody_DoPenetration);
NFS_BIND_CODE(0x00671150, nfs::shape9::FloatThroughTwoFields<0x30u, 0x6cu>);
NFS_DIAGNOSTIC_CODE(0x00671150, nfs::shape9::FloatThroughTwoFields<0x30u, 0x6cu>);
NFS_BIND_CODE(0x00671170, nfs::shape9::FloatThroughTwoFields<0x30u, 0x3cu>);
NFS_DIAGNOSTIC_CODE(0x00671170, nfs::shape9::FloatThroughTwoFields<0x30u, 0x3cu>);
NFS_BIND_CODE(0x00686fe0, nfs::shape9::RigidBody_DoPenetration);
NFS_DIAGNOSTIC_CODE(0x00686fe0, nfs::shape9::RigidBody_DoPenetration);
NFS_BIND_CODE(0x0068cd90, nfs::shape9::ClearThreeFields<0xb8u, 0xbcu, 0x68u>);
NFS_DIAGNOSTIC_CODE(0x0068cd90, nfs::shape9::ClearThreeFields<0xb8u, 0xbcu, 0x68u>);
NFS_BIND_CODE(0x0068cf50, nfs::shape9::RigidBody_DoPenetration);
NFS_DIAGNOSTIC_CODE(0x0068cf50, nfs::shape9::RigidBody_DoPenetration);
NFS_BIND_CODE(0x00693690, nfs::shape9::AlwaysZeroThree);
NFS_DIAGNOSTIC_CODE(0x00693690, nfs::shape9::AlwaysZeroThree);


NFS_BIND_CODE(0x006b6330, nfs::shape9::FloatThroughTwoFields<0x18u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006b6330, nfs::shape9::FloatThroughTwoFields<0x18u, 0x2cu>);
NFS_BIND_CODE(0x006b6340, nfs::shape9::FloatThroughTwoFields<0x18u, 0x3cu>);
NFS_DIAGNOSTIC_CODE(0x006b6340, nfs::shape9::FloatThroughTwoFields<0x18u, 0x3cu>);
NFS_BIND_CODE(0x006b9190, nfs::shape9::RigidBody_DoPenetration);
NFS_DIAGNOSTIC_CODE(0x006b9190, nfs::shape9::RigidBody_DoPenetration);

}  // namespace
