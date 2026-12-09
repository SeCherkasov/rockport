#pragma once

namespace nfs::car {
struct DamageRacer;

// Cdecl factory for the published DamageRacer parameter record.
struct DamageRacerFactory {
    // Actual caller S1 is reused by TypeName and allocation, then read by EH.
    static DamageRacer* CreateEntry(void**) __attribute__((naked, noipa));
private:
    static DamageRacer* CreateIncoming(volatile unsigned&, void* scratch)
        __attribute__((noipa, force_align_arg_pointer));
    static void CreateProtected(void*)
        __attribute__((noipa, force_align_arg_pointer));
};
}  // namespace nfs::car
