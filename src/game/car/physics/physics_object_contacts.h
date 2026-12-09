#pragma once

#include "core/original.h"

namespace nfs::car {

// Contact operations on the PhysicsObject-derived vehicle component. This
// borrowed view does not enlarge the base PhysicsObject or allocate storage.
class PhysicsObjectContacts {
public:
    explicit PhysicsObjectContacts(void* object) : object_(object) {}
    void Sweep(const volatile unsigned& tag);
    void Advance(volatile unsigned& amount);

    static void NFS_THISCALL CollideEntry(void*, void* other, unsigned tag,
                                         float margin, float* geometry);
    static void NFS_THISCALL SweepEntry(void*, unsigned tag);
    static void NFS_THISCALL AdvanceEntry(void*, unsigned amount);

private:
    struct ContactArguments;
    void Collide(volatile ContactArguments&);
    static void CollideIncoming(void*, volatile ContactArguments*);
    static void SweepIncoming(void*, const volatile unsigned*);
    static void AdvanceIncoming(void*, volatile unsigned*);
    void* object_;
};

}  // namespace nfs::car
