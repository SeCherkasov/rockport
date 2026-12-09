#include "game/runtime/exit_registry.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/hook.h"
#include "game/array/destroy.h"
#include "game/array/element_lifetime.h"
#include "game/audio/voices/stitch_playback_detail.h"
#include "platform/runtime_cleanup.h"

#include <cstddef>

namespace nfs::memory { void HeapFree(void*); void* OpenNamedPool_4662e0(unsigned, unsigned, const char*, unsigned); }
namespace nfs::audio {
using namespace playbackdetail;
namespace {
struct LifecycleCredit { StitchPlayback* self; volatile int state; void* firstPool; };
void RestoreBase(void* payload) { static_cast<StitchPlayback*>(payload)->vtable = BaseTable(); }
void DestroyRings(void* payload) {
    auto* self = static_cast<StitchPlayback*>(payload);
    array::DestroyElements(
        self->stitches, 8, 3, &containers::RingLinks::ClearPooledStorage);
}
void CleanupLifecycle(void* payload) {
    auto& credit = *static_cast<LifecycleCredit*>(payload);
    if (credit.state == 1)
        platform::RunWithRuntimeCleanup(DestroyRings, RestoreBase, credit.self);
    else if (credit.state == 0) RestoreBase(credit.self);
}

void NFS_THISCALL InitializeRing(void* storage) {
    auto* const ring = static_cast<volatile containers::RingLinks*>(storage);
    ring->next = storage;
    ring->previous = storage;
}

void ConstructRings(StitchPlayback* self, volatile int* state) {
    const unsigned table = OwnTable();
    *state = 0;
    self->vtable = table;
    array::ConstructElements(self->stitches, sizeof(self->stitches[0]), 3,
        InitializeRing, &containers::RingLinks::ClearPooledStorage);
}

// Native4CAA58..AAAD retains the first four pool arguments through the
// second call. Both globals are reloaded between their two flag updates.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ConstructPools(volatile int* state) {
    struct PoolArguments {
        volatile int* state;
        unsigned flags;
        unsigned firstName;
        unsigned secondName;
        unsigned firstPool;
        unsigned secondPool;
    };
    const PoolArguments args{state, NFS_AT(data_008EE558),
        NFS_AT(rdata_00897718), NFS_AT(rdata_00897708),
        NFS_AT(bss_009120C4), NFS_AT(bss_009120C8)};
    // Use a callee-saved base across both calls while ESP moves.
    asm volatile(
      "mov %c[flags](%[base]),%%eax\n\tpush (%%eax)\n\tpush %c[firstName](%[base])\n\tpush $129\n\tpush $28\n\t"
      "mov %c[state](%[base]),%%eax\n\tmovl $1,(%%eax)\n\tcall %P[create]\n\t"
      "mov %c[firstPool](%[base]),%%edx\n\tmov %%eax,(%%edx)\n\torl $1,20(%%eax)\n\t"
      "mov (%%edx),%%eax\n\torl $4,20(%%eax)\n\t"
      "mov %c[flags](%[base]),%%eax\n\tpush (%%eax)\n\tpush %c[secondName](%[base])\n\tpush $45\n\tpush $108\n\t"
      "call %P[create]\n\tmov %c[secondPool](%[base]),%%edx\n\tmov %%eax,(%%edx)\n\torl $1,20(%%eax)\n\t"
      "mov (%%edx),%%eax\n\tmov 20(%%eax),%%ecx\n\tadd $32,%%esp\n\tor $4,%%ecx\n\tmov %%ecx,20(%%eax)"
      : : [base] "S"(&args),
          [state] "i"(offsetof(PoolArguments, state)),
          [flags] "i"(offsetof(PoolArguments, flags)),
          [firstName] "i"(offsetof(PoolArguments, firstName)),
          [secondName] "i"(offsetof(PoolArguments, secondName)),
          [firstPool] "i"(offsetof(PoolArguments, firstPool)),
          [secondPool] "i"(offsetof(PoolArguments, secondPool)),
          [create] "i"(&memory::OpenNamedPool_4662e0)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void ConstructBody(void* payload) {
    auto& credit = *static_cast<LifecycleCredit*>(payload);
    ConstructRings(credit.self, &credit.state);
    ConstructPools(&credit.state);
    credit.state = -1;
}

void DestroyRingsWithCredit(StitchPlayback* self, volatile int* state) {
    *state = 0;
    array::DestroyElements(
        self->stitches, 8, 3, &containers::RingLinks::ClearPooledStorage);
}
void DestroyBody(void* payload) {
    auto& credit = *static_cast<LifecycleCredit*>(payload);
    void* pool = credit.firstPool;
    if (pool != nullptr) ::nfs::memory::SlotPoolManager::DestroyCurrent(pool);
    pool = Global<void* volatile>(NFS_AT(bss_009120C8));
    if (pool != nullptr) ::nfs::memory::SlotPoolManager::DestroyCurrent(pool);
    DestroyRingsWithCredit(credit.self, &credit.state);
    RestoreBase(credit.self);
    credit.state = -1;
}
}
StitchPlayback* StitchPlayback::Construct() {
    LifecycleCredit credit{this, -1, nullptr};
    platform::RunWithRuntimeCleanup(ConstructBody, CleanupLifecycle, &credit);
    return this;
}
void StitchPlayback::Destroy() {
    vtable = OwnTable();
    void* const firstPool = Global<void* volatile>(NFS_AT(bss_009120C4));
    LifecycleCredit credit{this, 1, firstPool};
    platform::RunWithRuntimeCleanup(DestroyBody, CleanupLifecycle, &credit);
}
StitchPlayback* StitchPlayback::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1) != 0) {
        auto* storage = this;
        asm volatile("" : "+r"(storage) : : "memory");
        if (storage != nullptr) memory::HeapFree(storage);
    }
    return this;
}
}

namespace nfs::audio {

// 0x004C64E0 returns the original receiver when called as an entry.
void* NFS_THISCALL ConstructStitchPlaybackBank(void* storage) {
    auto* const bank = static_cast<playbackdetail::PlaybackBank*>(storage);
    bank->entries = nullptr;
    bank->bytes = 0;
    bank->count = 0;
    bank->vtable = NFS_AT(rdata_00897588, 0x44);
    return storage;
}

namespace {
void NFS_THISCALL InitializeStitchPlaybackBank(void* storage) {
    ConstructStitchPlaybackBank(storage);
}

void DestroyStitchPlaybackBanks() {
    ::nfs::array::DestroyElements(
        playbackdetail::Bank(0), sizeof(playbackdetail::PlaybackBank), 3,
        ::nfs::array::Destroy<::nfs::array::Vtables_4c6540>);
}
}  // namespace

// Native startup slot 0x008856E0 constructs the array before registering cleanup.
int InitializeStitchPlaybackBanks() {
    ::nfs::array::ConstructElements(
        playbackdetail::Bank(0), sizeof(playbackdetail::PlaybackBank), 3,
        InitializeStitchPlaybackBank, ::nfs::array::Destroy<::nfs::array::Vtables_4c6540>);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyStitchPlaybackBanks);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008856e0, nfs::audio::InitializeStitchPlaybackBanks);
NFS_DIAGNOSTIC_CODE(0x008856e0, nfs::audio::InitializeStitchPlaybackBanks);
NFS_BIND_CODE(0x004c64e0, nfs::audio::ConstructStitchPlaybackBank);
NFS_DIAGNOSTIC_CODE(0x004c64e0, nfs::audio::ConstructStitchPlaybackBank);
