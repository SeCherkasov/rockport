#include "game/message/events/arena_storage.h"
#include "game/message/original_data/owned_record_names.h"
#include "game/sim/interface_index_storage.h"
#include "game/message/events/pursuit_breaker.h"

#include "core/hook.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Pointer(unsigned bits) { return reinterpret_cast<void*>(bits); }
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = Read<void*>(object);
    return Read<Fn*>(table, offset);
}
using GetObject = void* NFS_THISCALL(void*);
using SetByte = void NFS_THISCALL(void*, unsigned char);
using GetSpeed = long double NFS_THISCALL(void*);
using SetSpeed = void NFS_THISCALL(void*, float);

struct __attribute__((may_alias)) SoundMode {
    unsigned char unknown_00[0x70];
    unsigned current;
    unsigned previous;
};
static_assert(offsetof(SoundMode, current) == 0x70);
static_assert(offsetof(SoundMode, previous) == 0x74);

void ApplySoundMode(unsigned char on) {
    auto* const sound = static_cast<volatile SoundMode*>(
        Read<void*>(Pointer(NFS_AT(bss_00911FA8))));
    auto& saved = *reinterpret_cast<volatile Word*>(NFS_AT(data_008F7DCC));
    const unsigned current = sound->current;
    if (on != 0) {
        saved = current;
        sound->previous = current;
        sound->current = 10;
    } else {
        sound->previous = current;
        const unsigned restore = saved;
        sound->current = restore;
    }
}

void ApplyPlayerSpeed(void* simulable, void* face, unsigned char on) {
    if (on == 0) {
        Slot<SetSpeed>(face, 4)(face, 0.0f);
        return;
    }
    void* const body = Slot<GetObject>(simulable, 0x54)(simulable);
    void* const bodyTable = Read<void*>(body);
    // 641756 holds the destination base before the speed callback; slot4
    // remains a late read through that base, after the one float32 store.
    void* const faceTable = Read<void*>(face);
    GetSpeed* const getSpeed = Read<GetSpeed*>(bodyTable, 0x18);
    const long double speed = getSpeed(body);
    float scaled;
    asm volatile("fmuls (%[factor])\n\tfstps %[scaled]"
        : [scaled] "=m"(scaled)
        : "t"(speed), [factor] "r"(Pointer(NFS_AT(data_00901AEC)))
        : "memory", "st");
    SetSpeed* const setSpeed = Read<SetSpeed*>(faceTable, 4);
    setSpeed(face, scaled);
}

void UpdateFirstPlayer(unsigned char on) {
    const unsigned count = Read<Word>(Pointer(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)));
    if (count == 0) return;
    void* const first = Read<void*>(Pointer(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)));
    void* const player = Read<void*>(first);
    if (player == nullptr) return;
    void* const hud = Slot<GetObject>(player, 0x20)(player);
    if (hud != nullptr) Slot<SetByte>(hud, 0x10)(hud, on == 0 ? 1 : 0);
    void* const simulable = Slot<GetObject>(player, 4)(player);
    if (simulable == nullptr) return;
    void* const registry = Read<void*>(simulable, 4);
    void* const face = ::nfs::stl::SortedFindValue8(registry, CodeAddress(0x004039e0u));
    if (face != nullptr) ApplyPlayerSpeed(simulable, face, on);
}

struct Construction {
    EPursuitBreaker* self;
    unsigned char on;
    unsigned char previous;
    volatile bool completed = false;
};
void ApplyConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const self = static_cast<volatile EPursuitBreaker*>(construction.self);
    self->event.vtable = NFS_AT(pursuitBreakerEventBaseTable);
    if (construction.on != construction.previous) {
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_00920E34)) = construction.on;
        ApplySoundMode(construction.on);
        UpdateFirstPlayer(construction.on);
    }
    construction.completed = true;
}
void RollbackConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    // Own info8DCA54/state0 action879830 restores only the event base.
    if (!construction.completed) EPursuitBreaker::Release(construction.self);
}

struct Factory {
    EPursuitBreaker* storage;
    const unsigned* argument;
    volatile bool completed = false;
};
void ConstructFromRecord(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    if (factory.storage != nullptr) {
        const unsigned on = Read<Word>(factory.argument, 4);
        EPursuitBreaker::Construct(factory.storage, on);
    }
    factory.completed = true;
}
void RetireFailedFactory(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    // Own info8DCA78/state0 action879850 calls accepted arena accounting.
    // Its extra pending12 word is not a formal Account argument.
    if (!factory.completed) EventArena::Account(factory.storage);
}
} // namespace

EPursuitBreaker* NFS_THISCALL EPursuitBreaker::Construct(EPursuitBreaker* self, unsigned on) {
    auto* const fields = static_cast<volatile EPursuitBreaker*>(self);
    fields->event.bytes = 16;
    fields->on = on;
    const unsigned char previous = Read<unsigned char>(Pointer(NFS_AT(bss_00920E34)));
    Construction construction{self, static_cast<unsigned char>(on != 0), previous};
    platform::RunWithRuntimeCleanup(ApplyConstruction, RollbackConstruction, &construction);
    return self;
}
void NFS_THISCALL EPursuitBreaker::Release(EPursuitBreaker* self) {
    self->event.ResetBase();
}
EPursuitBreaker* NFS_THISCALL EPursuitBreaker::Delete(EPursuitBreaker* self, unsigned flags) {
    Release(self);
    if ((flags & 1) != 0) {
        auto& retired = *reinterpret_cast<volatile Word*>(::nfs::message::EventArenaRetirementAddress());
        const unsigned previous = retired;
        const unsigned bytes = Read<Word>(self, 4);
        retired = previous + bytes;
    }
    return self;
}
void EPursuitBreaker::Make(const unsigned* argument) {
    auto* const storage = static_cast<EPursuitBreaker*>(EventArena::Allocate(16));
    Factory factory{storage, argument};
    platform::RunWithRuntimeCleanup(ConstructFromRecord, RetireFailedFactory, &factory);
}
unsigned EPursuitBreaker::Name() { return NFS_AT(rdata_008A7220); }
} // namespace nfs::message

NFS_BIND_CODE(0x00641670, nfs::message::EPursuitBreaker::Construct);
NFS_DIAGNOSTIC_CODE(0x00641670, nfs::message::EPursuitBreaker::Construct);
NFS_BIND_CODE(0x00623f40, nfs::message::EPursuitBreaker::Release);
NFS_DIAGNOSTIC_CODE(0x00623f40, nfs::message::EPursuitBreaker::Release);
NFS_BIND_CODE(0x00641790, nfs::message::EPursuitBreaker::Delete);
NFS_DIAGNOSTIC_CODE(0x00641790, nfs::message::EPursuitBreaker::Delete);
NFS_BIND_CODE(0x006417c0, nfs::message::EPursuitBreaker::Make);
NFS_DIAGNOSTIC_CODE(0x006417c0, nfs::message::EPursuitBreaker::Make);
NFS_BIND_CODE(0x00623f50, nfs::message::EPursuitBreaker::Name);
NFS_DIAGNOSTIC_CODE(0x00623f50, nfs::message::EPursuitBreaker::Name);
