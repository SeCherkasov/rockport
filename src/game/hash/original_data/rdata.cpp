// .rdata: hash.
//
// The original's .rdata, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.ordata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/hash/original_data/objects.h"

namespace nfs::copy {

NFS_COPY_RDATA(0x00897994)
const Rdata_00897994 NFS_COPY_NAME(rdata_00897994) = "EngineAudio";

NFS_COPY_RDATA(0x008979A0)
const Rdata_008979A0 NFS_COPY_NAME(rdata_008979A0) = "AudioSystem";

NFS_COPY_RDATA(0x008979AC)
const Rdata_008979AC NFS_COPY_NAME(rdata_008979AC) = {"MostWanted", 0x00};

NFS_COPY_RDATA(0x008979B8)
const Rdata_008979B8 NFS_COPY_NAME(rdata_008979B8) = {"Drivetrain", 0x00};

NFS_COPY_RDATA(0x008979C4)
const Rdata_008979C4 NFS_COPY_NAME(rdata_008979C4) = {"SkidParams", 0x00};

NFS_COPY_RDATA(0x008979D0)
const Rdata_008979D0 NFS_COPY_NAME(rdata_008979D0) = {
    "TurboSFX", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008979DC)
const Rdata_008979DC NFS_COPY_NAME(rdata_008979DC) = {"AccelTrans", 0x00};

NFS_COPY_RDATA(0x008979E8)
const Rdata_008979E8 NFS_COPY_NAME(rdata_008979E8) = {
    "ShiftPattern", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008979F8)
const Rdata_008979F8 NFS_COPY_NAME(rdata_008979F8) = {"Sweetener", 0x00, 0x00};

NFS_COPY_RDATA(0x00897A0C)
const Rdata_00897A0C NFS_COPY_NAME(rdata_00897A0C) = {"CarHitWall", 0x00};

NFS_COPY_RDATA(0x00897A18)
const Rdata_00897A18 NFS_COPY_NAME(rdata_00897A18) = {
    "LicensedMusic", 0x00, 0x00
};

NFS_COPY_RDATA(0x00897A28)
const Rdata_00897A28 NFS_COPY_NAME(rdata_00897A28) = {"Music", 0x00, 0x00};

NFS_COPY_RDATA(0x008AAA90)
const Rdata_008AAA90 NFS_COPY_NAME(rdata_008AAA90) = {
    "CYLINDER", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008AAA9C)
const Rdata_008AAA9C NFS_COPY_NAME(rdata_008AAA9C) = {"TUBE", 0x00, 0x00, 0x00};

NFS_COPY_RDATA(0x008AAAA4)
const Rdata_008AAAA4 NFS_COPY_NAME(rdata_008AAAA4) = {"CONE", 0x00, 0x00, 0x00};

NFS_COPY_RDATA(0x008AAABC)
const Rdata_008AAABC NFS_COPY_NAME(rdata_008AAABC) = {
    "BEHAVIOR_MECHANIC_AI", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008AAAD4)
const Rdata_008AAAD4 NFS_COPY_NAME(rdata_008AAAD4) =
    "BEHAVIOR_MECHANIC_RIGIDBODY";

NFS_COPY_RDATA(0x008AAAF0)
const Rdata_008AAAF0 NFS_COPY_NAME(rdata_008AAAF0) = "BEHAVIOR_MECHANIC_INPUT";

NFS_COPY_RDATA(0x008AAB08)
const Rdata_008AAB08 NFS_COPY_NAME(rdata_008AAB08) = {
    "BEHAVIOR_MECHANIC_SUSPENSION", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008AAB28)
const Rdata_008AAB28 NFS_COPY_NAME(rdata_008AAB28) = {
    "BEHAVIOR_MECHANIC_ENGINE", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008AAB44)
const Rdata_008AAB44 NFS_COPY_NAME(rdata_008AAB44) = {
    "BEHAVIOR_MECHANIC_DAMAGE", 0x00, 0x00, 0x00
};

NFS_COPY_RDATA(0x008AAB60)
const Rdata_008AAB60 NFS_COPY_NAME(rdata_008AAB60) = {
    "BEHAVIOR_MECHANIC_DRAW", 0x00
};

NFS_COPY_RDATA(0x008AAB78)
const Rdata_008AAB78 NFS_COPY_NAME(rdata_008AAB78) = "BEHAVIOR_MECHANIC_AUDIO";

NFS_COPY_RDATA(0x008AAB90)
const Rdata_008AAB90 NFS_COPY_NAME(rdata_008AAB90) = {
    "BEHAVIOR_MECHANIC_EFFECTS", 0x00, 0x00
};

NFS_COPY_RDATA(0x008AABAC)
const Rdata_008AABAC NFS_COPY_NAME(rdata_008AABAC) = "BEHAVIOR_MECHANIC_RESET";

}  // namespace nfs::copy
