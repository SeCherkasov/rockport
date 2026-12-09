#include "game/memory/pools/slotpool.h"
#include "game/anim/banks/bank.h"

#include "core/opaque.h"
#include "core/hook.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned, unsigned, const char*, unsigned);
}
namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) ChunkHeader {
    unsigned volatile id;
    unsigned volatile size;
};
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
BankLink* Head() { return reinterpret_cast<BankLink*>(NFS_AT(data_0090DB24)); }

__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL DrainAnimationBankRegistry(void* storage) {
    return static_cast<containers::IntrusiveObjectList*>(storage)->Clear();
}

void ReleaseAnimationBankRegistry() { DrainAnimationBankRegistry(Head()); }

int InitializeAnimationBankRegistry() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(Head()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseAnimationBankRegistry);
}
CNFSAnimBank* BankOf(BankLink* link) {
    return link != nullptr ? reinterpret_cast<CNFSAnimBank*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    auto* const table = *reinterpret_cast<unsigned char* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
unsigned PayloadSize(ChunkHeader* header, unsigned data) {
    return header->size - data + reinterpret_cast<unsigned>(header) + 8u;
}
}  // namespace
int AnimationBanks::Load(void* chunk) {
    auto* const header = static_cast<ChunkHeader*>(chunk);
    if (header->id != 0x00e34010u) return 0;
    const unsigned data = (reinterpret_cast<unsigned>(chunk) + 0x17u) & 0xfffffff0u;
    if (static_cast<int>(PayloadSize(header, data)) <= 0) return 1;
    if (Global<unsigned char volatile>(NFS_AT(data_0090D9B4)) == 0) {
        void* const pool = Named<decltype(memory::OpenNamedPool_4662e0)>(&memory::OpenNamedPool_4662e0)(
            0x3c, 0x51, reinterpret_cast<const char*>(NFS_AT(rdata_00893368)), 0);
        Global<void* volatile>(NFS_AT(data_0090D9B0)) = pool;
        Global<unsigned char volatile>(NFS_AT(data_0090D9B4)) = 1;
    }
    void* const pool = Global<void* volatile>(NFS_AT(data_0090D9B0));
    auto* const storage = static_cast<CNFSAnimBank*>(reinterpret_cast<::nfs::memory::SlotPool*>(pool)->Allocate());
    CNFSAnimBank* const bank = storage != nullptr ? storage->Construct(chunk) : nullptr;
    const unsigned length = PayloadSize(header, data);
    reinterpret_cast<CAnimBank*>(bank)->Initialize(data, length);
    BankLink* const link = bank != nullptr ? &bank->bank.links : nullptr;
    BankLink* const tail = Head()->previous;
    tail->next = link;
    Head()->previous = link;
    link->previous = tail;
    link->next = Head();
    return 1;
}
int AnimationBanks::Unload(void* chunk) {
    if (static_cast<ChunkHeader*>(chunk)->id != 0x00e34010u) return 0;
    CNFSAnimBank* bank = BankOf(Head()->next);
    const unsigned sentinel = reinterpret_cast<unsigned>(OpaqueAt(NFS_AT(data_0090DB24))) - 4u;
    while (reinterpret_cast<unsigned>(bank) != sentinel) {
        if (bank->chunk == chunk) {
            bank->bank.Cleanup();
            BankLink* const next = bank->bank.links.next;
            BankLink* const previous = bank->bank.links.previous;
            previous->next = next;
            next->previous = previous;
            Slot<void NFS_THISCALL(void*, unsigned)>(bank, 0)(bank, 1);
            break;
        }
        bank = BankOf(bank->bank.links.next);
    }
    return 1;
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044c030, nfs::anim::DrainAnimationBankRegistry);
NFS_DIAGNOSTIC_CODE(0x0044c030, nfs::anim::DrainAnimationBankRegistry);
NFS_BIND_CODE(0x00884820, nfs::anim::InitializeAnimationBankRegistry);
NFS_DIAGNOSTIC_CODE(0x00884820, nfs::anim::InitializeAnimationBankRegistry);
