#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape7 {

// The object is taken apart into two pieces and one of them is put back
// together with the second argument. Which of the two pieces that is depends on
// which way round the original wrote the two `lea`, and the image holds both
// spellings, so there are two templates rather than one: here the piece is the
// one the first call filled through its second argument.
template <unsigned Split, unsigned Combine>
unsigned SplitThenCombineLow(void* self, void* a) {
    void* first = nullptr;
    void* second = nullptr;
    // `CodeAt`, not `OriginalAt`: both are plain `call ADDRESS` in the
    // original, and several of the addresses are ones we have since replaced.
    CodeAt<void(void*, void**, void**)>(Split)(self, &first, &second);
    return CodeAt<unsigned(void*, void*, void*)>(Combine)(self, first, a);
}

// The other spelling: the piece is the one the first call filled through its
// third argument, and it goes on behind the second argument rather than in
// front of it.
template <unsigned Split, unsigned Combine>
unsigned SplitThenCombineHigh(void* self, void* a) {
    void* first = nullptr;
    void* second = nullptr;
    if constexpr (Split == 0x515690u && Combine == 0x515730u) {
        frontend::FEObject::ReadSurfaceScale(
            static_cast<frontend::FEObject*>(self),
            reinterpret_cast<float*>(&first), reinterpret_cast<float*>(&second));
        return frontend::FEObject::WriteSurfaceScale(
            static_cast<frontend::FEObject*>(self),
            reinterpret_cast<unsigned>(a), reinterpret_cast<unsigned>(second));
    } else {
        CodeAt<void(void*, void**, void**)>(Split)(self, &first, &second);
        return CodeAt<unsigned(void*, void*, void*)>(Combine)(self, a, second);
    }
}

}  // namespace nfs::shape7

namespace {

NFS_BIND_CODE(0x00527e30, nfs::shape7::SplitThenCombineLow<0x514fd0u, 0x524cc0u>);
NFS_DIAGNOSTIC_CODE(0x00527e30, nfs::shape7::SplitThenCombineLow<0x514fd0u, 0x524cc0u>);
NFS_BIND_CODE(0x00564af0, nfs::shape7::SplitThenCombineHigh<0x514fd0u, 0x524cc0u>);
NFS_DIAGNOSTIC_CODE(0x00564af0, nfs::shape7::SplitThenCombineHigh<0x514fd0u, 0x524cc0u>);
NFS_BIND_CODE(0x00564b60, nfs::shape7::SplitThenCombineHigh<0x515140u, 0x524e20u>);
NFS_DIAGNOSTIC_CODE(0x00564b60, nfs::shape7::SplitThenCombineHigh<0x515140u, 0x524e20u>);
NFS_BIND_CODE(0x00564b90, nfs::shape7::SplitThenCombineHigh<0x524ee0u, 0x525050u>);
NFS_DIAGNOSTIC_CODE(0x00564b90, nfs::shape7::SplitThenCombineHigh<0x524ee0u, 0x525050u>);
NFS_BIND_CODE(0x00564bc0, nfs::shape7::SplitThenCombineLow<0x524ee0u, 0x525050u>);
NFS_DIAGNOSTIC_CODE(0x00564bc0, nfs::shape7::SplitThenCombineLow<0x524ee0u, 0x525050u>);
NFS_BIND_CODE(0x00564c60, nfs::shape7::SplitThenCombineHigh<0x515690u, 0x515730u>);
NFS_DIAGNOSTIC_CODE(0x00564c60, nfs::shape7::SplitThenCombineHigh<0x515690u, 0x515730u>);

}  // namespace
