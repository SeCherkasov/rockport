#include "game/render/particles/xbox360_particles.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitter.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}

namespace nfs::render {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
unsigned char* RingNext(void* node) { return At<unsigned char*>(node, 0); }
const unsigned char* RingNext(const void* node) {
    return At<const unsigned char*>(node, 0);
}
using CopyTransformFn = void(void*, const void*);
}

// 503A90: the population word gates a sum of each child's particle count.
unsigned EmitterGroup::ParticleCount() const {
    if (field_1c == 0) return 0;
    const auto* const head = reinterpret_cast<const unsigned char*>(&field_8);
    unsigned total = 0;
    for (const unsigned char* node = RingNext(head); node != head; node = RingNext(node)) {
        total += At<unsigned short>(node, 0x1c);
    }
    return total;
}

// 503B60: a forced request succeeds even for an empty group. Otherwise the
// bound emitter data must allow one-shot emission before its flag is set.
int EmitterGroup::MakeOneShot(unsigned char forced) {
    auto* const head = reinterpret_cast<unsigned char*>(&field_8);
    unsigned char passed = 0;
    for (unsigned char* node = RingNext(head); node != head; node = RingNext(node)) {
        if (forced == 0) {
            unsigned char* const info = At<unsigned char*>(node, 0x7c);
            if (At<void*>(info, 0x4) == nullptr) continue;
            unsigned char* const owner = static_cast<unsigned char*>(xbox360_particles::EmitterAttributeBase(info));
            if (At<unsigned char>(owner, 0x112) == 0) continue;
            passed = 1;
        }
        At<unsigned>(node, 0x18) |= 1u;
    }
    return (forced != 0 || passed != 0) ? 1 : 0;
}

// 503BC0: publish the group transform before visiting its children. Reload
// each link after CopyMatrix, which can observe and change the owning ring.
void EmitterGroup::SetTransform(const void* source) {
    ::nfs::Named<CopyTransformFn>(&::nfs::math::CopyMatrix4x4_444fe0)(
        &field_20, source);
    auto* const head = reinterpret_cast<unsigned char*>(&field_8);
    for (unsigned char* node = RingNext(head); node != head; node = RingNext(node)) {
        ::nfs::Named<CopyTransformFn>(&::nfs::math::CopyMatrix4x4_444fe0)(
            node + 0x20, source);
    }
}

// 503C30/503C50: visit children first; publish the group's enable bit last.
void EmitterGroup::EnableEmission() {
    void* const head = &field_8;
    void* node = field_8;
    while (node != head) {
        static_cast<Emitter*>(node)->field_18 |= 0x10u;
        node = static_cast<Emitter*>(node)->next;
    }
    field_18 |= 0x10u;
}
void EmitterGroup::DisableEmission() {
    void* const head = &field_8;
    void* node = field_8;
    while (node != head) {
        static_cast<Emitter*>(node)->field_18 &= ~0x10u;
        node = static_cast<Emitter*>(node)->next;
    }
    field_18 &= ~0x10u;
}

void* NFS_THISCALL EmitterGroup::SetCompletionCallback(
    EmitterGroup* group, void* context, unsigned callbackAddress) {
    asm volatile("" : "+r"(context), "+r"(callbackAddress) : : "memory");
    static_cast<volatile unsigned&>(group->field_60) = reinterpret_cast<unsigned>(context);
    static_cast<volatile unsigned&>(group->field_6c) = callbackAddress;
    return context;
}

// 4FF180: detach the completion observer before its owner can be released.
void EmitterGroup::ClearCompletionCallback() {
    field_60 = 0;
    field_6c = 0;
}

void NFS_THISCALL RaiseFlags_503c30(void* self) {
    static_cast<EmitterGroup*>(self)->EnableEmission();
}
void NFS_THISCALL ClearFlags_503c50(void* self) {
    static_cast<EmitterGroup*>(self)->DisableEmission();
}
unsigned NFS_THISCALL ClearPair_4ff180(void* self) {
    static_cast<EmitterGroup*>(self)->ClearCompletionCallback();
    return 0;
}
}  // namespace nfs::render

namespace nfs::file {
unsigned NFS_THISCALL EmitterGroup_GetNumParticles(void* self) {
    return static_cast<::nfs::render::EmitterGroup*>(self)->ParticleCount();
}
int NFS_THISCALL EmitterGroup_MakeOneShot(void* self, unsigned char forced) {
    return static_cast<::nfs::render::EmitterGroup*>(self)->MakeOneShot(forced);
}
void NFS_THISCALL Broadcast_503bc0(void* self, const void* matrix) {
    static_cast<::nfs::render::EmitterGroup*>(self)->SetTransform(matrix);
}
}

NFS_BIND_CODE(0x00503a90, nfs::file::EmitterGroup_GetNumParticles);
NFS_DIAGNOSTIC_CODE(0x00503a90, nfs::file::EmitterGroup_GetNumParticles);
NFS_BIND_CODE(0x00503b60, nfs::file::EmitterGroup_MakeOneShot);
NFS_DIAGNOSTIC_CODE(0x00503b60, nfs::file::EmitterGroup_MakeOneShot);
NFS_BIND_CODE(0x00503bc0, nfs::file::Broadcast_503bc0);
NFS_DIAGNOSTIC_CODE(0x00503bc0, nfs::file::Broadcast_503bc0);
NFS_BIND_CODE(0x00503c30, nfs::render::RaiseFlags_503c30);
NFS_DIAGNOSTIC_CODE(0x00503c30, nfs::render::RaiseFlags_503c30);
NFS_BIND_CODE(0x00503c50, nfs::render::ClearFlags_503c50);
NFS_DIAGNOSTIC_CODE(0x00503c50, nfs::render::ClearFlags_503c50);
NFS_BIND_CODE(0x004ff160, nfs::render::EmitterGroup::SetCompletionCallback);
NFS_DIAGNOSTIC_CODE(0x004ff160, nfs::render::EmitterGroup::SetCompletionCallback);
NFS_BIND_CODE(0x004ff180, nfs::render::ClearPair_4ff180);
NFS_DIAGNOSTIC_CODE(0x004ff180, nfs::render::ClearPair_4ff180);
