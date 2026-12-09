#include "core/original_data/shared/text_tokens.h"
#include "core/original.h"
#include "game/car/parts/partslots.h"

#include "core/hash.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs



// Filling in the part slot table at startup.
//
// The table lives in .data and is only half built by the linker. Element 0 is
// there already — the bytes at 0x009053E0 are 00 00 00 00 | 38 42 8b 00 |
// 00 00 00 00, that is index 0, a pointer to "BASE", and a zero hash — and
// everything after it is zero. So the original source declared the array with
// an initializer for its first element only and let this function write the
// other 86. That is why element 0 gets its hash computed here and nothing
// else: its index and name are already correct, and the original does not
// write them again. Neither does this.
//
// Reading the table back out of the disassembly went wrong twice before it
// went right, and both traps are worth leaving on the record.
//
// The field order is {index, name, hash}, and the first store the function
// makes is a hash — element 0's, at 0x009053E8, which is the THIRD field of
// the first record. Taking that first store as the start of the array puts
// every field one slot out: each record then appears to hold its own hash but
// the next record's name, which reads as a compiler quirk rather than as a
// mistake. The bytes in .data settle it, and nothing else does.
//
// The names cannot be recovered by looking their text up in the string table
// either: 0x008B36FC ("_PART_WT_LIGHTWEIGHT_WINDOWS") is not in it at all, and
// elsewhere the same text exists at two addresses. The addresses below are
// read out of the instruction stream and the text beside them out of .rdata at
// that address. All 87 are distinct, all are in .rdata, and the indices the
// original writes run 0..86 with no gap.

namespace nfs::car {
namespace {

// Name addresses in table order. Stored as addresses, not as literals of our
// own, for the same reason as the named-sequence table: the pointer that ends
// up in .data is the pointer the rest of the game will read.
struct Seed {
    unsigned address;
};

const Seed kSeeds[kSlotCount] = {
    { NFS_AT_INT(rdata_008B4238) },   // [ 0] BASE
    { NFS_AT_INT(rdata_008B4224) },   // [ 1] DAMAGE_FRONT_WINDOW
    { NFS_AT_INT(rdata_008B4218) },   // [ 2] DAMAGE_BODY
    { NFS_AT_INT(rdata_008B4204) },   // [ 3] DAMAGE_COP_LIGHTS
    { NFS_AT_INT(rdata_008B41F0) },   // [ 4] DAMAGE_COP_SPOILER
    { NFS_AT_INT(rdata_008B41DC) },   // [ 5] DAMAGE_FRONT_WHEEL
    { NFS_AT_INT(rdata_008B41C4) },   // [ 6] DAMAGE_LEFT_BRAKELIGHT
    { NFS_AT_INT(rdata_008B41AC) },   // [ 7] DAMAGE_RIGHT_BRAKELIGHT
    { NFS_AT_INT(rdata_008B4194) },   // [ 8] DAMAGE_LEFT_HEADLIGHT
    { NFS_AT_INT(rdata_008B417C) },   // [ 9] DAMAGE_RIGHT_HEADLIGHT
    { NFS_AT_INT(rdata_008B4170) },   // [10] DAMAGE_HOOD
    { NFS_AT_INT(rdata_008B415C) },   // [11] DAMAGE_BUSHGUARD
    { NFS_AT_INT(rdata_008B4148) },   // [12] DAMAGE_FRONT_BUMPER
    { NFS_AT_INT(rdata_008B4134) },   // [13] DAMAGE_RIGHT_DOOR
    { NFS_AT_INT(rdata_008B411C) },   // [14] DAMAGE_RIGHT_REAR_DOOR
    { NFS_AT_INT(rdata_008B410C) },   // [15] DAMAGE_TRUNK
    { NFS_AT_INT(rdata_008B40F8) },   // [16] DAMAGE_REAR_BUMPER
    { NFS_AT_INT(rdata_008B40E0) },   // [17] DAMAGE_REAR_LEFT_WINDOW
    { NFS_AT_INT(rdata_008B40C4) },   // [18] DAMAGE_FRONT_LEFT_WINDOW
    { NFS_AT_INT(rdata_008B40A8) },   // [19] DAMAGE_FRONT_RIGHT_WINDOW
    { NFS_AT_INT(rdata_008B408C) },   // [20] DAMAGE_REAR_RIGHT_WINDOW
    { NFS_AT_INT(rdata_008B4078) },   // [21] DAMAGE_LEFT_DOOR
    { NFS_AT_INT(rdata_008B4060) },   // [22] DAMAGE_LEFT_REAR_DOOR
    { NFS_AT_INT(bodyFieldToken) },   // [23] BODY
    { NFS_AT_INT(rdata_008B4054) },   // [24] FRONT_BRAKE
    { NFS_AT_INT(rdata_008B4040) },   // [25] FRONT_LEFT_WINDOW
    { NFS_AT_INT(rdata_008B402C) },   // [26] FRONT_RIGHT_WINDOW
    { NFS_AT_INT(rdata_008B401C) },   // [27] FRONT_WINDOW
    { NFS_AT_INT(rdata_008B4010) },   // [28] INTERIOR
    { NFS_AT_INT(rdata_008B4000) },   // [29] LEFT_BRAKELIGHT
    { NFS_AT_INT(rdata_008B3FE8) },   // [30] LEFT_BRAKELIGHT_GLASS
    { NFS_AT_INT(rdata_008B3FD8) },   // [31] LEFT_HEADLIGHT
    { NFS_AT_INT(rdata_008B3FC0) },   // [32] LEFT_HEADLIGHT_GLASS
    { NFS_AT_INT(rdata_008B3FAC) },   // [33] LEFT_SIDE_MIRROR
    { NFS_AT_INT(rdata_008B3FA0) },   // [34] REAR_BRAKE
    { NFS_AT_INT(rdata_008B3F8C) },   // [35] REAR_LEFT_WINDOW
    { NFS_AT_INT(rdata_008B3F78) },   // [36] REAR_RIGHT_WINDOW
    { NFS_AT_INT(rdata_008B3F6C) },   // [37] REAR_WINDOW
    { NFS_AT_INT(rdata_008B3F58) },   // [38] RIGHT_BRAKELIGHT
    { NFS_AT_INT(rdata_008B3F40) },   // [39] RIGHT_BRAKELIGHT_GLASS
    { NFS_AT_INT(rdata_008B3F30) },   // [40] RIGHT_HEADLIGHT
    { NFS_AT_INT(rdata_008B3F18) },   // [41] RIGHT_HEADLIGHT_GLASS
    { NFS_AT_INT(rdata_008B3F04) },   // [42] RIGHT_SIDE_MIRROR
    { NFS_AT_INT(rdata_008B3EFC) },   // [43] DRIVER
    { NFS_AT_INT(rdata_008B3EF4) },   // [44] SPOILER
    { NFS_AT_INT(rdata_008B3EDC) },   // [45] UNIVERSAL_SPOILER_BASE
    { NFS_AT_INT(rdata_008B3ECC) },   // [46] DAMAGE0_FRONT
    { NFS_AT_INT(rdata_008B3EB8) },   // [47] DAMAGE0_FRONTLEFT
    { NFS_AT_INT(rdata_008B3EA4) },   // [48] DAMAGE0_FRONTRIGHT
    { NFS_AT_INT(rdata_008B3E94) },   // [49] DAMAGE0_REAR
    { NFS_AT_INT(rdata_008B3E80) },   // [50] DAMAGE0_REARLEFT
    { NFS_AT_INT(rdata_008B3E6C) },   // [51] DAMAGE0_REARRIGHT
    { NFS_AT_INT(rdata_008B3E60) },   // [52] ATTACHMENT0
    { NFS_AT_INT(rdata_008B3E54) },   // [53] ATTACHMENT1
    { NFS_AT_INT(rdata_008B3E48) },   // [54] ATTACHMENT2
    { NFS_AT_INT(rdata_008B3E3C) },   // [55] ATTACHMENT3
    { NFS_AT_INT(rdata_008B3E30) },   // [56] ATTACHMENT4
    { NFS_AT_INT(rdata_008B3E24) },   // [57] ATTACHMENT5
    { NFS_AT_INT(rdata_008B3E18) },   // [58] ATTACHMENT6
    { NFS_AT_INT(rdata_008B3E0C) },   // [59] ATTACHMENT7
    { NFS_AT_INT(rdata_008B3E00) },   // [60] ATTACHMENT8
    { NFS_AT_INT(rdata_008B3DF4) },   // [61] ATTACHMENT9
    { NFS_AT_INT(rdata_008B3DEC) },   // [62] ROOF
    { NFS_AT_INT(rdata_008B3DE4) },   // [63] HOOD
    { NFS_AT_INT(rdata_008B3DD8) },   // [64] HEADLIGHT
    { NFS_AT_INT(rdata_008B3DCC) },   // [65] BRAKELIGHT
    { NFS_AT_INT(rdata_008B586C) },   // [66] BRAKE
    { NFS_AT_INT(rdata_008B5864) },   // [67] WHEEL
    { NFS_AT_INT(rdata_008B3DAC) },   // [68] SPINNER
    { NFS_AT_INT(rdata_008B3D9C) },   // [69] LICENSE_PLATE
    { NFS_AT_INT(rdata_008B5850) },   // [70] DECAL_FRONT_WINDOW
    { NFS_AT_INT(rdata_008B583C) },   // [71] DECAL_REAR_WINDOW
    { NFS_AT_INT(rdata_008B582C) },   // [72] DECAL_LEFT_DOOR
    { NFS_AT_INT(rdata_008B5818) },   // [73] DECAL_RIGHT_DOOR
    { NFS_AT_INT(rdata_008B5804) },   // [74] DECAL_LEFT_QUARTER
    { NFS_AT_INT(rdata_008B57F0) },   // [75] DECAL_RIGHT_QUARTER
    { NFS_AT_INT(rdata_008B57E8) },   // [76] PAINT
    { NFS_AT_INT(rdata_008B57DC) },   // [77] VINYL_PAINT
    { NFS_AT_INT(rdata_008B57D0) },   // [78] RIM_PAINT
    { NFS_AT_INT(rdata_008B57C8) },   // [79] VINYL
    { NFS_AT_INT(rdata_008B57B8) },   // [80] DECAL_TEXTURE
    { NFS_AT_INT(rdata_008B37CC) },   // [81] WINDOW_TINT
    { NFS_AT_INT(rdata_008B37C0) },   // [82] CUSTOM_HUD
    { NFS_AT_INT(rdata_008B57A4) },   // [83] CUSTOM_HUD_PAINT
    { NFS_AT_INT(rdata_008B377C) },   // [84] CV
    { NFS_AT_INT(rdata_008B3768) },   // [85] WHEEL_MANUFACTURER
    { NFS_AT_INT(rdata_008B3760) },   // [86] MISC
};

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using HashStringFn = decltype(::nfs::HashString);

void GetCarPartIDNames() {
    kSlots[0].hash =
        ::nfs::Named<HashStringFn>(&::nfs::HashString)(reinterpret_cast<const char*>(
            kSeeds[0].address));

    for (unsigned i = 1; i < kSlotCount; ++i) {
        const char* const name =
            reinterpret_cast<const char*>(kSeeds[i].address);
        kSlots[i].index = i;
        kSlots[i].name = name;
        kSlots[i].hash = ::nfs::Named<HashStringFn>(&::nfs::HashString)(name);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0088b960, nfs::car::GetCarPartIDNames);
NFS_DIAGNOSTIC_CODE(0x0088b960, nfs::car::GetCarPartIDNames);
