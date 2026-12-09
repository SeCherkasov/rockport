#include "game/containers/sorted_pair_lookup.h"
#include "core/hook.h"
#include "core/original.h"

// Each wrapper receives four cdecl words. Pair searches use the named owner;
// the other profiles retain their existing target and ignored comparator.
// Cache the incoming output address before the call: the output may alias the
// wrapper's true incoming result word. The wrapper returns that saved address.

namespace nfs::sweep02 {

void* LowerBoundStride16(void* result, void* first, void* last,
                         const void* wanted);
void* UpperBoundStride16(void* result, void* first, void* last,
                         const void* wanted);
void* LowerBoundStride4(void* result, void* first, void* last,
                        const void* wanted);
void* UpperBoundStride4(void* result, void* first, void* last,
                        const void* wanted);

}  // namespace nfs::sweep02

namespace nfs::stl {

namespace {

using BoundFn = void*(void*, void*, void*, const void*, unsigned);

}  // namespace

template <unsigned Bound>
void* CallBound(void* result, void* first, void* last, const void* wanted) {
    void* cachedResult = result;
    asm volatile("" : "+r"(cachedResult) : : "memory");
    CodeAt<BoundFn>(Bound)(cachedResult, first, last, wanted, 0u);
    return cachedResult;
}

// Hold the output address across publication through an aliased incoming word.
void* CallLowerBound8(void* result, void* first, void* last, const void* wanted) {
    void* cachedResult = result;
    asm volatile("" : "+r"(cachedResult) : : "memory");
    ::nfs::containers::SortedPairLookup::LowerBoundTo(cachedResult, first, last, wanted);
    return cachedResult;
}

void* CallUpperBound8(void* result, void* first, void* last, const void* wanted) {
    void* cachedResult = result;
    asm volatile("" : "+r"(cachedResult) : : "memory");
    ::nfs::containers::SortedPairLookup::UpperBoundTo(cachedResult, first, last, wanted);
    return cachedResult;
}

void* CallLowerBoundStride16(void* result, void* first, void* last,
                             const void* wanted) {
    void* cachedResult = result;
    asm volatile("" : "+r"(cachedResult) : : "memory");
    CodeAt<BoundFn>(0x006f6a30u)(cachedResult, first, last, wanted, 0u);
    return cachedResult;
}

void* CallUpperBoundStride16(void* result, void* first, void* last,
                             const void* wanted) {
    void* cachedResult = result;
    asm volatile("" : "+r"(cachedResult) : : "memory");
    CodeAt<BoundFn>(0x006f6ae0u)(cachedResult, first, last, wanted, 0u);
    return cachedResult;
}

void* CallLowerBoundStride4(void* result, void* first, void* last,
                            const void* wanted) {
    void* cachedResult = result;
    asm volatile("" : "+r"(cachedResult) : : "memory");
    CodeAt<BoundFn>(0x006f6a90u)(cachedResult, first, last, wanted, 0u);
    return cachedResult;
}

void* CallUpperBoundStride4(void* result, void* first, void* last,
                            const void* wanted) {
    void* cachedResult = result;
    asm volatile("" : "+r"(cachedResult) : : "memory");
    CodeAt<BoundFn>(0x006f6b40u)(cachedResult, first, last, wanted, 0u);
    return cachedResult;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x004cbad0, nfs::stl::CallUpperBound8);
NFS_DIAGNOSTIC_CODE(0x004cbad0, nfs::stl::CallUpperBound8);
NFS_BIND_CODE(0x004cbb00, nfs::stl::CallLowerBound8);
NFS_DIAGNOSTIC_CODE(0x004cbb00, nfs::stl::CallLowerBound8);
NFS_BIND_CODE(0x004cbb30, nfs::stl::CallLowerBound8);
NFS_DIAGNOSTIC_CODE(0x004cbb30, nfs::stl::CallLowerBound8);
NFS_BIND_CODE(0x00509420, nfs::stl::CallLowerBound8);
NFS_DIAGNOSTIC_CODE(0x00509420, nfs::stl::CallLowerBound8);
NFS_BIND_CODE(0x00509450, nfs::stl::CallUpperBound8);
NFS_DIAGNOSTIC_CODE(0x00509450, nfs::stl::CallUpperBound8);
NFS_BIND_CODE(0x005d5380, nfs::stl::CallUpperBound8);
NFS_DIAGNOSTIC_CODE(0x005d5380, nfs::stl::CallUpperBound8);
NFS_BIND_CODE(0x005d53b0, nfs::stl::CallLowerBound8);
NFS_DIAGNOSTIC_CODE(0x005d53b0, nfs::stl::CallLowerBound8);
NFS_BIND_CODE(0x005d53e0, nfs::stl::CallLowerBound8);
NFS_DIAGNOSTIC_CODE(0x005d53e0, nfs::stl::CallLowerBound8);
NFS_BIND_CODE(0x005d5410, nfs::stl::CallLowerBound8);
NFS_DIAGNOSTIC_CODE(0x005d5410, nfs::stl::CallLowerBound8);
NFS_BIND_CODE(0x00680560, nfs::stl::CallUpperBound8);
NFS_DIAGNOSTIC_CODE(0x00680560, nfs::stl::CallUpperBound8);
NFS_BIND_CODE(0x00680590, nfs::stl::CallLowerBound8);
NFS_DIAGNOSTIC_CODE(0x00680590, nfs::stl::CallLowerBound8);
NFS_BIND_CODE(0x006f7ba0, nfs::stl::CallLowerBoundStride16);
NFS_DIAGNOSTIC_CODE(0x006f7ba0, nfs::stl::CallLowerBoundStride16);
NFS_BIND_CODE(0x006f7bd0, nfs::stl::CallLowerBoundStride4);
NFS_DIAGNOSTIC_CODE(0x006f7bd0, nfs::stl::CallLowerBoundStride4);
NFS_BIND_CODE(0x006f7c00, nfs::stl::CallUpperBoundStride16);
NFS_DIAGNOSTIC_CODE(0x006f7c00, nfs::stl::CallUpperBoundStride16);
NFS_BIND_CODE(0x006f7c30, nfs::stl::CallUpperBoundStride4);
NFS_DIAGNOSTIC_CODE(0x006f7c30, nfs::stl::CallUpperBoundStride4);
NFS_BIND_CODE(0x0077d1a0, nfs::stl::CallBound<0x0077cb70>);
NFS_DIAGNOSTIC_CODE(0x0077d1a0, nfs::stl::CallBound<0x0077cb70>);
