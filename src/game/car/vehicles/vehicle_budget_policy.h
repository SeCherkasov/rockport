#pragma once

namespace nfs::car {

// Makes room for a requested vehicle list by retiring eligible live vehicles.
// The requester and registered listeners retain their existing veto protocol.
class VehicleBudgetPolicy final {
public:
    static bool MakeRoom(void* owner, void* list)
        __attribute__((force_align_arg_pointer));

private:
    struct Admission;
    static void MeasureDemand(Admission& admission);
    static void GatherCandidates(Admission& admission);
    static void ApplyRemovalVetoes(Admission& admission);
    static void ProtectRequestedKeys(Admission& admission);
    static void CountSharedKeys(Admission& admission);
    static bool SelectRemovals(Admission& admission);
    static void RetireSelectedVehicles(Admission& admission);
    static void ReleaseScratch(Admission& admission);
};

}  // namespace nfs::car
