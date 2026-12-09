#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/memory/release_transport.h"
#include "core/original_data/shared/objects.h"

// Existing channel destructor bodies; their table resets and owned buffers
// remain in the respective implementations.
namespace nfs::audio {
void NFS_THISCALL Destroy_4a1390(void* self);
void NFS_THISCALL Destroy_4a19c0(void* self);
void NFS_THISCALL Destroy_4a3110(void* self);
void NFS_THISCALL Destroy_4a3810(void* self);
void NFS_THISCALL Destroy_4a67c0(void* self);
void NFS_THISCALL Destroy_4a7b60(void* self);
}  // namespace nfs::audio

namespace nfs::sweep39 {
template <auto Table, unsigned Offset>
void NFS_THISCALL ReleaseOneAndRebase(void* self);
void NFS_THISCALL ReleaseThreeAndRebase_4977e0(void* self);
}  // namespace nfs::sweep39

namespace nfs::anim {
namespace {

struct AnimationChannelBase {
    NfsCodePtr const* dispatch;

    static void NFS_THISCALL ResetDispatch(AnimationChannelBase*);
    template <unsigned Identity>
    static void NFS_THISCALL RestoreDispatch(AnimationChannelBase*);
    static AnimationChannelBase* NFS_THISCALL Delete(AnimationChannelBase*, unsigned);

    template <unsigned Extent, unsigned Identity, auto Destroy = &ResetDispatch>
    static AnimationChannelBase* NFS_THISCALL DeleteSized(AnimationChannelBase*, unsigned);
};
static_assert(offsetof(AnimationChannelBase, dispatch) == 0);

using SizedRelease = void(void*, unsigned);

__attribute__((naked, noipa))
void NFS_THISCALL AnimationChannelBase::ResetDispatch(AnimationChannelBase*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(animationChannelDispatch)) : "memory");
}

// These entries share the base write but retain separate native identities.
template <unsigned Identity>
__attribute__((naked, noipa))
void NFS_THISCALL AnimationChannelBase::RestoreDispatch(AnimationChannelBase*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(animationChannelDispatch)) : "memory");
}

// The derived channels use the current animation release callback. Read the
// low flag byte after the chosen destructor, and fetch the callback after both pushes.
template <unsigned Extent, unsigned Identity, auto Destroy>
__attribute__((naked, noipa, no_icf))
AnimationChannelBase* NFS_THISCALL AnimationChannelBase::DeleteSized(
    AnimationChannelBase*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[destroy]\n\ttestb $1,8(%%esp)\n\tje 1f\n\t"
        "push %[size]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall *%[release]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : [destroy] "i"(Destroy),
            [size] "i"(Extent),
            [release] "m"(*reinterpret_cast<SizedRelease* volatile*>(NFS_AT(data_008EE4D4)))
        : "memory", "cc");
}

// The unsized base uses the runtime heap. Unlike the derived entries, it
// tests the physical low flag byte before restoring the base dispatch table.
__attribute__((naked, noipa))
AnimationChannelBase* NFS_THISCALL AnimationChannelBase::Delete(AnimationChannelBase*, unsigned) {
    asm volatile(
        "testb $1,4(%%esp)\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tmovl $%c[table],(%%esi)\n\tje 1f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : [table] "i"(NFS_AT(animationChannelDispatch)),
            [release] "i"(&memory::runtime::ReleaseUnspecified)
        : "memory", "cc");
}

}  // namespace
}  // namespace nfs::anim

NFS_BIND_CODE(0x0048d370, nfs::anim::AnimationChannelBase::Delete);
NFS_DIAGNOSTIC_CODE(0x0048d370, nfs::anim::AnimationChannelBase::Delete);
NFS_BIND_CODE(0x004947e0, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004947e0u>);
NFS_DIAGNOSTIC_CODE(0x004947e0, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004947e0u>);
NFS_BIND_CODE(0x00498d40, nfs::anim::AnimationChannelBase::DeleteSized<0x2cu, 0x00498d40u>);
NFS_DIAGNOSTIC_CODE(0x00498d40, nfs::anim::AnimationChannelBase::DeleteSized<0x2cu, 0x00498d40u>);
NFS_BIND_CODE(0x004998c0, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x004998c0u>);
NFS_DIAGNOSTIC_CODE(0x004998c0, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x004998c0u>);
NFS_BIND_CODE(0x00499950, nfs::anim::AnimationChannelBase::DeleteSized<0x80u, 0x00499950u>);
NFS_DIAGNOSTIC_CODE(0x00499950, nfs::anim::AnimationChannelBase::DeleteSized<0x80u, 0x00499950u>);
NFS_BIND_CODE(0x0049a2c0, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x0049a2c0u>);
NFS_DIAGNOSTIC_CODE(0x0049a2c0, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x0049a2c0u>);
NFS_BIND_CODE(0x0049ca50, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x0049ca50u>);
NFS_DIAGNOSTIC_CODE(0x0049ca50, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x0049ca50u>);
NFS_BIND_CODE(0x0049cad0, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x0049cad0u>);
NFS_DIAGNOSTIC_CODE(0x0049cad0, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x0049cad0u>);
NFS_BIND_CODE(0x0049cbb0, nfs::anim::AnimationChannelBase::DeleteSized<0x1cu, 0x0049cbb0u>);
NFS_DIAGNOSTIC_CODE(0x0049cbb0, nfs::anim::AnimationChannelBase::DeleteSized<0x1cu, 0x0049cbb0u>);
NFS_BIND_CODE(0x0049cc30, nfs::anim::AnimationChannelBase::DeleteSized<0x1cu, 0x0049cc30u>);
NFS_DIAGNOSTIC_CODE(0x0049cc30, nfs::anim::AnimationChannelBase::DeleteSized<0x1cu, 0x0049cc30u>);
NFS_BIND_CODE(0x0049ce70, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x0049ce70u>);
NFS_DIAGNOSTIC_CODE(0x0049ce70, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x0049ce70u>);
NFS_BIND_CODE(0x004a5d60, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x004a5d60u>);
NFS_DIAGNOSTIC_CODE(0x004a5d60, nfs::anim::AnimationChannelBase::DeleteSized<0x14u, 0x004a5d60u>);
NFS_BIND_CODE(0x004a6780, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004a6780u>);
NFS_DIAGNOSTIC_CODE(0x004a6780, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004a6780u>);
NFS_BIND_CODE(0x004a6ce0, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004a6ce0u>);
NFS_DIAGNOSTIC_CODE(0x004a6ce0, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004a6ce0u>);
NFS_BIND_CODE(0x004a7560, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004a7560u>);
NFS_DIAGNOSTIC_CODE(0x004a7560, nfs::anim::AnimationChannelBase::DeleteSized<0x18u, 0x004a7560u>);
NFS_BIND_CODE(0x004a30e0, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a30e0u, &nfs::audio::Destroy_4a3110>);
NFS_DIAGNOSTIC_CODE(0x004a30e0, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a30e0u, &nfs::audio::Destroy_4a3110>);
NFS_BIND_CODE(0x004a37e0, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a37e0u, &nfs::audio::Destroy_4a3810>);
NFS_DIAGNOSTIC_CODE(0x004a37e0, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a37e0u, &nfs::audio::Destroy_4a3810>);
NFS_BIND_CODE(0x004a4220, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a4220u, &nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868), 0x20u>>);
NFS_DIAGNOSTIC_CODE(0x004a4220, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a4220u, &nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868), 0x20u>>);
NFS_BIND_CODE(0x004a57c0, nfs::anim::AnimationChannelBase::DeleteSized<0x40u, 0x004a57c0u, &nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868, 0x50), 0x10u>>);
NFS_DIAGNOSTIC_CODE(0x004a57c0, nfs::anim::AnimationChannelBase::DeleteSized<0x40u, 0x004a57c0u, &nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868, 0x50), 0x10u>>);
NFS_BIND_CODE(0x004a5d30, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a5d30u, &nfs::sweep39::ReleaseThreeAndRebase_4977e0>);
NFS_DIAGNOSTIC_CODE(0x004a5d30, nfs::anim::AnimationChannelBase::DeleteSized<0x30u, 0x004a5d30u, &nfs::sweep39::ReleaseThreeAndRebase_4977e0>);
NFS_BIND_CODE(0x004a8820, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004a8820u, &nfs::audio::Destroy_4a19c0>);
NFS_DIAGNOSTIC_CODE(0x004a8820, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004a8820u, &nfs::audio::Destroy_4a19c0>);
NFS_BIND_CODE(0x004a88b0, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004a88b0u, &nfs::audio::Destroy_4a1390>);
NFS_DIAGNOSTIC_CODE(0x004a88b0, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004a88b0u, &nfs::audio::Destroy_4a1390>);
NFS_BIND_CODE(0x004a9990, nfs::anim::AnimationChannelBase::DeleteSized<0x80u, 0x004a9990u, &nfs::audio::Destroy_4a67c0>);
NFS_DIAGNOSTIC_CODE(0x004a9990, nfs::anim::AnimationChannelBase::DeleteSized<0x80u, 0x004a9990u, &nfs::audio::Destroy_4a67c0>);
NFS_BIND_CODE(0x004a9ac0, nfs::anim::AnimationChannelBase::DeleteSized<0x5cu, 0x004a9ac0u, &nfs::audio::Destroy_4a7b60>);
NFS_DIAGNOSTIC_CODE(0x004a9ac0, nfs::anim::AnimationChannelBase::DeleteSized<0x5cu, 0x004a9ac0u, &nfs::audio::Destroy_4a7b60>);
NFS_BIND_CODE(0x004a9fc0, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004a9fc0u, &nfs::audio::Destroy_4a1390>);
NFS_DIAGNOSTIC_CODE(0x004a9fc0, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004a9fc0u, &nfs::audio::Destroy_4a1390>);
NFS_BIND_CODE(0x004aa000, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004aa000u, &nfs::audio::Destroy_4a1390>);
NFS_DIAGNOSTIC_CODE(0x004aa000, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004aa000u, &nfs::audio::Destroy_4a1390>);
NFS_BIND_CODE(0x004aa040, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004aa040u, &nfs::audio::Destroy_4a19c0>);
NFS_DIAGNOSTIC_CODE(0x004aa040, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004aa040u, &nfs::audio::Destroy_4a19c0>);
NFS_BIND_CODE(0x004aa080, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004aa080u, &nfs::audio::Destroy_4a19c0>);
NFS_DIAGNOSTIC_CODE(0x004aa080, nfs::anim::AnimationChannelBase::DeleteSized<0x24u, 0x004aa080u, &nfs::audio::Destroy_4a19c0>);

NFS_BIND_CODE(0x0048d3a0, nfs::anim::AnimationChannelBase::RestoreDispatch<0x0048d3a0>);
NFS_DIAGNOSTIC_CODE(0x0048d3a0, nfs::anim::AnimationChannelBase::RestoreDispatch<0x0048d3a0>);
NFS_BIND_CODE(0x0048d4a0,
    nfs::memory::DeleteOwnedStorage<0x0048d4a0, &nfs::anim::AnimationChannelBase::RestoreDispatch<0x0048d3a0>>);
NFS_DIAGNOSTIC_CODE(0x0048d4a0,
    nfs::memory::DeleteOwnedStorage<0x0048d4a0, &nfs::anim::AnimationChannelBase::RestoreDispatch<0x0048d3a0>>);
NFS_BIND_CODE(0x004946e0, nfs::anim::AnimationChannelBase::RestoreDispatch<0x004946e0>);
NFS_DIAGNOSTIC_CODE(0x004946e0, nfs::anim::AnimationChannelBase::RestoreDispatch<0x004946e0>);
NFS_BIND_CODE(0x004a3040,
    nfs::memory::DeleteOwnedStorage<0x004a3040, &nfs::anim::AnimationChannelBase::RestoreDispatch<0x004946e0>>);
NFS_DIAGNOSTIC_CODE(0x004a3040,
    nfs::memory::DeleteOwnedStorage<0x004a3040, &nfs::anim::AnimationChannelBase::RestoreDispatch<0x004946e0>>);
