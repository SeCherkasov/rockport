#include "game/math/curves/u_spline.h"
#if !defined(__x86_64__)
#include "game/stl/original_data/low_rdata.h"
#endif
#include "game/math/transforms/identity_transform.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#include "core/opaque.h"
#if !defined(__x86_64__)
#include "game/containers/linked_list.h"
#else
#include <cstdlib>
#include <cstdint>
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {
// 0x005d5ed0 has no local native EH frame: allocation completes before stores.
USpline* USpline::Initialize() {
    unsigned char* const bytes = reinterpret_cast<unsigned char*>(this);

    #if defined(__x86_64__)
    void** const node = static_cast<void**>(std::malloc(0x18));
    if (node != nullptr) node[0] = node;
    // LinkSentinel deliberately faults on allocation exhaustion at its
    // second link store; retain that boundary instead of accepting no head.
    auto* const previous = reinterpret_cast<void* volatile*>(
        reinterpret_cast<std::uintptr_t>(node) + sizeof(void*));
    if (previous != nullptr) *previous = node;
#else
    void* const node = containers::NodeList::CreateTaggedSentinel(
        0x18, reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
#endif
    nodes.sentinel = node;
    nodes.count = 0u;
    basisKind = 2u;

    const auto* const source = ::nfs::Opaque(::nfs::math::IdentityTransformWords());
    unsigned* const target = reinterpret_cast<unsigned*>(bytes);
    target[0] = source[0];
    target[1] = source[1];
    target[2] = source[2];
    target[3] = source[3];
    target[4] = source[4];
    target[5] = source[5];
    target[6] = source[6];
    target[7] = source[7];
    target[8] = source[8];
    target[9] = source[9];
    target[10] = source[10];
    target[11] = source[11];
    target[12] = source[12];
    target[13] = source[13];
    target[14] = source[14];
    target[15] = source[15];

    unk_40[2] = 0u;
    unk_40[1] = 0u;
    unk_40[0] = 0u;
    unk_40[3] = 0x3f800000u;
    unk_50[2] = 0u;
    unk_50[1] = 0u;
    unk_50[0] = 0u;
    unk_50[3] = 0x3f800000u;
    return this;
}

// 0x005d51e0 returns the released sentinel through the list provider.
void* NFS_THISCALL USpline::DestroyEntry(USpline* spline) {
    #if defined(__x86_64__)
    void* const sentinel = spline->nodes.sentinel;
    // The return is an address token, not a live pointer after release.
    const volatile std::uintptr_t released = reinterpret_cast<std::uintptr_t>(sentinel);
    void** const head = static_cast<void**>(sentinel);
    void** node = static_cast<void**>(head[0]);
    head[0] = head;
    head[1] = head;
    spline->nodes.count = 0;
    while (node != sentinel) {
        void** const next = static_cast<void**>(node[0]);
        std::free(node);
        node = next;
    }
    std::free(sentinel);
    spline->nodes.sentinel = nullptr;
    return reinterpret_cast<void*>(released);
#else
    return reinterpret_cast<containers::NodeList*>(&spline->nodes)->DestroyFast16Storage();
#endif
}
}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d51e0, nfs::math::USpline::DestroyEntry);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d51e0, nfs::math::USpline::DestroyEntry);
#endif
