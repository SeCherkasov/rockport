// .rdata: lua.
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
#include "game/lua/input/chunk_validation_text.h"
#include "core/original_data/shared/objects.h"
#include "game/lua/original_data/objects.h"
#include "game/lua/bindings/query_hit_marker_dispatch.h"

namespace nfs::copy {

NFS_COPY_REF(rdata_008A43DC);
NFS_COPY_REF(rdata_008A43E4);
NFS_COPY_REF(rdata_008A43F0);
NFS_COPY_REF(rdata_008A43F8);
NFS_COPY_REF(rdata_008A4400);
NFS_COPY_REF(rdata_008A4408);
NFS_COPY_REF(rdata_008A4410);
NFS_COPY_REF(rdata_008A4418);
NFS_COPY_REF(rdata_008A4420);
NFS_COPY_REF(rdata_008A4428);
NFS_COPY_REF(rdata_008A4430);
NFS_COPY_REF(rdata_008A4438);
NFS_COPY_REF(rdata_008A4440);
NFS_COPY_REF(rdata_008A4448);
NFS_COPY_REF(rdata_008A4454);

NFS_COPY_RDATA(0x00894938)
const Rdata_00894938 NFS_COPY_NAME(rdata_00894938) = {"Debug", {}};

NFS_COPY_RDATA(0x00897730)
const Rdata_00897730 NFS_COPY_NAME(rdata_00897730) = {"EAX_CarState", {}};

NFS_COPY_RDATA(0x0089E520)
const Rdata_0089E520 NFS_COPY_NAME(rdata_0089E520) = {"Challenge", {}};

NFS_COPY_RDATA(0x008A3A70)
const Rdata_008A3A70 NFS_COPY_NAME(rdata_008A3A70) = "GRaceStatus";

NFS_COPY_RDATA(0x008A3C00)
const Rdata_008A3C00 NFS_COPY_NAME(rdata_008A3C00) = {
    "GRaceDatabase", {},
    {
        0x40490fdbu, 0x40c90fdbu, 0x3e22f983u, 0x358637bdu, 0x40490fdbu,
        0x43000000u, 0x3fcdfefcu, 0x47800000u, 0x43b40000u, 0x40c90fdbu,
        0x41c00000u, 0x3f000000u, 0x3f800000u, 0x457a0000u, 0x41f00000u,
        0x42c80000u, 0x43fa0000u, 0x447a0000u, 0x3e4ccccdu
    },
    0x00000000u, 0.0f
};

NFS_COPY_RDATA(0x008A3C64)
const Rdata_008A3C64 NFS_COPY_NAME(rdata_008A3C64) = {
    "$a $ a4A", {0x18, 0x20, 0x34},
    {
        0x38383838u, 0x34242438u, 0x98989802u, 0x000000a4u, 0x01028002u,
        0x00210001u
    }
};

NFS_COPY_RDATA(0x008A3CAC)
const Rdata_008A3CAC NFS_COPY_NAME(rdata_008A3CAC) = {"thread", {}};

NFS_COPY_RDATA(0x008A3CB4)
const Rdata_008A3CB4 NFS_COPY_NAME(rdata_008A3CB4) = {"function", {}};

NFS_COPY_RDATA(0x008A3CC0)
const Rdata_008A3CC0 NFS_COPY_NAME(rdata_008A3CC0) = {"table", {}};

NFS_COPY_RDATA(0x008A3CC8)
const Rdata_008A3CC8 NFS_COPY_NAME(rdata_008A3CC8) = {"string", {}};

NFS_COPY_RDATA(0x008A3CD0)
const Rdata_008A3CD0 NFS_COPY_NAME(rdata_008A3CD0) = {"number", {}};

NFS_COPY_RDATA(0x008A3CD8)
const Rdata_008A3CD8 NFS_COPY_NAME(rdata_008A3CD8) = {"userdata", {}};

NFS_COPY_RDATA(0x008A3CE4)
const Rdata_008A3CE4 NFS_COPY_NAME(rdata_008A3CE4) = {
    "boolean", 0x006c696eu, 0x00293f28u
};

NFS_COPY_RDATA(0x008A3CF4)
const Rdata_008A3CF4 NFS_COPY_NAME(rdata_008A3CF4) = {
    "THREAD", {}, 0x00004455u
};

NFS_COPY_RDATA(0x008A3D00)
const Rdata_008A3D00 NFS_COPY_NAME(rdata_008A3D00) = {"FUNC", {}};

NFS_COPY_RDATA(0x008A3D08)
const Rdata_008A3D08 NFS_COPY_NAME(rdata_008A3D08) = {"TABLE", {}};

NFS_COPY_RDATA(0x008A3D10)
const Rdata_008A3D10 NFS_COPY_NAME(rdata_008A3D10) = {"STRING", {}};

NFS_COPY_RDATA(0x008A3D18)
const Rdata_008A3D18 NFS_COPY_NAME(rdata_008A3D18) = {
    "NUMBER", {}, 0x0044554cu
};

NFS_COPY_RDATA(0x008A3D24)
const Rdata_008A3D24 NFS_COPY_NAME(rdata_008A3D24) = {"BOOL", {}, 0x004c494eu};

NFS_COPY_RDATA(0x008A3EBC)
const Rdata_008A3EBC NFS_COPY_NAME(rdata_008A3EBC) = {"no value", {}};

NFS_COPY_RDATA(0x008A3EC8)
const Rdata_008A3EC8 NFS_COPY_NAME(rdata_008A3EC8) = {
    "Lua 5.0.1", {}, 0x0000003fu
};

NFS_COPY_RDATA(0x008A3ED8)
const Rdata_008A3ED8 NFS_COPY_NAME(rdata_008A3ED8) = {
    "attempt to compare %s with %s", {}
};

NFS_COPY_RDATA(0x008A3EF8)
const Rdata_008A3EF8 NFS_COPY_NAME(rdata_008A3EF8) = {
    "attempt to compare two %s values", {}, 0x00
};

NFS_COPY_RDATA(0x008A3F1C)
const Rdata_008A3F1C NFS_COPY_NAME(rdata_008A3F1C) = {"stack overflow", 0x00};

NFS_COPY_RDATA(0x008A3F2C)
const Rdata_008A3F2C NFS_COPY_NAME(rdata_008A3F2C) = "INVALID";

NFS_COPY_RDATA(0x008A3F34)
const Rdata_008A3F34 NFS_COPY_NAME(rdata_008A3F34) = {"NODE", {}};

NFS_COPY_RDATA(0x008A3F3C)
const Rdata_008A3F3C NFS_COPY_NAME(rdata_008A3F3C) = {"UDATA", {}};

NFS_COPY_RDATA(0x008A3F44)
const Rdata_008A3F44 NFS_COPY_NAME(rdata_008A3F44) = {"PROTOPTR", {}};

NFS_COPY_RDATA(0x008A3F50)
const Rdata_008A3F50 NFS_COPY_NAME(rdata_008A3F50) = {"PROTO", {}};

NFS_COPY_RDATA(0x008A3F58)
const Rdata_008A3F58 NFS_COPY_NAME(rdata_008A3F58) = {"UPVAL", {}};

NFS_COPY_RDATA(0x008A3F60)
const Rdata_008A3F60 NFS_COPY_NAME(rdata_008A3F60) = "CLOSURE";

NFS_COPY_RDATA(0x008A3F68)
const Rdata_008A3F68 NFS_COPY_NAME(rdata_008A3F68) = {"CALLINFO", {}};

NFS_COPY_RDATA(0x008A3F74)
const Rdata_008A3F74 NFS_COPY_NAME(rdata_008A3F74) = "INSTRUCTION";

NFS_COPY_RDATA(0x008A3F80)
const Rdata_008A3F80 NFS_COPY_NAME(rdata_008A3F80) = "GCOBJECTPTR";

NFS_COPY_RDATA(0x008A3F8C)
const Rdata_008A3F8C NFS_COPY_NAME(rdata_008A3F8C) = {"TSTRINGPTR", {}};

NFS_COPY_RDATA(0x008A3F98)
const Rdata_008A3F98 NFS_COPY_NAME(rdata_008A3F98) = {"LOCVAR", {}};

NFS_COPY_RDATA(0x008A3FA0)
const Rdata_008A3FA0 NFS_COPY_NAME(rdata_008A3FA0) = "TOBJECT";

NFS_COPY_RDATA(0x008A3FA8)
const Rdata_008A3FA8 NFS_COPY_NAME(rdata_008A3FA8) = "GLOBALSTATE";

NFS_COPY_RDATA(0x008A3FBC)
const char rdata_008A3FBC[4] __asm__("rdata_008A3FBC") = "INT";

NFS_COPY_RDATA(0x008A3FC0)
const Group_008A3FC0 NFS_COPY_NAME(group_008A3FC0) = {
    {"CHAR", {}},
    {
        {},
        {
            0x02010100u, 0x03020202u, 0x03030303u, 0x04030303u, 0x04040404u,
            0x04040404u, 0x04040404u, 0x05040404u, 0x05050505u, 0x05050505u,
            0x05050505u, 0x05050505u, 0x05050505u, 0x05050505u, 0x05050505u,
            0x06050505u, 0x06060606u, 0x06060606u, 0x06060606u, 0x06060606u,
            0x06060606u, 0x06060606u, 0x06060606u, 0x06060606u, 0x06060606u,
            0x06060606u, 0x06060606u, 0x06060606u, 0x06060606u, 0x06060606u,
            0x06060606u, 0x07060606u, 0x07070707u, 0x07070707u, 0x07070707u,
            0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u,
            0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u,
            0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u,
            0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u,
            0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u, 0x07070707u,
            0x07070707u, 0x07070707u, 0x07070707u, 0x00070707u
        }
    }
};
NFS_COPY_ALIAS(rdata_008A3FC0, group_008A3FC0, 0);
NFS_COPY_ALIAS(rdata_008A3FC7, group_008A3FC0, 7);

NFS_COPY_RDATA(0x008A40C8)
const Group_008A40C8 NFS_COPY_NAME(group_008A40C8) = {0x5d22, {0x00, {}}};
NFS_COPY_ALIAS(rdata_008A40C8, group_008A40C8, 0);
NFS_COPY_ALIAS(rdata_008A40CA, group_008A40C8, 2);

NFS_COPY_RDATA(0x008A40CC)
const Rdata_008A40CC NFS_COPY_NAME(rdata_008A40CC) = {"[string \"", {}};

NFS_COPY_RDATA(0x008A40D8)
const uint32_t NFS_COPY_NAME(rdata_008A40D8) = 0x002e2e2eu;

NFS_COPY_RDATA(0x008A40DC)
const Rdata_008A40DC NFS_COPY_NAME(rdata_008A40DC) = {"table overflow", 0x00};

NFS_COPY_RDATA(0x008A40EC)
const Rdata_008A40EC NFS_COPY_NAME(rdata_008A40EC) = {
    "table index is NaN", 0x00
};

NFS_COPY_RDATA(0x008A4100)
const Rdata_008A4100 NFS_COPY_NAME(rdata_008A4100) = {"table index is nil", {}};

NFS_COPY_RDATA(0x008A4114)
const Rdata_008A4114 NFS_COPY_NAME(rdata_008A4114) = {
    "SPEEDTRAP_FLASHER_ICON", {}
};

NFS_COPY_RDATA(0x008A412C)
const Rdata_008A412C NFS_COPY_NAME(rdata_008A412C) = {"+%0.0f %s", {}};

NFS_COPY_RDATA(0x008A4138)
const Rdata_008A4138 NFS_COPY_NAME(rdata_008A4138) = {
    "speedtrap_speed", 0x4c, 0x75, 0x61, 0x00
};

NFS_COPY_RDATA(0x008A4158)
const Rdata_008A4158 NFS_COPY_NAME(rdata_008A4158) = {"=[C]", {}};

NFS_COPY_RDATA(0x008A4160)
const Rdata_008A4160 NFS_COPY_NAME(rdata_008A4160) = {"tail", {}};

NFS_COPY_RDATA(0x008A4168)
const Rdata_008A4168 NFS_COPY_NAME(rdata_008A4168) = {
    "=(tail call)", {0x00, 0x00, 0x00}
};

NFS_COPY_RDATA(0x008A4178)
const Rdata_008A4178 NFS_COPY_NAME(rdata_008A4178) = {"method", {}};

NFS_COPY_RDATA(0x008A4180)
const Rdata_008A4180 NFS_COPY_NAME(rdata_008A4180) = {"field", {}};

NFS_COPY_RDATA(0x008A4188)
const Rdata_008A4188 NFS_COPY_NAME(rdata_008A4188) = {"global", {}};

NFS_COPY_RDATA(0x008A4190)
const Rdata_008A4190 NFS_COPY_NAME(rdata_008A4190) = {"local", {}};

NFS_COPY_RDATA(0x008A4198)
const Rdata_008A4198 NFS_COPY_NAME(rdata_008A4198) = {
    "attempt to %s %s `%s' (a %s value)", {}
};

NFS_COPY_RDATA(0x008A41BC)
const Rdata_008A41BC NFS_COPY_NAME(rdata_008A41BC) = {
    "attempt to %s a %s value", {}
};

NFS_COPY_RDATA(0x008A41D8)
const Rdata_008A41D8 NFS_COPY_NAME(rdata_008A41D8) = "concatenate";

NFS_COPY_RDATA(0x008A41E4)
const Rdata_008A41E4 NFS_COPY_NAME(rdata_008A41E4) = {
    "perform arithmetic on", {}
};

NFS_COPY_RDATA(0x008A41FC)
const Rdata_008A41FC NFS_COPY_NAME(rdata_008A41FC) = {
    "call", {}, 0x61754c1bu, 0x00000000u
};

NFS_COPY_RDATA(0x008A420C)
const Rdata_008A420C NFS_COPY_NAME(rdata_008A420C) = {"index", {}};

NFS_COPY_RDATA(0x008A4214)
const Rdata_008A4214 NFS_COPY_NAME(rdata_008A4214) = {"loop in gettable", {}};

NFS_COPY_RDATA(0x008A4228)
const Rdata_008A4228 NFS_COPY_NAME(rdata_008A4228) = {"loop in settable", {}};

NFS_COPY_RDATA(0x008A423C)
const Rdata_008A423C NFS_COPY_NAME(rdata_008A423C) = {
    "`__pow' (`^' operator) is not a function", {}
};

NFS_COPY_RDATA(0x008A4268)
const Rdata_008A4268 NFS_COPY_NAME(rdata_008A4268) = {
    "AIRev", {}, {0x00, 0x6e, 0x00, 0x00, 0x00}
};

NFS_COPY_RDATA(0x008A4274)
const Rdata_008A4274 NFS_COPY_NAME(rdata_008A4274) = {"next", {}};

NFS_COPY_RDATA(0x008A427C)
const Rdata_008A427C NFS_COPY_NAME(rdata_008A427C) =
    "`for' step must be a number";

NFS_COPY_RDATA(0x008A4298)
const Rdata_008A4298 NFS_COPY_NAME(rdata_008A4298) = {
    "`for' limit must be a number", {}
};

NFS_COPY_RDATA(0x008A42B8)
const Rdata_008A42B8 NFS_COPY_NAME(rdata_008A42B8) = {
    "`for' initial value must be a number", {}
};

NFS_COPY_RDATA(0x008A42E0)
const Rdata_008A42E0 NFS_COPY_NAME(rdata_008A42E0) = {"LANGUAGE_", {}};

NFS_COPY_RDATA(0x008A42F4)
const Rdata_008A42F4 NFS_COPY_NAME(rdata_008A42F4) =
    "ERROR - Debug.ShowScreenMessage";

NFS_COPY_RDATA(0x008A4314)
const Rdata_008A4314 NFS_COPY_NAME(rdata_008A4314) = {"C stack overflow", {}};

NFS_COPY_RDATA(0x008A4328)
const Rdata_008A4328 NFS_COPY_NAME(rdata_008A4328) = {
    "string size overflow", {}, 0x00
};

NFS_COPY_RDATA(0x008A4340)
const Rdata_008A4340 NFS_COPY_NAME(rdata_008A4340) = {"%s:%d: %s", 0x00, 0x00};

NFS_COPY_RDATA(0x008A434C)
const Rdata_008A434C NFS_COPY_NAME(rdata_008A434C) = {
    "cannot yield a C function", 0x00, 0x00
};

NFS_COPY_RDATA(0x008A4368)
const Rdata_008A4368 NFS_COPY_NAME(rdata_008A4368) = {
    "attempt to yield across metamethod/C-call boundary", 0x00
};

NFS_COPY_RDATA(0x008A439C)
const Rdata_008A439C NFS_COPY_NAME(rdata_008A439C) = {
    "memory allocation error: block too big", 0x00
};

NFS_COPY_RDATA(0x008A43C4)
const Rdata_008A43C4 NFS_COPY_NAME(rdata_008A43C4) = {
    "invalid key for `next'", 0x00
};

NFS_COPY_RDATA(0x008A43DC)
const Rdata_008A43DC NFS_COPY_NAME(rdata_008A43DC) = {"__call", {}};

NFS_COPY_RDATA(0x008A43E4)
const Rdata_008A43E4 NFS_COPY_NAME(rdata_008A43E4) = {"__concat", {}};

NFS_COPY_RDATA(0x008A43F0)
const Rdata_008A43F0 NFS_COPY_NAME(rdata_008A43F0) = {"__le", {}};

NFS_COPY_RDATA(0x008A43F8)
const Rdata_008A43F8 NFS_COPY_NAME(rdata_008A43F8) = {"__lt", {}};

NFS_COPY_RDATA(0x008A4400)
const Rdata_008A4400 NFS_COPY_NAME(rdata_008A4400) = {"__unm", {}};

NFS_COPY_RDATA(0x008A4408)
const Rdata_008A4408 NFS_COPY_NAME(rdata_008A4408) = {"__pow", {}};

NFS_COPY_RDATA(0x008A4410)
const Rdata_008A4410 NFS_COPY_NAME(rdata_008A4410) = {"__div", {}};

NFS_COPY_RDATA(0x008A4418)
const Rdata_008A4418 NFS_COPY_NAME(rdata_008A4418) = {"__mul", {}};

NFS_COPY_RDATA(0x008A4420)
const Rdata_008A4420 NFS_COPY_NAME(rdata_008A4420) = {"__sub", {}};

NFS_COPY_RDATA(0x008A4428)
const Rdata_008A4428 NFS_COPY_NAME(rdata_008A4428) = {"__add", {}, 0x00};

NFS_COPY_RDATA(0x008A4430)
const Rdata_008A4430 NFS_COPY_NAME(rdata_008A4430) = {"__eq", {}, 0x00};

NFS_COPY_RDATA(0x008A4438)
const Rdata_008A4438 NFS_COPY_NAME(rdata_008A4438) = {"__mode", {}};

NFS_COPY_RDATA(0x008A4440)
const Rdata_008A4440 NFS_COPY_NAME(rdata_008A4440) = {"__gc", {}, 0x00};

NFS_COPY_RDATA(0x008A4448)
const Rdata_008A4448 NFS_COPY_NAME(rdata_008A4448) = {"__newindex", 0x00};

NFS_COPY_RDATA(0x008A4454)
const Rdata_008A4454 NFS_COPY_NAME(rdata_008A4454) = {
    "__index",
    {
        rdata_008A4454_ref, rdata_008A4448_ref, rdata_008A4440_ref,
        rdata_008A4438_ref, rdata_008A4430_ref, rdata_008A4428_ref,
        rdata_008A4420_ref, rdata_008A4418_ref, rdata_008A4410_ref,
        rdata_008A4408_ref, rdata_008A4400_ref, rdata_008A43F8_ref,
        rdata_008A43F0_ref, rdata_008A43E4_ref, rdata_008A43DC_ref
    }
};

NFS_COPY_RDATA(0x008A4498)
const Rdata_008A4498 NFS_COPY_NAME(rdata_008A4498) = {
    "unexpected end of file in %s", {0x00, 0x00}, 0x00
};

NFS_COPY_RDATA(0x008A44B8)
const Rdata_008A44B8 NFS_COPY_NAME(rdata_008A44B8) = {
    "bad integer in %s", 0x00, 0x00
};

NFS_COPY_RDATA(0x008A44CC)
const Rdata_008A44CC NFS_COPY_NAME(rdata_008A44CC) = {
    "bad nupvalues in %s: read %d; expected %d", 0x00, 0x00
};

NFS_COPY_RDATA(0x008A44F8)
const Rdata_008A44F8 NFS_COPY_NAME(rdata_008A44F8) = {
    "bad constant type (%d) in %s", {0x00, 0x00}, 0x00
};

NFS_COPY_RDATA(0x008A4518)
const Rdata_008A4518 NFS_COPY_NAME(rdata_008A4518) = "bad signature in %s";

NFS_COPY_RDATA(0x008A452C)
const Rdata_008A452C NFS_COPY_NAME(rdata_008A452C) = {
    "virtual machine mismatch in %s: size of %s is %d but read %d",
    {0x00, 0x00}, 0x00
};

NFS_COPY_RDATA(0x008A4594)
const Rdata_008A4594 NFS_COPY_NAME(rdata_008A4594) = "Instruction";

NFS_COPY_RDATA(0x008A45A0)
const Rdata_008A45A0 NFS_COPY_NAME(rdata_008A45A0) = {
    "size_t", {}, {0x69, 0x6e, 0x74}, 0x00
};

NFS_COPY_RDATA(0x008A45AC)
const Rdata_008A45AC NFS_COPY_NAME(rdata_008A45AC) =
    "%s too old: read version %d.%d; expected at least %d.%d";

NFS_COPY_RDATA(0x008A45E4)
const Rdata_008A45E4 NFS_COPY_NAME(rdata_008A45E4) = {
    "%s too new: read version %d.%d; expected at most %d.%d", 0x00
};

NFS_COPY_RDATA(0x008A461C)
const Rdata_008A461C NFS_COPY_NAME(rdata_008A461C) = {"%.14g", {}, 0x00};

NFS_COPY_RDATA(0x008A4624)
const Rdata_008A4624 NFS_COPY_NAME(rdata_008A4624) = {
    "value for `lua_getinfo' is not a function", 0x00, 0x00
};

NFS_COPY_RDATA(0x008A4650)
const Rdata_008A4650 NFS_COPY_NAME(rdata_008A4650) = "error in error handling";

NFS_COPY_RDATA(0x008A4668)
const Rdata_008A4668 NFS_COPY_NAME(rdata_008A4668) = {"not enough memory", {}};

NFS_COPY_RDATA(0x008A467C)
const Rdata_008A467C NFS_COPY_NAME(rdata_008A467C) = {
    "cannot resume non-suspended coroutine", {}
};

NFS_COPY_RDATA(0x008A46A4)
const Rdata_008A46A4 NFS_COPY_NAME(rdata_008A46A4) = {
    "cannot resume dead coroutine", {}, 0x00
};

NFS_COPY_RDATA(0x008A46C4)
const Rdata_008A46C4 NFS_COPY_NAME(rdata_008A46C4) = {"bad code in %s", 0x00};

NFS_COPY_RDATA(0x008A46D4)
const Rdata_008A46D4 NFS_COPY_NAME(rdata_008A46D4) = {
    "binary string", {}, 0x00
};

NFS_COPY_RDATA(0x008A46E4)
const Rdata_008A46E4 NFS_COPY_NAME(rdata_008A46E4) = {
    "%s:%d: ", 0x53, {0x6e, 0x6c}, 0x00
};

NFS_COPY_RDATA(0x008A46F0)
const Rdata_008A46F0 NFS_COPY_NAME(rdata_008A46F0) = {
    "stack overflow (%s)", {0x6b, 0x00, 0x00, 0x00}
};

NFS_COPY_RDATA(0x008A4708)
const Rdata_008A4708 NFS_COPY_NAME(rdata_008A4708) = {
    "cannot read %s: %s", 0x00, 0x25, {0x73, 0x0a}, 0x00
};

NFS_COPY_RDATA(0x008A4720)
const Rdata_008A4720 NFS_COPY_NAME(rdata_008A4720) = {"_ALERT", {}};

NFS_COPY_RDATA(0x008A4728)
const Rdata_008A4728 NFS_COPY_NAME(rdata_008A4728) = {"%08X", {}};

NFS_COPY_RDATA(0x008A4730)
const Rdata_008A4730 NFS_COPY_NAME(rdata_008A4730) = {"%.2f", {}};

NFS_COPY_RDATA(0x008A4738)
const Rdata_008A4738 NFS_COPY_NAME(rdata_008A4738) = {"true", {}};

NFS_COPY_RDATA(0x008A4740)
const Rdata_008A4740 NFS_COPY_NAME(rdata_008A4740) = {"false", {}};

NFS_COPY_RDATA(0x008A4748)
const Rdata_008A4748 NFS_COPY_NAME(rdata_008A4748) = {"%d/-%d", 0x00};

NFS_COPY_RDATA(0x008A4770)
const Rdata_008A4770 NFS_COPY_NAME(rdata_008A4770) = {
    "bad argument #%d to `%s' (%s)", 0x00, 0x00
};

NFS_COPY_RDATA(0x008A4790)
const Rdata_008A4790 NFS_COPY_NAME(rdata_008A4790) = {
    "calling `%s' on bad self (%s)", 0x00, 0x00
};

NFS_COPY_RDATA(0x008A47B0)
const Rdata_008A47B0 NFS_COPY_NAME(rdata_008A47B0) = "%s expected, got %s";

NFS_COPY_RDATA(0x008A47C4)
const Rdata_008A47C4 NFS_COPY_NAME(rdata_008A47C4) = {"value expected", {}};

NFS_COPY_RDATA(0x008A47D4)
const Rdata_008A47D4 NFS_COPY_NAME(rdata_008A47D4) = {
    "GRuntimeInstance expected", {}
};

NFS_COPY_RDATA(0x008A481C)
const Rdata_008A481C NFS_COPY_NAME(rdata_008A481C) = {"=stdin", {}};

NFS_COPY_RDATA(0x008A4824)
const Rdata_008A4824 NFS_COPY_NAME(rdata_008A4824) = {"Attrib::StringKey", {}};

NFS_COPY_RDATA(0x008A4838)
const Rdata_008A4838 NFS_COPY_NAME(rdata_008A4838) = "Attrib::RefSpec";

NFS_COPY_RDATA(0x008A4848)
const Rdata_008A4848 NFS_COPY_NAME(rdata_008A4848) = {
    "EA::Reflection::Text", {}
};

NFS_COPY_RDATA(0x008A4860)
const Rdata_008A4860 NFS_COPY_NAME(rdata_008A4860) = {
    "EA::Reflection::Bool", {}
};

NFS_COPY_RDATA(0x008A4878)
const Rdata_008A4878 NFS_COPY_NAME(rdata_008A4878) = {
    "EA::Reflection::Char", {}
};

NFS_COPY_RDATA(0x008A4890)
const Rdata_008A4890 NFS_COPY_NAME(rdata_008A4890) = {
    "EA::Reflection::UInt8", {}
};

NFS_COPY_RDATA(0x008A48A8)
const Rdata_008A48A8 NFS_COPY_NAME(rdata_008A48A8) = {
    "EA::Reflection::UInt16", {}
};

NFS_COPY_RDATA(0x008A48C0)
const Rdata_008A48C0 NFS_COPY_NAME(rdata_008A48C0) = {
    "EA::Reflection::UInt32", {}
};

NFS_COPY_RDATA(0x008A48D8)
const Rdata_008A48D8 NFS_COPY_NAME(rdata_008A48D8) = {
    "EA::Reflection::UInt64", {}
};

NFS_COPY_RDATA(0x008A48F0)
const Rdata_008A48F0 NFS_COPY_NAME(rdata_008A48F0) = {
    "EA::Reflection::Int8", {}
};

NFS_COPY_RDATA(0x008A4908)
const Rdata_008A4908 NFS_COPY_NAME(rdata_008A4908) = {
    "EA::Reflection::Int16", {}
};

NFS_COPY_RDATA(0x008A4920)
const Rdata_008A4920 NFS_COPY_NAME(rdata_008A4920) = {
    "EA::Reflection::Int32", {}
};

NFS_COPY_RDATA(0x008A4938)
const Rdata_008A4938 NFS_COPY_NAME(rdata_008A4938) = {
    "EA::Reflection::Int64", {}
};

NFS_COPY_RDATA(0x008A4950)
const Rdata_008A4950 NFS_COPY_NAME(rdata_008A4950) = {
    "EA::Reflection::Double", {}
};

NFS_COPY_RDATA(0x008A4968)
const Rdata_008A4968 NFS_COPY_NAME(rdata_008A4968) = {
    "EA::Reflection::Float", {}, 0x00
};

NFS_COPY_RDATA(0x008A4980)
const Rdata_008A4980 NFS_COPY_NAME(rdata_008A4980) = {
    "CalculateRanking", {}, 0x00
};

NFS_COPY_RDATA(0x008A4994)
const Rdata_008A4994 NFS_COPY_NAME(rdata_008A4994) = {
    "PreventPlayerBeingBusted", {}, 0x00
};

NFS_COPY_RDATA(0x008A49B0)
const Rdata_008A49B0 NFS_COPY_NAME(rdata_008A49B0) = {
    "ShowLosingPostRaceScreen", {}, 0x00
};

NFS_COPY_RDATA(0x008A49CC)
const Rdata_008A49CC NFS_COPY_NAME(rdata_008A49CC) = {
    "ShowWinningPostRaceScreen", {}, 0x00
};

NFS_COPY_RDATA(0x008A49E8)
const Rdata_008A49E8 NFS_COPY_NAME(rdata_008A49E8) = {"SetWorldHeat", {}, 0x00};

NFS_COPY_RDATA(0x008A49F8)
const Rdata_008A49F8 NFS_COPY_NAME(rdata_008A49F8) = {"SetHasRapSheet", 0x00};

NFS_COPY_RDATA(0x008A4A08)
const Rdata_008A4A08 NFS_COPY_NAME(rdata_008A4A08) = {
    "IsSplitScreen", {}, 0x00
};

NFS_COPY_RDATA(0x008A4A18)
const Rdata_008A4A18 NFS_COPY_NAME(rdata_008A4A18) = {"IsCareerMode", {}, 0x00};

NFS_COPY_RDATA(0x008A4A28)
const Rdata_008A4A28 NFS_COPY_NAME(rdata_008A4A28) = "ReloadWorld";

NFS_COPY_RDATA(0x008A4A34)
const Rdata_008A4A34 NFS_COPY_NAME(rdata_008A4A34) = "SetCurrentTimeOfDay";

NFS_COPY_RDATA(0x008A4A48)
const Rdata_008A4A48 NFS_COPY_NAME(rdata_008A4A48) = {
    "DoZoneMenuAction", {}, 0x00
};

NFS_COPY_RDATA(0x008A4A5C)
const Rdata_008A4A5C NFS_COPY_NAME(rdata_008A4A5C) = {
    "DoSafeHouseIntro", {}, 0x00
};

NFS_COPY_RDATA(0x008A4A70)
const Rdata_008A4A70 NFS_COPY_NAME(rdata_008A4A70) = {"PlayTutorial", {}, 0x00};

NFS_COPY_RDATA(0x008A4A80)
const Rdata_008A4A80 NFS_COPY_NAME(rdata_008A4A80) = {"IntroduceRival", 0x00};

NFS_COPY_RDATA(0x008A4A90)
const Rdata_008A4A90 NFS_COPY_NAME(rdata_008A4A90) = {"Fade", {}, 0x00};

NFS_COPY_RDATA(0x008A4A98)
const Rdata_008A4A98 NFS_COPY_NAME(rdata_008A4A98) = "SetChanceOfRain";

NFS_COPY_RDATA(0x008A4AA8)
const Rdata_008A4AA8 NFS_COPY_NAME(rdata_008A4AA8) = "SkipCareerIntro";

NFS_COPY_RDATA(0x008A4AB8)
const Rdata_008A4AB8 NFS_COPY_NAME(rdata_008A4AB8) = {
    "NotifyActivityFinsihed", 0x00
};

NFS_COPY_RDATA(0x008A4AD0)
const Rdata_008A4AD0 NFS_COPY_NAME(rdata_008A4AD0) = {"Assert", 0x00};

NFS_COPY_RDATA(0x008A4AD8)
const Rdata_008A4AD8 NFS_COPY_NAME(rdata_008A4AD8) = {
    "NavigatePlayerTo", {}, 0x00
};

NFS_COPY_RDATA(0x008A4AEC)
const Rdata_008A4AEC NFS_COPY_NAME(rdata_008A4AEC) = "ShowGPS";

NFS_COPY_RDATA(0x008A4AF4)
const Rdata_008A4AF4 NFS_COPY_NAME(rdata_008A4AF4) = {"KillTimer", {}, 0x00};

NFS_COPY_RDATA(0x008A4B00)
const Rdata_008A4B00 NFS_COPY_NAME(rdata_008A4B00) = {"SetTimer", {}, 0x00};

NFS_COPY_RDATA(0x008A4B0C)
const Rdata_008A4B0C NFS_COPY_NAME(rdata_008A4B0C) = {"IsPlayer", {}, 0x00};

NFS_COPY_RDATA(0x008A4B18)
const Rdata_008A4B18 NFS_COPY_NAME(rdata_008A4B18) = "JumpToSafeHouse";

NFS_COPY_RDATA(0x008A4B28)
const Rdata_008A4B28 NFS_COPY_NAME(rdata_008A4B28) = "AbandonRace";

NFS_COPY_RDATA(0x008A4B34)
const Rdata_008A4B34 NFS_COPY_NAME(rdata_008A4B34) = {"JumpToCarLot", {}, 0x00};

NFS_COPY_RDATA(0x008A4B44)
const Rdata_008A4B44 NFS_COPY_NAME(rdata_008A4B44) = {
    "AwardPlayerBounty", {}, 0x00
};

NFS_COPY_RDATA(0x008A4B58)
const Rdata_008A4B58 NFS_COPY_NAME(rdata_008A4B58) = "GetPlayerBounty";

NFS_COPY_RDATA(0x008A4B68)
const Rdata_008A4B68 NFS_COPY_NAME(rdata_008A4B68) = {
    "SetHasBeenWon", {}, 0x00
};

NFS_COPY_RDATA(0x008A4B78)
const Rdata_008A4B78 NFS_COPY_NAME(rdata_008A4B78) = {
    "NotifyScriptWhenLoaded", 0x00
};

NFS_COPY_RDATA(0x008A4B90)
const Rdata_008A4B90 NFS_COPY_NAME(rdata_008A4B90) = {
    "EnableBinBarriers", {}, 0x00
};

NFS_COPY_RDATA(0x008A4BA4)
const Rdata_008A4BA4 NFS_COPY_NAME(rdata_008A4BA4) = "DisableBarriers";

NFS_COPY_RDATA(0x008A4BB4)
const Rdata_008A4BB4 NFS_COPY_NAME(rdata_008A4BB4) = "SetTaskTime";

NFS_COPY_RDATA(0x008A4BC0)
const Rdata_008A4BC0 NFS_COPY_NAME(rdata_008A4BC0) = {
    "SetActivelyRacing", {}, 0x00
};

NFS_COPY_RDATA(0x008A4BD4)
const Rdata_008A4BD4 NFS_COPY_NAME(rdata_008A4BD4) = {"AwardBonusTime", 0x00};

NFS_COPY_RDATA(0x008A4BE4)
const Rdata_008A4BE4 NFS_COPY_NAME(rdata_008A4BE4) = {
    "EnterSuddenDeath", {}, 0x00
};

NFS_COPY_RDATA(0x008A4BF8)
const Rdata_008A4BF8 NFS_COPY_NAME(rdata_008A4BF8) = {"SetIsLoading", {}, 0x00};

NFS_COPY_RDATA(0x008A4C08)
const Rdata_008A4C08 NFS_COPY_NAME(rdata_008A4C08) = {"SetRoaming", 0x00};

NFS_COPY_RDATA(0x008A4C14)
const Rdata_008A4C14 NFS_COPY_NAME(rdata_008A4C14) = {
    "SetNextCheckpointPos", {}, 0x00
};

NFS_COPY_RDATA(0x008A4C2C)
const Rdata_008A4C2C NFS_COPY_NAME(rdata_008A4C2C) = {
    "AddCheckpoint", {}, 0x00
};

NFS_COPY_RDATA(0x008A4C3C)
const Rdata_008A4C3C NFS_COPY_NAME(rdata_008A4C3C) = {
    "ClearCheckpoints", {}, 0x00
};

NFS_COPY_RDATA(0x008A4C50)
const Rdata_008A4C50 NFS_COPY_NAME(rdata_008A4C50) = {
    "AddSpeedTrapToMap", {}, 0x00
};

NFS_COPY_RDATA(0x008A4C64)
const Rdata_008A4C64 NFS_COPY_NAME(rdata_008A4C64) = {
    "AddAvailableEventToMap", 0x00
};

NFS_COPY_RDATA(0x008A4C7C)
const Rdata_008A4C7C NFS_COPY_NAME(rdata_008A4C7C) = {"AddRacer", {}, 0x00};

NFS_COPY_RDATA(0x008A4C88)
const Rdata_008A4C88 NFS_COPY_NAME(rdata_008A4C88) = "ClearRacers";

NFS_COPY_RDATA(0x008A4C94)
const Rdata_008A4C94 NFS_COPY_NAME(rdata_008A4C94) = {"RaceStatus", {}};

NFS_COPY_RDATA(0x008A4CA0)
const Rdata_008A4CA0 NFS_COPY_NAME(rdata_008A4CA0) = {"Platform", {}, 0x00};

NFS_COPY_RDATA(0x008A4CAC)
const Rdata_008A4CAC NFS_COPY_NAME(rdata_008A4CAC) = {"IsNextGen", {}, 0x00};

NFS_COPY_RDATA(0x008A4CB8)
const Rdata_008A4CB8 NFS_COPY_NAME(rdata_008A4CB8) = {"DoSpecialSetup", 0x00};

NFS_COPY_RDATA(0x008A4CC8)
const Rdata_008A4CC8 NFS_COPY_NAME(rdata_008A4CC8) = {
    "AllowEngageSafehouse", {}, 0x00
};

NFS_COPY_RDATA(0x008A4CE0)
const Rdata_008A4CE0 NFS_COPY_NAME(rdata_008A4CE0) = {"AllowMenuGates", 0x00};

NFS_COPY_RDATA(0x008A4CF0)
const Rdata_008A4CF0 NFS_COPY_NAME(rdata_008A4CF0) = {
    "AllowEngageEvents", {}, 0x00
};

NFS_COPY_RDATA(0x008A4D04)
const Rdata_008A4D04 NFS_COPY_NAME(rdata_008A4D04) = {"SimableAngle", {}, 0x00};

NFS_COPY_RDATA(0x008A4D14)
const Rdata_008A4D14 NFS_COPY_NAME(rdata_008A4D14) = "SimableDistance";

NFS_COPY_RDATA(0x008A4D24)
const Rdata_008A4D24 NFS_COPY_NAME(rdata_008A4D24) = "AllHumanPlayersDone";

NFS_COPY_RDATA(0x008A4D38)
const Rdata_008A4D38 NFS_COPY_NAME(rdata_008A4D38) = {
    "AllRacersDone", {}, 0x00
};

NFS_COPY_RDATA(0x008A4D48)
const Rdata_008A4D48 NFS_COPY_NAME(rdata_008A4D48) = {"IsLANGame", {}, 0x00};

NFS_COPY_RDATA(0x008A4D54)
const Rdata_008A4D54 NFS_COPY_NAME(rdata_008A4D54) = {"IsOnlineGame", {}, 0x00};

NFS_COPY_RDATA(0x008A4D64)
const Rdata_008A4D64 NFS_COPY_NAME(rdata_008A4D64) = {"IsRaceUnlocked", 0x00};

NFS_COPY_RDATA(0x008A4D74)
const Rdata_008A4D74 NFS_COPY_NAME(rdata_008A4D74) = "IsRaceCompleted";

NFS_COPY_RDATA(0x008A4D84)
const Rdata_008A4D84 NFS_COPY_NAME(rdata_008A4D84) = {
    "PlayerIsLocal", {}, 0x00
};

NFS_COPY_RDATA(0x008A4D94)
const Rdata_008A4D94 NFS_COPY_NAME(rdata_008A4D94) = {"RacerIsHuman", {}, 0x00};

NFS_COPY_RDATA(0x008A4DA4)
const Rdata_008A4DA4 NFS_COPY_NAME(rdata_008A4DA4) = {
    "GetSimableSpeedKmh", 0x00
};

NFS_COPY_RDATA(0x008A4DB8)
const Rdata_008A4DB8 NFS_COPY_NAME(rdata_008A4DB8) = {"GetNumRacers", {}, 0x00};

NFS_COPY_RDATA(0x008A4DC8)
const Rdata_008A4DC8 NFS_COPY_NAME(rdata_008A4DC8) = {
    "GetRacerCharacter", {}, 0x00
};

NFS_COPY_RDATA(0x008A4DDC)
const Rdata_008A4DDC NFS_COPY_NAME(rdata_008A4DDC) = {
    "GetPlayerElement", {}, 0x00
};

NFS_COPY_RDATA(0x008A4DF0)
const Rdata_008A4DF0 NFS_COPY_NAME(rdata_008A4DF0) = "GetRacerElement";

NFS_COPY_RDATA(0x008A4E00)
const Rdata_008A4E00 NFS_COPY_NAME(rdata_008A4E00) = {
    "GetRacerIndex", {}, 0x00
};

NFS_COPY_RDATA(0x008A4E10)
const Rdata_008A4E10 NFS_COPY_NAME(rdata_008A4E10) = {"GetSimTime", 0x00};

NFS_COPY_RDATA(0x008A4E1C)
const Rdata_008A4E1C NFS_COPY_NAME(rdata_008A4E1C) = {
    "IsActiveMenuGate", {}, 0x00
};

NFS_COPY_RDATA(0x008A4E30)
const Rdata_008A4E30 NFS_COPY_NAME(rdata_008A4E30) = {
    "IsActiveSpeedTrap", {}, 0x00
};

NFS_COPY_RDATA(0x008A4E44)
const Rdata_008A4E44 NFS_COPY_NAME(rdata_008A4E44) = {
    "DoSpecialFinalization", {}, 0x00
};

NFS_COPY_RDATA(0x008A4E5C)
const Rdata_008A4E5C NFS_COPY_NAME(rdata_008A4E5C) = "WarpToMarkerWhenRoaming";

NFS_COPY_RDATA(0x008A4E74)
const Rdata_008A4E74 NFS_COPY_NAME(rdata_008A4E74) = "HideTriggerIcon";

NFS_COPY_RDATA(0x008A4E84)
const Rdata_008A4E84 NFS_COPY_NAME(rdata_008A4E84) = "ShowTriggerIcon";

NFS_COPY_RDATA(0x008A4E94)
const Rdata_008A4E94 NFS_COPY_NAME(rdata_008A4E94) = "ResetCopsForRestart";

NFS_COPY_RDATA(0x008A4EA8)
const Rdata_008A4EA8 NFS_COPY_NAME(rdata_008A4EA8) = "NotifyCountdownDone";

NFS_COPY_RDATA(0x008A4EBC)
const Rdata_008A4EBC NFS_COPY_NAME(rdata_008A4EBC) = {"UnlockRace", 0x00};

NFS_COPY_RDATA(0x008A4EC8)
const Rdata_008A4EC8 NFS_COPY_NAME(rdata_008A4EC8) = {
    "ChallengeCompleted", 0x00
};

NFS_COPY_RDATA(0x008A4EDC)
const Rdata_008A4EDC NFS_COPY_NAME(rdata_008A4EDC) = "AwardPoints";

NFS_COPY_RDATA(0x008A4EE8)
const Rdata_008A4EE8 NFS_COPY_NAME(rdata_008A4EE8) = {"AwardCash", {}, 0x00};

NFS_COPY_RDATA(0x008A4EF4)
const Rdata_008A4EF4 NFS_COPY_NAME(rdata_008A4EF4) = {
    "ShowPauseMenu", {}, 0x00
};

NFS_COPY_RDATA(0x008A4F04)
const Rdata_008A4F04 NFS_COPY_NAME(rdata_008A4F04) = {
    "SetAllStaging", {}, 0x00
};

NFS_COPY_RDATA(0x008A4F14)
const Rdata_008A4F14 NFS_COPY_NAME(rdata_008A4F14) = {"JackKnife", {}, 0x00};

NFS_COPY_RDATA(0x008A4F20)
const Rdata_008A4F20 NFS_COPY_NAME(rdata_008A4F20) = {
    "SendCharacterStimulus", {}, 0x00
};

NFS_COPY_RDATA(0x008A4F38)
const Rdata_008A4F38 NFS_COPY_NAME(rdata_008A4F38) = {
    "UnspawnCharacter", {}, 0x00
};

NFS_COPY_RDATA(0x008A4F4C)
const Rdata_008A4F4C NFS_COPY_NAME(rdata_008A4F4C) = {"SpawnCharacter", 0x00};

NFS_COPY_RDATA(0x008A4F5C)
const Rdata_008A4F5C NFS_COPY_NAME(rdata_008A4F5C) = {"SpawnCop", {}, 0x00};

NFS_COPY_RDATA(0x008A4F68)
const Rdata_008A4F68 NFS_COPY_NAME(rdata_008A4F68) = "SetTrafficSpeed";

NFS_COPY_RDATA(0x008A4F78)
const Rdata_008A4F78 NFS_COPY_NAME(rdata_008A4F78) = "HideRaceOverSummary";

NFS_COPY_RDATA(0x008A4F8C)
const Rdata_008A4F8C NFS_COPY_NAME(rdata_008A4F8C) = "ShowRaceOverSummary";

NFS_COPY_RDATA(0x008A4FA0)
const Rdata_008A4FA0 NFS_COPY_NAME(rdata_008A4FA0) = {"ExitGateZone", {}, 0x00};

NFS_COPY_RDATA(0x008A4FB0)
const Rdata_008A4FB0 NFS_COPY_NAME(rdata_008A4FB0) = {
    "EnterGateZone", {}, 0x00
};

NFS_COPY_RDATA(0x008A4FC0)
const Rdata_008A4FC0 NFS_COPY_NAME(rdata_008A4FC0) = {
    "ExitEngagableTrigger", {}, 0x00
};

NFS_COPY_RDATA(0x008A4FD8)
const Rdata_008A4FD8 NFS_COPY_NAME(rdata_008A4FD8) = {
    "EnterEngagableTrigger", {}, 0x00
};

NFS_COPY_RDATA(0x008A4FF0)
const Rdata_008A4FF0 NFS_COPY_NAME(rdata_008A4FF0) = {
    "ForcePursuitStart", {}, 0x00
};

NFS_COPY_RDATA(0x008A5004)
const Rdata_008A5004 NFS_COPY_NAME(rdata_008A5004) = "NoNewPursuitsOrCops";

NFS_COPY_RDATA(0x008A5018)
const Rdata_008A5018 NFS_COPY_NAME(rdata_008A5018) = {"SetCopsEnabled", 0x00};

NFS_COPY_RDATA(0x008A5028)
const Rdata_008A5028 NFS_COPY_NAME(rdata_008A5028) = {
    "ShowOnlinePostRaceScreen", {}, 0x00
};

NFS_COPY_RDATA(0x008A5044)
const Rdata_008A5044 NFS_COPY_NAME(rdata_008A5044) = {
    "EnterPostRaceFlow", {}, 0x00
};

NFS_COPY_RDATA(0x008A5058)
const Rdata_008A5058 NFS_COPY_NAME(rdata_008A5058) = {
    "RestoreStartPositions", {}, 0x00
};

NFS_COPY_RDATA(0x008A5070)
const Rdata_008A5070 NFS_COPY_NAME(rdata_008A5070) = {
    "SaveStartPositions", 0x00
};

NFS_COPY_RDATA(0x008A5084)
const Rdata_008A5084 NFS_COPY_NAME(rdata_008A5084) = "StartRaceTimers";

NFS_COPY_RDATA(0x008A5094)
const Rdata_008A5094 NFS_COPY_NAME(rdata_008A5094) = {"StartRace", {}, 0x00};

NFS_COPY_RDATA(0x008A50A0)
const Rdata_008A50A0 NFS_COPY_NAME(rdata_008A50A0) = "SetRaceActivity";

NFS_COPY_RDATA(0x008A50B0)
const Rdata_008A50B0 NFS_COPY_NAME(rdata_008A50B0) = {
    "NotifyRaceFinished", 0x00
};

NFS_COPY_RDATA(0x008A50C4)
const Rdata_008A50C4 NFS_COPY_NAME(rdata_008A50C4) = {
    "NotifyLapFinished", {}, 0x00
};

NFS_COPY_RDATA(0x008A50D8)
const Rdata_008A50D8 NFS_COPY_NAME(rdata_008A50D8) = "NotifyCheckpointReached";

NFS_COPY_RDATA(0x008A50F0)
const Rdata_008A50F0 NFS_COPY_NAME(rdata_008A50F0) = {
    "NotifySpeedTrapTriggered", {}, 0x00
};

NFS_COPY_RDATA(0x008A510C)
const Rdata_008A510C NFS_COPY_NAME(rdata_008A510C) = "NotifyRacePlacement";

NFS_COPY_RDATA(0x008A5120)
const Rdata_008A5120 NFS_COPY_NAME(rdata_008A5120) = {"TotalRacer", 0x00};

NFS_COPY_RDATA(0x008A512C)
const Rdata_008A512C NFS_COPY_NAME(rdata_008A512C) = {
    "KnockoutRacer", {}, 0x00
};

NFS_COPY_RDATA(0x008A513C)
const Rdata_008A513C NFS_COPY_NAME(rdata_008A513C) = {
    "SetRacerLapsLeft", {}, 0x00
};

NFS_COPY_RDATA(0x008A5150)
const Rdata_008A5150 NFS_COPY_NAME(rdata_008A5150) = {"SetRacerGoal", {}, 0x00};

NFS_COPY_RDATA(0x008A5160)
const Rdata_008A5160 NFS_COPY_NAME(rdata_008A5160) = {
    "SetPlayerStartPosition", 0x00
};

NFS_COPY_RDATA(0x008A5178)
const Rdata_008A5178 NFS_COPY_NAME(rdata_008A5178) = {"ResetTrigger", {}, 0x00};

NFS_COPY_RDATA(0x008A5188)
const Rdata_008A5188 NFS_COPY_NAME(rdata_008A5188) = "WarpPlayerToTrigger";

NFS_COPY_RDATA(0x008A519C)
const Rdata_008A519C NFS_COPY_NAME(rdata_008A519C) = {"InitRacers", 0x00};

NFS_COPY_RDATA(0x008A51A8)
const Rdata_008A51A8 NFS_COPY_NAME(rdata_008A51A8) = {"ForceAIControl", 0x00};

NFS_COPY_RDATA(0x008A51B8)
const Rdata_008A51B8 NFS_COPY_NAME(rdata_008A51B8) = {"ClearAIControl", 0x00};

NFS_COPY_RDATA(0x008A51C8)
const Rdata_008A51C8 NFS_COPY_NAME(rdata_008A51C8) = {
    "ChallengeComplete", {}, 0x00
};

NFS_COPY_RDATA(0x008A51DC)
const Rdata_008A51DC NFS_COPY_NAME(rdata_008A51DC) = {
    "DetachCameraFromRacer", {}, 0x00
};

NFS_COPY_RDATA(0x008A51F4)
const Rdata_008A51F4 NFS_COPY_NAME(rdata_008A51F4) = {"BlowEngine", {}};

NFS_COPY_RDATA(0x008A5200)
const Rdata_008A5200 NFS_COPY_NAME(rdata_008A5200) = {"Game", {}, 0x00};

NFS_COPY_RDATA(0x008A5208)
const Rdata_008A5208 NFS_COPY_NAME(rdata_008A5208) = {"SabotageEngine", 0x00};

NFS_COPY_RDATA(0x008A5218)
const Rdata_008A5218 NFS_COPY_NAME(rdata_008A5218) = {
    "ShowTimeExtension", {}, {0x48, 0x55, 0x44}, 0x00
};

NFS_COPY_RDATA(0x008A5230)
const Rdata_008A5230 NFS_COPY_NAME(rdata_008A5230) = "ShowMessage";

NFS_COPY_RDATA(0x008A523C)
const Rdata_008A523C NFS_COPY_NAME(rdata_008A523C) = {
    "StorePursuitRepForFE", {}
};

NFS_COPY_RDATA(0x008A5254)
const Rdata_008A5254 NFS_COPY_NAME(rdata_008A5254) = {"Demo", {}, 0x00};

NFS_COPY_RDATA(0x008A525C)
const Rdata_008A525C NFS_COPY_NAME(rdata_008A525C) = {
    "SetRaceCompleteForFE", {}, 0x00
};

NFS_COPY_RDATA(0x008A5274)
const Rdata_008A5274 NFS_COPY_NAME(rdata_008A5274) = {
    "ShowScreenMessage", {}, 0x00
};

NFS_COPY_RDATA(0x008A5288)
const Rdata_008A5288 NFS_COPY_NAME(rdata_008A5288) = {
    "PrintInstance", {}, 0x00
};

NFS_COPY_RDATA(0x008A5298)
const Rdata_008A5298 NFS_COPY_NAME(rdata_008A5298) = {"Print", {}, 0x00};

NFS_COPY_RDATA(0x008A52A0)
const Rdata_008A52A0 NFS_COPY_NAME(rdata_008A52A0) = {
    "PlayHackE3FMV", {}, {0x4e, 0x49, 0x53}, 0x00
};

NFS_COPY_RDATA(0x008A52B4)
const Rdata_008A52B4 NFS_COPY_NAME(rdata_008A52B4) = {"Play", {}};

NFS_COPY_RDATA(0x008A52BC)
const Rdata_008A52BC NFS_COPY_NAME(rdata_008A52BC) = {"Camera", 0x00};

NFS_COPY_RDATA(0x008A52C4)
const Rdata_008A52C4 NFS_COPY_NAME(rdata_008A52C4) = {"SetGenericCamera", {}};

NFS_COPY_RDATA(0x008A52D8)
const Rdata_008A52D8 NFS_COPY_NAME(rdata_008A52D8) = {"Math", {}, 0x00};

NFS_COPY_RDATA(0x008A52E0)
const Rdata_008A52E0 NFS_COPY_NAME(rdata_008A52E0) = {"RandomInt", {}, 0x00};

NFS_COPY_RDATA(0x008A52EC)
const Rdata_008A52EC NFS_COPY_NAME(rdata_008A52EC) = {
    "GetNumRacesWon", {}, {0x42, 0x69, 0x6e}, 0x00
};

NFS_COPY_RDATA(0x008A5300)
const Rdata_008A5300 NFS_COPY_NAME(rdata_008A5300) = {
    "GetNumChallengesPassed", {}
};

NFS_COPY_RDATA(0x008A5318)
const Rdata_008A5318 NFS_COPY_NAME(rdata_008A5318) = "MiniMap";

NFS_COPY_RDATA(0x008A5320)
const Rdata_008A5320 NFS_COPY_NAME(rdata_008A5320) = {"AddEngagedRace", 0x00};

NFS_COPY_RDATA(0x008A5330)
const Rdata_008A5330 NFS_COPY_NAME(rdata_008A5330) = {"IsCopSpeechPlaying", {}};

NFS_COPY_RDATA(0x008A5344)
const Rdata_008A5344 NFS_COPY_NAME(rdata_008A5344) = {"Audio", {}, 0x00};

NFS_COPY_RDATA(0x008A534C)
const Rdata_008A534C NFS_COPY_NAME(rdata_008A534C) = "SetFlag";

NFS_COPY_RDATA(0x008A5354)
const Rdata_008A5354 NFS_COPY_NAME(rdata_008A5354) = "Suspend";

NFS_COPY_RDATA(0x008A5368)
const uint32_t NFS_COPY_NAME(rdata_008A5368) = 0x006e7552u;

NFS_COPY_RDATA(0x008A536C)
const Rdata_008A536C NFS_COPY_NAME(rdata_008A536C) = {"Table", {}, 0x00};

NFS_COPY_RDATA(0x008A5374)
const Rdata_008A5374 NFS_COPY_NAME(rdata_008A5374) = {"Randomize", {}};

NFS_COPY_RDATA(0x008A6774)
const Rdata_008A6774 NFS_COPY_NAME(rdata_008A6774) = {"PatterToPlay", {}, 0x00};

NFS_COPY_RDATA(0x008A6784)
const Rdata_008A6784 NFS_COPY_NAME(rdata_008A6784) = {"CarState", {}, 0x00};

NFS_COPY_RDATA(0x008A6790)
const Rdata_008A6790 NFS_COPY_NAME(rdata_008A6790) = {"CarID", {}, 0x00};

NFS_COPY_RDATA(0x008A6798)
const Rdata_008A6798 NFS_COPY_NAME(rdata_008A6798) = {"hSimable", {}};

NFS_COPY_RDATA(0x008A67EC)
const Rdata_008A67EC NFS_COPY_NAME(rdata_008A67EC) = "Covered";

NFS_COPY_RDATA(0x008A67F4)
const Rdata_008A67F4 NFS_COPY_NAME(rdata_008A67F4) = {"Dist", {}, 0x00};

NFS_COPY_RDATA(0x008A68AC)
const Rdata_008A68AC NFS_COPY_NAME(rdata_008A68AC) = {"Radius", 0x00};

NFS_COPY_RDATA(0x008A68B4)
const Rdata_008A68B4 NFS_COPY_NAME(rdata_008A68B4) = {"Duration", {}, 0x00};

NFS_COPY_RDATA(0x008A6D44)
const Rdata_008A6D44 NFS_COPY_NAME(rdata_008A6D44) = {"FixSpeed", {}, 0x00};

NFS_COPY_RDATA(0x008A6D50)
const Rdata_008A6D50 NFS_COPY_NAME(rdata_008A6D50) = {"SpeedHighway", {}, 0x00};

NFS_COPY_RDATA(0x008A6E3C)
const Rdata_008A6E3C NFS_COPY_NAME(rdata_008A6E3C) = {"AttribKey", {}, 0x00};

NFS_COPY_RDATA(0x008A6E48)
const Rdata_008A6E48 NFS_COPY_NAME(rdata_008A6E48) = {"Velocity", {}, 0x00};

NFS_COPY_RDATA(0x008A7744)
const Rdata_008A7744 NFS_COPY_NAME(rdata_008A7744) = {"PartID", 0x00};

NFS_COPY_RDATA(0x008A774C)
const Rdata_008A774C NFS_COPY_NAME(rdata_008A774C) = "PathControl";

NFS_COPY_RDATA(0x008A7758)
const Rdata_008A7758 NFS_COPY_NAME(rdata_008A7758) = {"PathEvent", {}, 0x00};

NFS_COPY_RDATA(0x008A7764)
const Rdata_008A7764 NFS_COPY_NAME(rdata_008A7764) = {"Licenced", {}};

NFS_COPY_RDATA(0x008A7790)
const Rdata_008A7790 NFS_COPY_NAME(rdata_008A7790) = {"MinHeatLevel", {}, 0x00};

NFS_COPY_RDATA(0x008A77A0)
const Rdata_008A77A0 NFS_COPY_NAME(rdata_008A77A0) = {
    "AnchorWorldID", {}, 0x00
};

NFS_COPY_RDATA(0x008A77F8)
const Rdata_008A77F8 NFS_COPY_NAME(rdata_008A77F8) = {"Sender", 0x00};

NFS_COPY_RDATA(0x008A7838)
const Rdata_008A7838 NFS_COPY_NAME(rdata_008A7838) = {"ShowPostRace", {}, 0x00};

NFS_COPY_RDATA(0x008A7848)
const Rdata_008A7848 NFS_COPY_NAME(rdata_008A7848) = {
    "TimeRemaining", {}, 0x00
};

NFS_COPY_RDATA(0x008A7858)
const Rdata_008A7858 NFS_COPY_NAME(rdata_008A7858) = {
    "TimeIsLimited", {}, 0x00
};

NFS_COPY_RDATA(0x008A7868)
const Rdata_008A7868 NFS_COPY_NAME(rdata_008A7868) = "TimeElapsed";

NFS_COPY_RDATA(0x008A78AC)
const Rdata_008A78AC NFS_COPY_NAME(rdata_008A78AC) = {
    "Speech::ScheduledSpeechEvent", {}, 0x00
};

NFS_COPY_RDATA(0x008A78E8)
const Rdata_008A78E8 NFS_COPY_NAME(rdata_008A78E8) = {"StartBreaker", {}};

NFS_COPY_RDATA(0x008A7918)
const Rdata_008A7918 NFS_COPY_NAME(rdata_008A7918) = {"BackupType", 0x00};

NFS_COPY_RDATA(0x008A7924)
const Rdata_008A7924 NFS_COPY_NAME(rdata_008A7924) = {"Data", {}, 0x00};

NFS_COPY_RDATA(0x008A792C)
const Rdata_008A792C NFS_COPY_NAME(rdata_008A792C) = "CopsEnabled";

NFS_COPY_RDATA(0x008A7944)
const Rdata_008A7944 NFS_COPY_NAME(rdata_008A7944) = {"RoadBlock", {}, 0x00};

NFS_COPY_RDATA(0x008A7950)
const Rdata_008A7950 NFS_COPY_NAME(rdata_008A7950) = {"InPursuit", {}, 0x00};

NFS_COPY_RDATA(0x008A795C)
const Rdata_008A795C NFS_COPY_NAME(rdata_008A795C) = "VehicleName";

NFS_COPY_RDATA(0x008A7968)
const Rdata_008A7968 NFS_COPY_NAME(rdata_008A7968) = {"InitialVec", {}};

NFS_COPY_RDATA(0x008A7CB8)
const Rdata_008A7CB8 NFS_COPY_NAME(rdata_008A7CB8) = {"RepPoints", {}, 0x00};

NFS_COPY_RDATA(0x008A7CC4)
const Rdata_008A7CC4 NFS_COPY_NAME(rdata_008A7CC4) = {
    "PursuitLength", {}, 0x00
};

NFS_COPY_RDATA(0x008A7CD4)
const Rdata_008A7CD4 NFS_COPY_NAME(rdata_008A7CD4) = "Perpetrator";

NFS_COPY_RDATA(0x008A7D04)
const Rdata_008A7D04 NFS_COPY_NAME(rdata_008A7D04) = "Element";

NFS_COPY_RDATA(0x008AE914)
const Rdata_008AE914 NFS_COPY_NAME(rdata_008AE914) = {"\\nfsmw%03d.tga", {}};

NFS_COPY_RDATA(0x008B8188)
const Rdata_008B8188 NFS_COPY_NAME(rdata_008B8188) = {"Client", {}};

NFS_COPY_RDATA(0x008B8190)
const Rdata_008B8190 NFS_COPY_NAME(rdata_008B8190) = {
    "Ignore", {}, 0x00545243u
};

NFS_COPY_RDATA(0x008B819C)
const Rdata_008B819C NFS_COPY_NAME(rdata_008B819C) = {"Normal", {}};

NFS_COPY_RDATA(0x008D8F9C)
const Group_008D8F9C NFS_COPY_NAME(group_008D8F9C) = {{}};

NFS_COPY_RDATA(0x008A3A3C)
const Rdata_008A3A3C NFS_COPY_NAME(gameplayRuntimeInstanceMetatableName) = {
    "GRuntimeInstance", 0x00, 0x00, 0x00
};
NFS_COPY_ALIAS(rdata_008A3A3C, gameplayRuntimeInstanceMetatableName, 0);

NFS_COPY_RDATA(0x008A4750)
const Rdata_008A4750 NFS_COPY_NAME(simableMetatableName) = {"ISimable", {}, 0x00};
NFS_COPY_ALIAS(rdata_008A4750, simableMetatableName, 0);

NFS_COPY_RDATA(0x008A535C)
const Rdata_008A535C NFS_COPY_NAME(activityMetatableName) = {"Activity", {}, 0x00};
NFS_COPY_ALIAS(rdata_008A535C, activityMetatableName, 0);

NFS_COPY_RDATA(0x008A7C18)
const Rdata_008A7C18 NFS_COPY_NAME(racerMetatableName) = {"Racer", {}};
NFS_COPY_ALIAS(rdata_008A7C18, racerMetatableName, 0);

using SpeedDefaultBindingNameStorage = char[16];
NFS_COPY_RDATA(0x008A6D60)
const SpeedDefaultBindingNameStorage NFS_COPY_NAME(speedDefaultBindingName) = "SpeedDefault";
NFS_COPY_ALIAS(rdata_008A6D60, speedDefaultBindingName, 0);

}  // namespace nfs::copy

namespace nfs::lua {

NFS_COPY_RDATA(0x008A6A8C)
const QueryHitMarkerDispatch NFS_COPY_NAME(queryHitMarkerDispatch) = {
    &QueryHitMarker::ReleaseStorage, &message::event_names::EDynamicRegion,
};
NFS_COPY_ALIAS(rdata_008A6A8C, queryHitMarkerDispatch, 0);

}  // namespace nfs::lua

namespace nfs::copy {

using luaMainFunctionKindStorage = char[8];
NFS_COPY_RDATA(0x008A414C)
const luaMainFunctionKindStorage NFS_COPY_NAME(luaMainFunctionKind) = "main";

using luaUnsupportedNumberFormatStorage = char[28];
NFS_COPY_RDATA(0x008A456C)
const luaUnsupportedNumberFormatStorage NFS_COPY_NAME(luaUnsupportedNumberFormat) = "unknown number format in %s";

using luaChunkOpcodeSizeNameStorage = char[4];
NFS_COPY_RDATA(0x008A4590)
const luaChunkOpcodeSizeNameStorage NFS_COPY_NAME(luaChunkOpcodeSizeName) = "OP";

}  // namespace nfs::copy
