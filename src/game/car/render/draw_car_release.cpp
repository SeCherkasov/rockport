#include "game/car/render/draw_car_render_service.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/stl/legacy/nodetraits.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
volatile DrawCarWord& ClassWord(void* owner, unsigned offset) {
    return *reinterpret_cast<volatile DrawCarWord*>(
        static_cast<unsigned char*>(owner) + offset);
}
using PartTree = stl::TreeOf<stl::Node18>;
using PartNode = stl::NodeOf<stl::Node18>;
PartTree* HiddenTree(DrawCarRenderService& owner) {
    return reinterpret_cast<PartTree*>(&owner.hiddenParts);
}
}  // namespace

struct DrawCarRelease {
    DrawCarRenderService* owner;
    // Native states: 1 = hidden-part tree then base, 0 = base, -1 = disarmed.
    volatile int credit = -1;
};

void DrawCarRenderService::InstallReleaseTables() {
    ClassWord(this, 0) = NFS_AT(rdata_008AD798, 0xa4);
    ClassWord(this, 8) = NFS_AT(rdata_008AD798, 0x9c);
    ClassWord(this, 0x4c) = NFS_AT(rdata_008AD798, 0x80);
    ClassWord(this, 0x54) = NFS_AT(rdata_008AD798);
    ClassWord(this, 0x60) = NFS_AT(rdata_008AD778);
}
void DrawCarRenderService::CloseOwnedService(DrawCarRelease& release) {
    void* const task = Held(service);
    release.credit = 1;
    if (task) {
        reinterpret_cast<sim::SimObject*>(this)->CloseService(task);
        service = nullptr;
    }
}
void DrawCarRenderService::ReleaseHiddenParts(DrawCarRelease& release) {
    auto* const head = reinterpret_cast<PartNode*>(hiddenParts.head);
    auto* const first = Held(head->left);
    PartNode* ignored;
    release.credit = 0;
    stl::EraseRange<stl::Node18>(HiddenTree(*this), &ignored, first, head);
    // Erasure can replace the sentinel; the pool packet uses this fresh cell.
    auto* const remainingHead = hiddenParts.head;
    if (remainingHead)
        memory::FastMemFree(memory::kFastMem, remainingHead, 0x18, nullptr);
    hiddenParts.head = nullptr;
    hiddenParts.count = 0;
}
void DrawCarRenderService::DestroyBody(void* payload) {
    auto& release = *static_cast<DrawCarRelease*>(payload);
    auto* const owner = release.owner;
    owner->InstallReleaseTables();
    owner->CloseOwnedService(release);
    owner->ReleaseHiddenParts(release);
    release.credit = -1;
    DrawVehicleResources::Destroy(owner);
}
void DrawCarRenderService::ReleaseOne(void* payload) {
    auto& release = *static_cast<DrawCarRelease*>(payload);
    const int credit = release.credit;
    release.credit = credit - 1;
    if (credit == 1) stl::Tidy<stl::Node18>(HiddenTree(*release.owner));
    else if (credit == 0) DrawVehicleResources::Destroy(release.owner);
}
void DrawCarRenderService::ReleaseRemaining(void* payload) {
    auto& release = *static_cast<DrawCarRelease*>(payload);
    if (release.credit < 0) return;
    platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
void NFS_THISCALL DrawCarRenderService::Destroy(void* storage) {
    DrawCarRelease release{static_cast<DrawCarRenderService*>(Held(storage))};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseRemaining, &release);
}

__attribute__((noipa, used)) static void* DeleteStorage(
    void* storage, const volatile unsigned char* flags, unsigned size) {
    void* const owner = Held(storage);
    DrawCarRenderService::Destroy(owner);
    // The original scalar fronts test only the original flags byte, after
    // the complete destructor and its callbacks have returned.
    if ((*flags & 1) != 0 && owner)
        memory::FastMemFree(memory::kFastMem, owner, size, nullptr);
    return owner;
}
__attribute__((naked)) void* NFS_THISCALL DrawCarRenderService::DeletePerformance(
    void*, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "pushl $0xc4; leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[remove]; addl $12,%%esp; leave; .cfi_restore %%ebp;"
        ".cfi_def_cfa %%esp,4; ret $4"
        : : [remove] "i"(&DeleteStorage) : "memory");
}
__attribute__((naked)) void* NFS_THISCALL DrawCarRenderService::DeleteRace(
    void*, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "pushl $0xc8; leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[remove]; addl $12,%%esp; leave; .cfi_restore %%ebp;"
        ".cfi_def_cfa %%esp,4; ret $4"
        : : [remove] "i"(&DeleteStorage) : "memory");
}

// Scalar pooled deletion keeps the by-value flags across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL DrawCarRenderService::Delete(void* storage, unsigned flags) {
    DrawCarRenderService::Destroy(storage);
    if ((flags & 1) != 0 && storage != nullptr)
        memory::FastMemFree(memory::kFastMem, storage, 0xbc, nullptr);
    return storage;
}

// Scalar pooled deletion keeps the by-value flags across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL DrawCarRenderService::DeleteExtendedStorage(void* storage, unsigned flags) {
    DrawCarRenderService::Destroy(storage);
    if ((flags & 1) != 0 && storage != nullptr)
        memory::FastMemFree(memory::kFastMem, storage, 0xc4, nullptr);
    return storage;
}

// DrawCar and its derived tables share this low-byte reply.
[[gnu::naked, gnu::noipa]] unsigned char NFS_THISCALL DrawCarByte64FromFace(
    [[maybe_unused]] void* face) {
    asm volatile("sub $8, %ecx; movb 0x64(%ecx), %al; ret");
}

float NFS_THISCALL DrawCarFloat68FromFace(const void* face) {
    return *reinterpret_cast<const float*>(static_cast<const char*>(face) - 8 + 0x68);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006bbae0, nfs::car::DrawCarRenderService::Destroy);
NFS_DIAGNOSTIC_CODE(0x006bbae0, nfs::car::DrawCarRenderService::Destroy);
// Original destructor-only JMP aliases share this exact owner and void reply.
NFS_BIND_CODE(0x006bbc60, nfs::car::DrawCarRenderService::Destroy);
NFS_DIAGNOSTIC_CODE(0x006bbc60, nfs::car::DrawCarRenderService::Destroy);
NFS_BIND_CODE(0x006bbf20, nfs::car::DrawCarRenderService::Destroy);
NFS_DIAGNOSTIC_CODE(0x006bbf20, nfs::car::DrawCarRenderService::Destroy);
NFS_BIND_CODE(0x006bc0f0, nfs::car::DrawCarRenderService::Destroy);
NFS_DIAGNOSTIC_CODE(0x006bc0f0, nfs::car::DrawCarRenderService::Destroy);
NFS_BIND_CODE(0x006bc1b0, nfs::car::DrawCarRenderService::Destroy);
NFS_DIAGNOSTIC_CODE(0x006bc1b0, nfs::car::DrawCarRenderService::Destroy);
NFS_BIND_CODE(0x006bc2c0, nfs::car::DrawCarRenderService::Destroy);
NFS_DIAGNOSTIC_CODE(0x006bc2c0, nfs::car::DrawCarRenderService::Destroy);
NFS_BIND_CODE(0x006bc010, nfs::car::DrawCarRenderService::DeletePerformance);
NFS_DIAGNOSTIC_CODE(0x006bc010, nfs::car::DrawCarRenderService::DeletePerformance);
NFS_BIND_CODE(0x006bc290, nfs::car::DrawCarRenderService::DeleteRace);
NFS_DIAGNOSTIC_CODE(0x006bc290, nfs::car::DrawCarRenderService::DeleteRace);

NFS_BIND_CODE(0x006bbe40, nfs::car::DrawCarRenderService::Delete);
NFS_DIAGNOSTIC_CODE(0x006bbe40, nfs::car::DrawCarRenderService::Delete);

NFS_BIND_CODE(0x006bbef0, nfs::car::DrawCarRenderService::Delete);
NFS_DIAGNOSTIC_CODE(0x006bbef0, nfs::car::DrawCarRenderService::Delete);

NFS_BIND_CODE(0x006bc0c0, nfs::car::DrawCarRenderService::DeleteExtendedStorage);
NFS_DIAGNOSTIC_CODE(0x006bc0c0, nfs::car::DrawCarRenderService::DeleteExtendedStorage);

NFS_BIND_CODE(0x006bc180, nfs::car::DrawCarRenderService::DeleteExtendedStorage);
NFS_DIAGNOSTIC_CODE(0x006bc180, nfs::car::DrawCarRenderService::DeleteExtendedStorage);

NFS_BIND_CODE(0x006bbc00, nfs::car::DrawCarByte64FromFace);
NFS_DIAGNOSTIC_CODE(0x006bbc00, nfs::car::DrawCarByte64FromFace);
NFS_BIND_CODE(0x006bbc10, nfs::car::DrawCarFloat68FromFace);
NFS_DIAGNOSTIC_CODE(0x006bbc10, nfs::car::DrawCarFloat68FromFace);
