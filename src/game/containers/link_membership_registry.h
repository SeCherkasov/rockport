#pragma once

namespace nfs::containers {
// Unique membership of borrowed link identities in the native global word ring.
// The registry owns node insertion/removal; it does not own the linked objects.
class LinkMembershipRegistry final {
public:
    static unsigned Insert(void* subject);
    static unsigned RemoveFirst(void* subject);

private:
    struct Pending { unsigned action; unsigned list; };
    static unsigned PrepareInsert(Pending* pending, volatile unsigned* value,
                                  unsigned savedEsi, unsigned savedEdi,
                                  unsigned savedEbx);
    static unsigned PublishInsertion(unsigned sentinel, unsigned fresh);
    static unsigned PrepareRemoval(Pending* pending, volatile unsigned* value);
};
}  // namespace nfs::containers
