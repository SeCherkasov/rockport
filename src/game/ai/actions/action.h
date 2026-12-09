#pragma once

#include "game/sim/object.h"

namespace nfs::ai {
struct ActionLifecycleEntries;

// Only the registry word of the borrowed owner is observed by this base.
struct __attribute__((may_alias)) ActionOwner {
    unsigned unknown00;
    void* volatile registry;
};

struct __attribute__((may_alias)) AIAction {
    union {
        sim::SimObject object;
        struct {
            unsigned volatile field_0;
            unsigned char pad_4[4];
            unsigned volatile field_8;
            unsigned char pad_c[0x20];
        };
    };
    unsigned unknown2c;
    union { ActionOwner* volatile owner; void* volatile field_30; };
    unsigned unknown34;
    union { unsigned volatile unknown38; unsigned volatile field_38; };
    union { void* volatile primaryInterface; void* volatile field_3c; };
    union { void* volatile secondaryInterface; void* volatile field_40; };
    union { unsigned volatile priority; unsigned volatile field_44; };

    static AIAction* Initialize(void* storage, const unsigned* ownerRecord,
                                unsigned priority);
    void Destroy();
    // Thiscall destructor returns the complete base destruction result.
    static void* NFS_THISCALL DestroyEntry(AIAction* self);
    template <unsigned Identity>
    static AIAction* NFS_THISCALL DeleteStorage(AIAction* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer));
    template <unsigned Identity>
    static AIAction* NFS_THISCALL DeleteTaskInterface(sim::RegisteredInterface*, unsigned)
        __attribute__((naked, noipa));

private:
    friend struct ActionLifecycleEntries;
    AIAction* InitializeArguments(const unsigned* const& ownerRecord,
                                  const unsigned& priority);
};
static_assert(sizeof(AIAction) == 0x48);
static_assert(offsetof(AIAction, object) == 0);
static_assert(offsetof(AIAction, field_0) == 0);
static_assert(offsetof(AIAction, field_8) == 8);
static_assert(offsetof(AIAction, unknown2c) == 0x2c);
static_assert(offsetof(AIAction, owner) == 0x30);
static_assert(offsetof(AIAction, field_30) == 0x30);
static_assert(offsetof(AIAction, unknown34) == 0x34);
static_assert(offsetof(AIAction, unknown38) == 0x38);
static_assert(offsetof(AIAction, field_38) == 0x38);
static_assert(offsetof(AIAction, primaryInterface) == 0x3c);
static_assert(offsetof(AIAction, field_3c) == 0x3c);
static_assert(offsetof(AIAction, secondaryInterface) == 0x40);
static_assert(offsetof(AIAction, field_40) == 0x40);
static_assert(offsetof(AIAction, priority) == 0x44);
static_assert(offsetof(AIAction, field_44) == 0x44);
static_assert(offsetof(ActionOwner, registry) == 4);
}  // namespace nfs::ai
