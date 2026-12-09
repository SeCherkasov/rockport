#include "game/render/geometry/buffer_allocation.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/archives/stream_request_slots.h"

namespace nfs::render {
namespace {
unsigned CompanionAddress(const void* companion) {
    typedef unsigned Word __attribute__((may_alias));
    return *reinterpret_cast<const volatile Word*>(
        static_cast<const unsigned char*>(companion) + 0x3c);
}
void StoreAddress(unsigned* output, unsigned index, unsigned address) {
    typedef unsigned Word __attribute__((may_alias));
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(output) +
                                     (index << 2)) = address;
}
}

void BufferAllocation::Initialize() {
    ::nfs::FillWords(this, 0, 0x11);
    unk_14 = 1;
}

bool BufferAllocation::IsWithin(unsigned start, unsigned bytes) const {
    const unsigned first = bufferAddress;
    if (first != 0 && (first < start || first > start + bytes)) return false;
    const void* const second = companion;
    if (second == nullptr) return true;
    const unsigned address = CompanionAddress(second);
    return address >= start && address <= start + bytes;
}

int BufferAllocation::AppendAddresses(unsigned* output, int index) const {
    unsigned next = static_cast<unsigned>(index);
    const unsigned first = bufferAddress;
    if (first != 0) {
        StoreAddress(output, next, first);
        ++next;
    }
    // Output may overlap this record: read companion only after the first store.
    const void* const second = companion;
    if (second != nullptr) {
        StoreAddress(output, next, CompanionAddress(second));
        ++next;
    }
    return static_cast<int>(next);
}

unsigned BufferAllocation::AlignSize(unsigned bytes) const {
    const unsigned mask = alignment - 1;
    return (bytes + mask) & ~mask;
}

::nfs::file::StreamingRequestSlot* BufferAllocation::ReserveSlot() {
    auto* cursor = Opaque(&::nfs::file::StreamingRequestSlots()[0]);
    for (unsigned remaining = ::nfs::file::kStreamingRequestSlotCount;
         remaining != 0; --remaining, ++cursor) {
        volatile auto& slot = *cursor;
        if (slot.busy == 0) {
            slot.owner = this;
            slot.busy = 1;
            return cursor;
        }
    }
    return nullptr;
}

// Preserve the binary thiscall/AL or EAX and callee-cleanup contracts.
void NFS_THISCALL Construct_4fb3c0(void* self) {
    static_cast<BufferAllocation*>(self)->Initialize();
}
bool NFS_THISCALL Test_4fb3e0(void* self, unsigned start, unsigned bytes) {
    return static_cast<BufferAllocation*>(self)->IsWithin(start, bytes);
}
int NFS_THISCALL Gather_4fb420(void* self, unsigned* output, int index) {
    return static_cast<BufferAllocation*>(self)->AppendAddresses(output, index);
}
unsigned NFS_THISCALL AlignUp_4fb4a0(void* self, unsigned bytes) {
    return static_cast<BufferAllocation*>(self)->AlignSize(bytes);
}
void* NFS_THISCALL ClaimSlot_4fb4b0(void* self) {
    return static_cast<BufferAllocation*>(self)->ReserveSlot();
}
}  // namespace nfs::render
NFS_BIND_CODE(0x004fb3c0, nfs::render::Construct_4fb3c0);
NFS_DIAGNOSTIC_CODE(0x004fb3c0, nfs::render::Construct_4fb3c0);
NFS_BIND_CODE(0x004fb3e0, nfs::render::Test_4fb3e0);
NFS_DIAGNOSTIC_CODE(0x004fb3e0, nfs::render::Test_4fb3e0);
NFS_BIND_CODE(0x004fb420, nfs::render::Gather_4fb420);
NFS_DIAGNOSTIC_CODE(0x004fb420, nfs::render::Gather_4fb420);
NFS_BIND_CODE(0x004fb4a0, nfs::render::AlignUp_4fb4a0);
NFS_DIAGNOSTIC_CODE(0x004fb4a0, nfs::render::AlignUp_4fb4a0);
NFS_BIND_CODE(0x004fb4b0, nfs::render::ClaimSlot_4fb4b0);
NFS_DIAGNOSTIC_CODE(0x004fb4b0, nfs::render::ClaimSlot_4fb4b0);
