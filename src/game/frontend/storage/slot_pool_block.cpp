#include "game/frontend/storage/slot_pool_block.h"
#include "game/frontend/storage/owning_list.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"


namespace nfs::frontend {
namespace {
typedef unsigned BitmapWord __attribute__((may_alias));
typedef unsigned char BitmapByte __attribute__((may_alias));

volatile BitmapByte& BitCell(FESlotPoolBlock* block, unsigned index) {
    return *reinterpret_cast<volatile BitmapByte*>(
        reinterpret_cast<unsigned>(block) + 0x10u + index);
}

struct Initialization {
    FESlotPoolBlock* block;
    volatile unsigned short* incomingStride;
    volatile bool baseArmed;
};

void InitializeStorage(void* payload) {
    auto& state = *static_cast<Initialization*>(payload);
    auto* const fields = static_cast<volatile FESlotPoolBlock*>(state.block);
    fields->next = reinterpret_cast<FESlotPoolBlock*>(0xabadcafeu);
    fields->previous = reinterpret_cast<FESlotPoolBlock*>(0xabadcafeu);
    const unsigned short stride = *state.incomingStride;
    fields->stride = stride;
    state.baseArmed = true;
    fields->table = NFS_AT(rdata_008A2CA4);
    fields->used = 0;
    fields->storage = nullptr;
    void* const storage = memory::runtime::Allocate(
        static_cast<unsigned>(stride) << 5);
    fields->storage = storage;
    // Native bitmap publication follows the allocation callback.
    *reinterpret_cast<volatile BitmapWord*>(
        reinterpret_cast<unsigned>(state.block) + 0x10u) = 0;
    state.baseArmed = false;
}

void ReleaseBaseCredit(void* payload) {
    auto& state = *static_cast<Initialization*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        FEOwningListNode::RestoreBaseDispatchStorage(state.block);
    }
}
}  // namespace

FESlotPoolBlock* FESlotPoolBlock::InitializeBorrowed(
    volatile unsigned short& stride) {
    Initialization state{this, &stride, false};
    platform::RunWithRuntimeCleanup(InitializeStorage, ReleaseBaseCredit, &state);
    return this;
}

void NFS_THISCALL FESlotPoolBlock::Destroy(FESlotPoolBlock* self) {
    auto* const fields = static_cast<volatile FESlotPoolBlock*>(self);
    void* const storage = fields->storage;
    fields->table = NFS_AT(rdata_008A2CA4);
    memory::runtime::Release(storage);
    FEOwningListNode::RestoreBaseDispatchStorage(self);
}

unsigned FESlotPoolBlock::FindFreeBit() {
    unsigned byte = 0;
    while (BitCell(this, byte) == 0xffu) {
        ++byte;
    }
    unsigned bit = byte << 3;
    while ((BitCell(this, bit >> 3) & (1u << (bit & 7u))) != 0) {
        ++bit;
    }
    return bit;
}

void* NFS_THISCALL FESlotPoolBlock::Allocate(FESlotPoolBlock* self) {
    auto* const fields = static_cast<volatile FESlotPoolBlock*>(self);
    const unsigned short used = fields->used;
    if (used == 32u) {
        return nullptr;
    }
    const unsigned bit = self->FindFreeBit();
    fields->used = static_cast<unsigned short>(used + 1u);
    volatile BitmapByte& byte = BitCell(self, bit >> 3);
    byte = static_cast<unsigned char>(byte | (1u << (bit & 7u)));
    const unsigned stride = fields->stride;
    const unsigned base = reinterpret_cast<unsigned>(fields->storage);
    return reinterpret_cast<void*>(base + stride * bit);
}

void NFS_THISCALL FESlotPoolBlock::Release(FESlotPoolBlock* self, void* slot) {
    auto* const fields = static_cast<volatile FESlotPoolBlock*>(self);
    const unsigned offset = reinterpret_cast<unsigned>(slot) -
                            reinterpret_cast<unsigned>(fields->storage);
    unsigned bit = offset / fields->stride;
    // Native DIV must complete before the count store, including its fault path.
    asm volatile("" : "+r"(bit) : : "memory");
    fields->used = static_cast<unsigned short>(fields->used - 1u);
    volatile BitmapByte& byte = BitCell(self, bit >> 3);
    byte = static_cast<unsigned char>(
        byte & ~static_cast<unsigned char>(1u << (bit & 7u)));
}
}  // namespace nfs::frontend
