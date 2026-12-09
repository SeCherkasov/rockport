#include "game/car/render/car_light_definitions.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash

namespace nfs::car {
namespace {
struct Seed {
    unsigned address;
    unsigned flags;
    unsigned unk_18;
};

const Seed kSeeds[] = {
    { NFS_AT_INT(rdata_008B59F4), 0x0001, 0x9db90133 },  // [ 0] LIGHT_LHEAD  // flag static in .data
    { NFS_AT_INT(rdata_008B59E8), 0x0002, 0xd09091c6 },  // [ 1] LIGHT_RHEAD
    { NFS_AT_INT(rdata_008B59DC), 0x0004, 0x7a5bcf69 },  // [ 2] LIGHT_CHEAD
    { NFS_AT_INT(rdata_008B59CC), 0x0008, 0x31a66786 },  // [ 3] LIGHT_LBRAKE
    { NFS_AT_INT(rdata_008B59BC), 0x0010, 0xbf700a79 },  // [ 4] LIGHT_RBRAKE
    { NFS_AT_INT(rdata_008B59AC), 0x0020, 0xa2a2fc7c },  // [ 5] LIGHT_CBRAKE
    { NFS_AT_INT(rdata_008B599C), 0x0040, 0x7a5b2f25 },  // [ 6] LIGHT_LREVERSE
    { NFS_AT_INT(rdata_008B598C), 0x0080, 0x7adf7ef8 },  // [ 7] LIGHT_RREVERSE
    { NFS_AT_INT(rdata_008B597C), 0x0100, 0x00000000 },  // [ 8] LIGHT_LRSIGNAL
    { NFS_AT_INT(rdata_008B596C), 0x0200, 0x00000000 },  // [ 9] LIGHT_RRSIGNAL
    { NFS_AT_INT(rdata_008B595C), 0x0400, 0x00000000 },  // [10] LIGHT_LFSIGNAL
    { NFS_AT_INT(rdata_008B594C), 0x0800, 0x00000000 },  // [11] LIGHT_RFSIGNAL
    { NFS_AT_INT(rdata_008B593C), 0x1000, 0x1e4150b4 },  // [12] LIGHT_COPRED
    { NFS_AT_INT(rdata_008B592C), 0x2000, 0xe662c161 },  // [13] LIGHT_COPBLUE
    { NFS_AT_INT(rdata_008B591C), 0x4000, 0xb4348dba },  // [14] LIGHT_COPWHITE
    { NFS_AT_INT(rdata_008B5910), 0x7000, 0x00000000 },  // [15] LIGHT_COPS
    { NFS_AT_INT(rdata_008B5900), 0x0500, 0x00000000 },  // [16] LIGHT_LSIGNAL
    { NFS_AT_INT(rdata_008B58F0), 0x0a00, 0x00000000 },  // [17] LIGHT_RSIGNAL
    { NFS_AT_INT(rdata_008B58DC), 0x0007, 0x00000000 },  // [18] LIGHT_HEADLIGHTS
    { NFS_AT_INT(rdata_008B58CC), 0x00c0, 0x00000000 },  // [19] LIGHT_REVERSE
    { NFS_AT_INT(rdata_008B58B8), 0x0038, 0x00000000 },  // [20] LIGHT_BRAKELIGHTS
    { NFS_AT_INT(sharedZeroSentinel), 0x0000, 0x00000000 },  // [21] Empty-name terminator
};

constexpr unsigned kLightCount = sizeof(kSeeds) / sizeof(kSeeds[0]);
static_assert(kLightCount == kCarLightDefinitionCount);

void PublishWideHash(CarLightDefinition& definition, const char* name) {
    const unsigned long long hash = ::nfs::hash::Hash64String(name);
    definition.hash64Low = static_cast<unsigned>(hash);
    definition.hash64High = static_cast<unsigned>(hash >> 32);
}

void InitializeNamedLight(CarLightDefinition& definition, const Seed& seed,
                          bool hasStoredFlag) {
    // LIGHT_LHEAD's flag is preinitialized data; every other mask is visible
    // before either hash callback, including the group masks.
    if (hasStoredFlag) definition.flags = seed.flags;
    const char* const name = reinterpret_cast<const char*>(seed.address);
    PublishWideHash(definition, name);
    const unsigned hash = ::nfs::HashString(name);
    definition.nameHash = hash;
    definition.name = name;
    definition.unk_18 = seed.unk_18;
}

void InitializeTerminator(CarLightDefinition& definition, const Seed& seed) {
    definition.flags = 0;
    const char* const name = reinterpret_cast<const char*>(seed.address);
    PublishWideHash(definition, name);
    const unsigned hash = ::nfs::HashString(name);
    // Native's final row clears +18 before publishing its final hash/name.
    definition.unk_18 = 0;
    definition.nameHash = hash;
    definition.name = name;
}
}  // namespace

CarLightDefinition* CarLightDefinitions::Records() {
    return reinterpret_cast<CarLightDefinition*>(NFS_AT(data_00905958));
}

void CarLightDefinitions::Initialize() {
    CarLightDefinition* const definitions = Records();
    for (unsigned index = 0; index + 1 < kLightCount; ++index) {
        InitializeNamedLight(definitions[index], kSeeds[index], index != 0);
    }
    InitializeTerminator(definitions[kLightCount - 1], kSeeds[kLightCount - 1]);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0088cf00, nfs::car::CarLightDefinitions::Initialize);
NFS_DIAGNOSTIC_CODE(0x0088cf00, nfs::car::CarLightDefinitions::Initialize);

NFS_BIND_CODE(0x0073e4c0, nfs::car::CarLightDefinitions::Records);
NFS_DIAGNOSTIC_CODE(0x0073e4c0, nfs::car::CarLightDefinitions::Records);
