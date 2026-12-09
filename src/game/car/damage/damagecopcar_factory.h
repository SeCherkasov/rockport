#pragma once

namespace nfs::car {
struct DamageCopCar;

// Factory published for the DamageCopCar parameter record. Allocation and the
// constructed object's subsequent lifetime remain with their existing owners.
struct DamageCopCarFactory {
    // Cdecl caller-owned word: reused as TypeName output, then allocated block.
    static DamageCopCar* CreateEntry(void**) __attribute__((naked, noipa));
private:
    static DamageCopCar* CreateIncoming(volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
    static void CreateProtected(void*)
        __attribute__((noipa, force_align_arg_pointer));
};
}  // namespace nfs::car
