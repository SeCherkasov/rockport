#pragma once

#include "core/original.h"

namespace nfs::car {

// Distinct table identities. Unproven subclass names remain address-qualified.
enum class EffectsVariant { Sub_6A7E20, Car_6A8230, Sub_6A82F0, Sub_6A84F0 };

template<EffectsVariant Variant>
struct EffectsCreation {
    static void* CreateEntry(unsigned parameters);
    static void* CreateIncoming(const volatile unsigned* originalParameters);
    static void* NFS_THISCALL DeleteEntry(void* storage, unsigned flags);
    static void* NFS_THISCALL DeleteInterfaceEntry(void* storage, unsigned flags);
    static void* DeleteIncoming(void* storage, const volatile unsigned char* originalFlags);

private:
    struct Allocation;
};

}  // namespace nfs::car
