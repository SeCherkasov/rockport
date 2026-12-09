#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/vehicles/engine_behavior_roster.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs



namespace nfs::ai {

namespace detail {
constinit EngineBehaviorRows engineBehaviorRows{{4u, 0u, 0u}};
}

namespace {

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

// A string constant of the image, read and never written, at exactly the
// address the original names.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x00887610. Publish the engine behavior rows in the original order,
// reloading the wildcard at each of the original read points.
void BuildVehicleKinds_887610() {
    using HashFn = unsigned(const char*);
    HashFn* const hash = ::nfs::Named<HashFn>(&::nfs::HashString);
    volatile auto& rows = EngineBehaviorRoster();

    rows[0].vehicleKind = NFS_OBJ(sharedNullGameKey);
    unsigned answer = hash(Text(NFS_AT(rdata_0089302C)));

    unsigned carried = NFS_OBJ(sharedNullGameKey);
    rows[0].behavior = answer;
    rows[1].driverKind = 5;
    rows[1].vehicleKind = carried;
    answer = hash(Text(NFS_AT(rdata_0089302C)));

    carried = NFS_OBJ(sharedNullGameKey);
    rows[1].behavior = answer;
    rows[2].driverKind = 3;
    rows[2].vehicleKind = carried;
    answer = hash(Text(NFS_AT(rdata_008916B0)));

    rows[2].behavior = answer;
    carried = NFS_OBJ(sharedNullGameKey);
    rows[3].driverKind = 1;
    rows[3].vehicleKind = carried;
    answer = hash(Text(NFS_AT(rdata_0089305C)));

    rows[3].behavior = answer;
    rows[4].driverKind = 2;
    answer = hash(Text(NFS_AT(rdata_008AAA2C)));

    rows[4].vehicleKind = answer;
    answer = hash(Text(NFS_AT(rdata_00893070)));

    carried = NFS_OBJ(sharedNullGameKey);
    rows[4].behavior = answer;
    rows[5].driverKind = 2;
    rows[5].vehicleKind = carried;
    answer = hash(Text(NFS_AT(rdata_0089304C)));

    carried = NFS_OBJ(sharedNullGameKey);
    rows[5].behavior = answer;
    rows[6].driverKind = 0;
    rows[6].vehicleKind = carried;
    answer = hash(Text(NFS_AT(rdata_0089303C)));

    rows[6].behavior = answer;
    carried = NFS_OBJ(sharedNullGameKey);
    rows[7].driverKind = 6;
    rows[7].vehicleKind = carried;
    answer = hash(Text(NFS_AT(rdata_0089303C)));

    rows[7].behavior = answer;
    carried = NFS_OBJ(sharedNullGameKey);
    rows[8].driverKind = 4;
    rows[8].vehicleKind = carried;
    rows[8].behavior = carried;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00887610, nfs::ai::BuildVehicleKinds_887610);
NFS_DIAGNOSTIC_CODE(0x00887610, nfs::ai::BuildVehicleKinds_887610);
