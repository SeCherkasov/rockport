#include "game/world/legacy/visiblesectionmanager.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/world/scenery/visible_section_user_info.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

containers::RingLinks* WaitingEventManagerRecords() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_009AA4D8));
}

containers::RingLinks* ReadyEventManagerRecords() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_009AA48C));
}

__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL ReleaseEventManagerRecords(void* storage) {
    return static_cast<containers::RingLinks*>(storage)->ClearRuntimeNodes();
}

void ReleaseWaitingEventManagerRecords() { ReleaseEventManagerRecords(WaitingEventManagerRecords()); }
void ReleaseReadyEventManagerRecords() { ReleaseEventManagerRecords(ReadyEventManagerRecords()); }

int InitializeWaitingEventManagerRecords() {
    containers::RingLinks::InitializeSentinel(WaitingEventManagerRecords());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseWaitingEventManagerRecords);
}

int InitializeReadyEventManagerRecords() {
    containers::RingLinks::InitializeSentinel(ReadyEventManagerRecords());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseReadyEventManagerRecords);
}

// The chunk borrows each aligned record from its caller's payload. This state
// carries only the held scan end and the most recently selected record; it
// does not describe an allocation or a complete event-manager object.
class EventManagerChunkLoad {
public:
    explicit EventManagerChunkLoad(void* chunk)
        : section_(static_cast<unsigned char*>(chunk) + 0x8),
          end_(section_ + static_cast<unsigned>(At<int>(chunk, 0x4))) {}

    bool ReadSections() {
        while (section_ != end_) {
            const unsigned tag = At<unsigned>(section_, 0x0);
            if (tag == 0x36001u) {
                record_ = reinterpret_cast<unsigned char*>(
                    reinterpret_cast<unsigned>(section_ + 0x17) & ~0xfu);
                if (At<int>(record_, 0x8) != 2) {
                    return false;
                }
                auto* const holder = AcquireVisibleSectionUserInfo(
                    &::nfs::world::VisibleSectionManager::Shared(),
                    At<int>(record_, 0xc));
                reinterpret_cast<volatile VisibleSectionUserInfo*>(holder)->eventManager = record_;
            } else if (tag == 0x36002u) {
                if (record_ != nullptr) {
                    unsigned char* const block = reinterpret_cast<unsigned char*>(
                        reinterpret_cast<unsigned>(section_ + 0x17) & ~0xfu);
                    ::nfs::StoreWord<unsigned char*>(record_, 0x18, block);
                    At<unsigned char*>(block, 0x0) = block + 0x10;
                    if (At<volatile int>(record_, 0x14) == 0) {
                        (void)At<void* volatile>(record_, 0x18);
                    }
                }
            } else if (tag == 0x36003u) {
                if (record_ != nullptr) {
                    ::nfs::StoreWord<unsigned>(record_, 0x1c,
                        reinterpret_cast<unsigned>(section_ + 0x17) & ~0xfu);
                }
            }
            section_ += static_cast<unsigned>(At<int>(section_, 0x4)) + 0x8u;
        }
        return true;
    }

    void PublishRecord() {
        // A missing 36001 record remains unchecked, as in 0x0072B130.
        At<int>(record_, 0x14) = 1;
        if (At<void*>(record_, 0x10) != nullptr &&
            At<void*>(record_, 0x18) != nullptr &&
            At<void*>(record_, 0x1c) != nullptr) {
            auto* const head = ReadyEventManagerRecords();
            void* const tail = head->previous;
            At<void*>(tail, 0x0) = record_;
            head->previous = record_;
            At<void*>(record_, 0x4) = tail;
            At<void*>(record_, 0x0) = head;
            return;
        }
        auto* const head = WaitingEventManagerRecords();
        void* const tail = head->previous;
        At<void*>(tail, 0x0) = record_;
        head->previous = record_;
        At<void*>(record_, 0x0) = head;
        At<void*>(record_, 0x4) = tail;
    }

private:
    unsigned char* section_;
    unsigned char* const end_;
    unsigned char* record_ = nullptr;
};

}  // namespace

// 0x0072B130: cdecl1, full int 0/1, plain RET. A non-kind-2 record is a
// successful early exit, before the final ready/waiting publication.
int VisibleSectionManager::LoadEventManagerChunk(void* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x80036000u) {
        return 0;
    }
    EventManagerChunkLoad operation(chunk);
    if (operation.ReadSections()) {
        operation.PublishRecord();
    }
    return 1;
}

// 0x0072B220: cdecl1, full int 0/1, plain RET. The original examines only
// the first child and retains its endless-loop policy for a different tag.
int VisibleSectionManager::UnloadEventManagerChunk(unsigned* chunk) {
    if (chunk[0] != 0x80036000u) {
        return 0;
    }
    unsigned char* const child = reinterpret_cast<unsigned char*>(chunk + 2);
    if (child != child + chunk[1]) {
        if (At<unsigned>(child, 0x0u) != 0x36001u) {
            for (;;) {
                __asm__ volatile("");
            }
        }
        unsigned char* const record = reinterpret_cast<unsigned char*>(
            (reinterpret_cast<unsigned>(child) + 0x17u) & ~0xfu);
        if (At<int>(record, 0x8u) == 2) {
            void* const next = At<void*>(record, 0x0u);
            void* const prev = At<void*>(record, 0x4u);
            At<void*>(prev, 0x0u) = next;
            At<void*>(next, 0x4u) = prev;
        }
        unsigned** const table = ::nfs::OpaqueAt<unsigned*>(::nfs::world::VisibleSectionManager::Shared().SectionSlotAddress());
        At<unsigned>(table[At<unsigned>(record, 0xcu)], 0x18u) = 0;
        const unsigned index = At<unsigned>(record, 0xcu);
        unsigned* const slot = table[index];
        if (slot != nullptr && --slot[0] == 0) {
            auto& sections = Shared();
            --sections.field_2c20;
            unsigned* const tail = static_cast<unsigned*>(sections.field_6428);
            tail[0] = reinterpret_cast<unsigned>(slot);
            sections.field_6428 = slot;
            slot[1] = reinterpret_cast<unsigned>(tail);
            slot[0] = reinterpret_cast<unsigned>(&sections.field_6424);
            table[index] = nullptr;
        }
    }
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072b130, nfs::world::VisibleSectionManager::LoadEventManagerChunk);
NFS_DIAGNOSTIC_CODE(0x0072b130, nfs::world::VisibleSectionManager::LoadEventManagerChunk);
NFS_BIND_CODE(0x0072b220, nfs::world::VisibleSectionManager::UnloadEventManagerChunk);
NFS_DIAGNOSTIC_CODE(0x0072b220, nfs::world::VisibleSectionManager::UnloadEventManagerChunk);
NFS_BIND_CODE(0x0072e520, nfs::world::ReleaseEventManagerRecords);
NFS_DIAGNOSTIC_CODE(0x0072e520, nfs::world::ReleaseEventManagerRecords);
NFS_BIND_CODE(0x0088b310, nfs::world::InitializeWaitingEventManagerRecords);
NFS_DIAGNOSTIC_CODE(0x0088b310, nfs::world::InitializeWaitingEventManagerRecords);
NFS_BIND_CODE(0x0088b330, nfs::world::InitializeReadyEventManagerRecords);
NFS_DIAGNOSTIC_CODE(0x0088b330, nfs::world::InitializeReadyEventManagerRecords);
