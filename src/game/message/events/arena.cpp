#include "game/message/events/arena.h"
#include "game/message/events/arena_storage.h"
#include <atomic>
#include "game/string/string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void* HeapAlloc(unsigned bytes, unsigned flags);
void HeapFree(void* block);
}

namespace nfs::message {
namespace {
struct __attribute__((may_alias)) EventSize {
    unsigned unk_00;
    unsigned volatile bytes;
};

volatile unsigned& ArenaWord(unsigned address) {
    typedef unsigned AliasedWord __attribute__((may_alias));
    return *reinterpret_cast<volatile AliasedWord*>(address);
}
}

void* EventArena::Initialize() {
    void* const block = memory::HeapAlloc(0x40000u, 0u);
    const unsigned address = reinterpret_cast<unsigned>(block);
    static_cast<volatile EventArenaWord&>(FrameEventArena().allocationBase) = address;
    static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor) = address;
    static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor) = address;
    static_cast<volatile EventArenaWord&>(FrameEventArena().unk_0C) = 0u;
    return block;
}

void* EventArena::Rewind() {
    const unsigned base = static_cast<volatile EventArenaWord&>(FrameEventArena().allocationBase);
    static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor) = base;
    static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor) = base;
    static_cast<volatile EventArenaWord&>(FrameEventArena().unk_0C) = 0u;
    return reinterpret_cast<void*>(base);
}

unsigned EventArena::HasPending() {
    const unsigned retired = static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor);
    // 6273D0 observes retired before cursor; retain that snapshot order.
    std::atomic_signal_fence(std::memory_order_seq_cst);
    const unsigned cursor = static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor);
    return retired < cursor ? 1u : 0u;
}

unsigned EventArena::Drain() {
    using Dispose = void NFS_THISCALL(void*, unsigned);
    auto cursor = static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor);
    bool pending = cursor < static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor);
    while (pending) {
        static_cast<volatile EventArenaWord&>(FrameEventArena().disposingEvent) = cursor;
        if (cursor != 0) {
            auto* const event = reinterpret_cast<void*>(cursor);
            const unsigned table = ArenaWord(cursor);
            auto* const dispose = *reinterpret_cast<Dispose* volatile*>(table);
            dispose(event, 1u);
            // The deleting callback advances the retired cursor.
            cursor = static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor);
        }
        pending = cursor < static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor);
        static_cast<volatile EventArenaWord&>(FrameEventArena().disposingEvent) = 0u;
    }
    const unsigned base = static_cast<volatile EventArenaWord&>(FrameEventArena().allocationBase);
    static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor) = base;
    static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor) = base;
    return base;
}

void* EventArena::Allocate(unsigned bytes) {
    unsigned& next = *Opaque(&FrameEventArena().allocationCursor);
    const unsigned block = next;
    next = block + ((bytes + 15u) & ~15u);
    return reinterpret_cast<void*>(block);
}
unsigned char* EventArena::ReserveRecord(unsigned charge) {
    auto& cursor = static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor);
    const unsigned record = cursor;
    cursor = record + charge;
    return reinterpret_cast<unsigned char*>(record);
}
void* EventArena::Account(void* event) {
    *Opaque(&FrameEventArena().retirementCursor) +=
        static_cast<QueuedEvent*>(event)->bytes;
    return event;
}
void EventArena::Retire(const QueuedEvent& event) {
    RetireCharge(event.bytes);
}

void EventArena::RetireCharge(const unsigned& bytes) {
    auto& cursor = static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor);
    // Deleting callbacks observe the cursor before the charge at event+4.
    const unsigned retired = cursor;
    const unsigned charge = static_cast<const volatile unsigned&>(bytes);
    cursor = retired + charge;
}
__attribute__((naked, noipa))
void NFS_THISCALL QueuedEvent::ResetBaseStorage(void*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_008A66F8)) : "memory");
}

void QueuedEvent::ResetBase() {
    vtable = NFS_AT(rdata_008A66F8);
}

char* EventArena::CopyTextBorrowed(void* const volatile& event, const char* text) {
    if (text == nullptr) return nullptr;
    char* const destination = reinterpret_cast<char*>(static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor));
    const unsigned bytes = str::Length(text) + 1u;
    CopyBlock(destination, text, bytes);
    // 629AC1 reads the original event cell only after both copy runs.
    auto* const owner = static_cast<EventSize*>(event);
    const unsigned previousSize = owner->bytes;
    const unsigned rounded = (bytes + 15u) & ~15u;
    owner->bytes = previousSize + rounded;
    // The event size can alias the cursor; reload after publishing the size.
    const unsigned cursor = static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor);
    static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor) = cursor + rounded;
    return destination;
}

char* EventArena::CopyText(void* event, const char* text) {
    return CopyTextBorrowed(event, text);
}

unsigned EventArena::Release() {
    memory::HeapFree(reinterpret_cast<void*>(static_cast<volatile EventArenaWord&>(FrameEventArena().allocationBase)));
    static_cast<volatile EventArenaWord&>(FrameEventArena().allocationBase) = 0u;
    static_cast<volatile EventArenaWord&>(FrameEventArena().allocationCursor) = 0u;
    static_cast<volatile EventArenaWord&>(FrameEventArena().retirementCursor) = 0u;
    return 0u;
}

struct EventArenaEntries {
    static char* Copy(void* event, const char* text) {
        return EventArena::CopyTextBorrowed(event, text);
    }
};
}  // namespace nfs::message

namespace nfs::memory {
void* BumpAllocate(unsigned bytes) { return message::EventArena::Allocate(bytes); }
void* AccountForBlock(void* event) { return message::EventArena::Account(event); }
}
NFS_BIND_CODE(0x00627400, nfs::memory::BumpAllocate);
NFS_DIAGNOSTIC_CODE(0x00627400, nfs::memory::BumpAllocate);
NFS_BIND_CODE(0x00627420, nfs::memory::AccountForBlock);
NFS_DIAGNOSTIC_CODE(0x00627420, nfs::memory::AccountForBlock);
NFS_BIND_CODE(0x00629a90, nfs::message::EventArenaEntries::Copy);
NFS_DIAGNOSTIC_CODE(0x00629a90, nfs::message::EventArenaEntries::Copy);
NFS_BIND_CODE(0x00627340, nfs::message::EventArena::Release);
NFS_DIAGNOSTIC_CODE(0x00627340, nfs::message::EventArena::Release);
NFS_BIND_CODE(0x00633ec0, nfs::message::EventArena::Initialize);
NFS_DIAGNOSTIC_CODE(0x00633ec0, nfs::message::EventArena::Initialize);
NFS_BIND_CODE(0x00627360, nfs::message::EventArena::Rewind);
NFS_DIAGNOSTIC_CODE(0x00627360, nfs::message::EventArena::Rewind);
NFS_BIND_CODE(0x006273d0, nfs::message::EventArena::HasPending);
NFS_DIAGNOSTIC_CODE(0x006273d0, nfs::message::EventArena::HasPending);
NFS_BIND_CODE(0x00633ef0, nfs::message::EventArena::Drain);
NFS_DIAGNOSTIC_CODE(0x00633ef0, nfs::message::EventArena::Drain);
NFS_BIND_CODE(0x0061fef0, nfs::message::QueuedEvent::ResetBaseStorage);
NFS_DIAGNOSTIC_CODE(0x0061fef0, nfs::message::QueuedEvent::ResetBaseStorage);
