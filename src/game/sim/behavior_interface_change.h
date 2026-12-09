#pragma once

#include "game/sim/interface_registry.h"
#include "game/sim/registered_interface.h"

namespace nfs::sim {

// A notification borrows its first word. Every comparison reads it again,
// including when the preceding branch has published a cache entry.
class BehaviorInterfaceChange {
public:
    explicit BehaviorInterfaceChange(const void* message)
        : type_(static_cast<const volatile TypeWord*>(message)) {}

    bool MatchesTypeSlot(unsigned slot) const {
        const unsigned observed = *type_;
        const unsigned expected = *reinterpret_cast<const volatile TypeWord*>(slot);
        return observed == expected;
    }

    template<RegisteredInterface::Kind Kind>
    static void* Find(void* owner) {
        auto* const registry = static_cast<OwnerPrefix*>(owner)->registry;
        return registry->Find(CodeAddress(static_cast<unsigned>(Kind)));
    }

private:
    using TypeWord = unsigned __attribute__((may_alias));
    struct __attribute__((may_alias)) OwnerPrefix {
        unsigned unknown0;
        InterfaceRegistry* volatile registry;
    };
    static_assert(offsetof(OwnerPrefix, registry) == 4);
    const volatile TypeWord* type_;
};

}  // namespace nfs::sim
