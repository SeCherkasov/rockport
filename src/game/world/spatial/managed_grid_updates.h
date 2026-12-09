#pragma once

namespace nfs::world {

// Updates the registered dynamic elements and republishes connection transforms.
class ManagedGridUpdates {
public:
    static void UpdateAll();
    // Reconcile an element's old and new cell memberships; circles are borrowed.
    static void __attribute__((force_align_arg_pointer)) RelocateElement(
        const void* from, const void* to, int list, void* element);
    static int RebuildConnection(void* source);

private:
    friend struct ManagedGridUpdateEntries;
    static int RebuildArgument(void* const& source);
};

}  // namespace nfs::world
