#pragma once

#include "core/original.h"

namespace nfs::world {
struct VisibleSectionManager;

// Active records use the first two words for references/the scenery header; while
// free, those same words are the intrusive next/previous links.
struct __attribute__((may_alias)) VisibleSectionUserInfo {
    unsigned references;
    void* sceneryHeader;
    void* entryList;
    void* table;
    unsigned unk_10;
    unsigned unk_14;
    void* eventManager;
};

class VisibleSectionUserInfoPool {
public:
    explicit VisibleSectionUserInfoPool(VisibleSectionManager& owner) : owner_(owner) {}
    VisibleSectionUserInfo* Acquire(int index);
    VisibleSectionUserInfo* Release(int index);

private:
    VisibleSectionUserInfo* volatile& Slot(unsigned index);
    static void ClearRecord(VisibleSectionUserInfo&);
    VisibleSectionManager& owner_;
};

VisibleSectionUserInfo* NFS_THISCALL AcquireVisibleSectionUserInfo(VisibleSectionManager*, int index);
// Also preserves the original held record pointer in EAX, including last use.
VisibleSectionUserInfo* NFS_THISCALL ReleaseVisibleSectionUserInfo(VisibleSectionManager*, int index);
} // namespace nfs::world
