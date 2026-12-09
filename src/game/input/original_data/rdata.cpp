// .rdata: input.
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
#include "game/input/player/input_player_name.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/input/devices/action_device_table.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/feedback/force_feedback_constants.h"

namespace nfs::input {

NFS_COPY_CODE(8329412);
NFS_COPY_CODE(8329415);
NFS_COPY_CODE(8329418);
NFS_COPY_CODE(8329419);
NFS_COPY_CODE(8329422);
NFS_COPY_CODE(8329425);
NFS_COPY_CODE(8329428);
NFS_COPY_CODE(8330210);
NFS_COPY_CODE(8330217);
NFS_COPY_CODE(8330224);
NFS_COPY_CODE(8330273);
NFS_COPY_CODE(8330310);
NFS_COPY_CODE(8330396);
NFS_COPY_CODE(8330543);
NFS_COPY_CODE(8330550);
NFS_COPY_CODE(8330588);
NFS_COPY_CODE(8330648);
NFS_COPY_CODE(8330998);
NFS_COPY_CODE(8331158);
NFS_COPY_CODE(8331433);
NFS_COPY_CODE(8331440);
NFS_COPY_CODE(8331445);
NFS_COPY_CODE(8331448);
NFS_COPY_CODE(8331453);
NFS_COPY_CODE(8331626);
NFS_COPY_CODE(8332709);
NFS_COPY_CODE(8332727);
NFS_COPY_CODE(8333476);
NFS_COPY_CODE(8334097);
NFS_COPY_CODE(8334155);
NFS_COPY_CODE(8334162);
NFS_COPY_CODE(8334311);
NFS_COPY_CODE(8334347);
NFS_COPY_CODE(8334352);
NFS_COPY_CODE(8335211);
NFS_COPY_CODE(8335251);
NFS_COPY_CODE(8335336);
NFS_COPY_CODE(8335841);
NFS_COPY_CODE(8335875);
NFS_COPY_CODE(8335928);
NFS_COPY_CODE(8335931);
NFS_COPY_CODE(8335934);
NFS_COPY_CODE(8335937);
NFS_COPY_CODE(8336231);
NFS_COPY_CODE(8336296);
NFS_COPY_CODE(8336342);
NFS_COPY_CODE(8336397);
NFS_COPY_CODE(8336471);
NFS_COPY_CODE(8336548);
NFS_COPY_CODE(8336586);
NFS_COPY_CODE(8336602);
NFS_COPY_CODE(8336603);
NFS_COPY_CODE(8336604);
NFS_COPY_CODE(8336608);
NFS_COPY_CODE(8336612);
NFS_COPY_CODE(8336642);
NFS_COPY_CODE(8336645);
NFS_COPY_CODE(8336793);
NFS_COPY_CODE(8336796);
NFS_COPY_CODE(8336799);
NFS_COPY_CODE(8336853);
NFS_COPY_CODE(8336854);
NFS_COPY_CODE(8336855);
NFS_COPY_CODE(8336858);
NFS_COPY_CODE(8336861);
NFS_COPY_CODE(8336864);
NFS_COPY_CODE(8336867);

NFS_COPY_RDATA(0x008C2220)
const InputDeviceVtables NFS_COPY_NAME(inputDeviceVtables) = {
    { // manager
        &nfs_code_8330543, &nfs_code_8330550, &nfs_code_8330588,
        &nfs_code_8330210, &nfs_code_8330217, &nfs_code_8330224,
        &nfs_code_8330648, &nfs_code_8330273,
    },
    { // managerInterface
        &nfs_code_8329412, &nfs_code_8329415, &nfs_code_8329418,
        &nfs_code_8329419, &nfs_code_8329422, &nfs_code_8329425,
        &nfs_code_8329428, &nfs_code_8330396,
    },
    { // managerState
        &nfs_code_8330543, &nfs_code_8330550, &nfs_code_8330588,
        &nfs_code_8330210, &nfs_code_8330217, &nfs_code_8330224,
        &nfs_code_8330648, &nfs_code_8330998,
    },
    { // mouse
        &nfs_code_8331453, &nfs_code_8331433, &nfs_code_8336231,
        &nfs_code_8336296, &nfs_code_8331158, &nfs_code_8331440,
        &nfs_code_8331445, &nfs_code_8331448,
    },
    { // keyboard
        &nfs_code_8332727, &nfs_code_8331433, &nfs_code_8336231,
        &nfs_code_8336296, &nfs_code_8331626, &nfs_code_8331440,
        &nfs_code_8331445, &nfs_code_8332709,
    },
    { // joystick
        &nfs_code_8334162, &nfs_code_8331433, &nfs_code_8336231,
        &nfs_code_8336296, &nfs_code_8333476, &nfs_code_8334097,
        &nfs_code_8334155, &nfs_code_8331448,
    },
    { // effectEntry
        &nfs_code_8330310, &nfs_code_8335251, &nfs_code_8335336,
        &nfs_code_8335211, &nfs_code_8336608, &nfs_code_8336612,
        &nfs_code_8334352, &nfs_code_8334311, &nfs_code_8334347,
    },
    { // eventQueueAndBuffer
        &nfs_code_8335841, &nfs_code_8335937, &nfs_code_8331433,
        &nfs_code_8335928, &nfs_code_8335931, &nfs_code_8335934,
        &nfs_code_8331440, &nfs_code_8331445, &nfs_code_8331448,
    },
    { // connection
        &nfs_code_8336397, &nfs_code_8331433, &nfs_code_8336231,
        &nfs_code_8336296, &nfs_code_8336342, &nfs_code_8331440,
        &nfs_code_8331445, &nfs_code_8331448,
    },
    { // eventAndEffectState
        &nfs_code_8336471, &nfs_code_8336645, &nfs_code_8336602,
        &nfs_code_8336603, &nfs_code_8336604, &nfs_code_8336608,
        &nfs_code_8336612, &nfs_code_8336642, &nfs_code_8336548,
        &nfs_code_8336586,
    },
    { // nativeDeviceState
        &nfs_code_8336799, &nfs_code_8331433, &nfs_code_8336793,
        &nfs_code_8336796, &nfs_code_8335875, &nfs_code_8331440,
        &nfs_code_8331445, &nfs_code_8331448,
    },
    { // effectInterface
        &nfs_code_8336867, &nfs_code_8336853, &nfs_code_8336854,
        &nfs_code_8336855, &nfs_code_8336858, &nfs_code_8336861,
        &nfs_code_8336864,
    },
};
NFS_COPY_ALIAS(rdata_008C2220, inputDeviceVtables, 0);

NFS_COPY_RDATA(0x008AF2D0)
const NfsDouble NFS_COPY_NAME(feedbackDegreesToHalfTurns) =
    0.005555555555555556;
NFS_COPY_ALIAS(rdata_008AF2D0, feedbackDegreesToHalfTurns, 0);

NFS_COPY_RDATA(0x008AF58C)
const ConditionUpdateError NFS_COPY_NAME(feedbackConditionUpdateError) =
    "ERROR: Failed to update condition force on channel %d\n";
NFS_COPY_ALIAS(rdata_008AF58C, feedbackConditionUpdateError, 0);

}  // namespace nfs::input

namespace nfs::copy {

NFS_COPY_CODE(6430304);
NFS_COPY_CODE(6551968);
NFS_COPY_CODE(6457296);
NFS_COPY_CODE(6507712);
NFS_COPY_CODE(6551632);
NFS_COPY_CODE(6506928);
NFS_COPY_CODE(6458352);
NFS_COPY_CODE(6457312);
NFS_COPY_CODE(6457328);
NFS_COPY_CODE(6507696);
NFS_COPY_CODE(6507744);
NFS_COPY_CODE(6507760);
NFS_COPY_CODE(6457344);
NFS_COPY_CODE(6457456);
NFS_COPY_CODE(6457472);
NFS_COPY_CODE(6457488);
NFS_COPY_CODE(6457504);
NFS_COPY_CODE(6457520);
NFS_COPY_CODE(6457536);
NFS_COPY_CODE(6457552);
NFS_COPY_CODE(6457568);
NFS_COPY_CODE(6457584);
NFS_COPY_CODE(6457600);
NFS_COPY_CODE(6457616);
NFS_COPY_CODE(6457632);
NFS_COPY_CODE(6457648);

NFS_COPY_CODE(6451472);
NFS_COPY_CODE(6451552);
NFS_COPY_CODE(6451616);
NFS_COPY_CODE(6451680);
NFS_COPY_CODE(8147456);

using actionBindingInterfaceTableSlots = NfsCodePtr[15];
NFS_COPY_RDATA(0x008A6BF8)
const actionBindingInterfaceTableSlots NFS_COPY_NAME(actionBindingInterfaceTable) = {
    &nfs_code_6430304, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
};
NFS_COPY_ALIAS(rdata_008A6BF8, actionBindingInterfaceTable, 0);

using actionDeviceDispatchSlots = NfsCodePtr[29];
NFS_COPY_RDATA(0x008A7B9C)
const actionDeviceDispatchSlots NFS_COPY_NAME(actionDeviceDispatch) = {
    &nfs_code_6551968, &nfs_code_6457296, &nfs_code_6507712, &nfs_code_6551632,
    &nfs_code_6506928, &nfs_code_6458352, &nfs_code_6457312, &nfs_code_6457328,
    &nfs_code_6507696, &nfs_code_6507744, &nfs_code_6451472, &nfs_code_6451552,
    &nfs_code_6451616, &nfs_code_6451680, &nfs_code_6507760, &nfs_code_6457344,
    &nfs_code_6457456, &nfs_code_6457472, &nfs_code_6457488, &nfs_code_6457504,
    &nfs_code_6457520, &nfs_code_6457536, &nfs_code_6457552, &nfs_code_6457568,
    &nfs_code_6457584, &nfs_code_6457600, &nfs_code_6457616, &nfs_code_6457632,
    &nfs_code_6457648,
};
NFS_COPY_ALIAS(rdata_008A7B9C, actionDeviceDispatch, 0);

NFS_COPY_ALIAS(rdata_008A7BD4, actionDeviceDispatch, 0x38);

NFS_COPY_RDATA(0x008A7DE4)
const float NFS_COPY_NAME(vehicleForceLoadScale) = 3529.4116f;
NFS_COPY_ALIAS(rdata_008A7DE4, vehicleForceLoadScale, 0);

NFS_COPY_CODE(4204768);
NFS_COPY_CODE(4209648);
NFS_COPY_CODE(4209664);
NFS_COPY_CODE(4209696);
NFS_COPY_CODE(4220416);
NFS_COPY_CODE(4261152);
NFS_COPY_CODE(4261184);
NFS_COPY_CODE(4261200);
NFS_COPY_CODE(6868672);
NFS_COPY_CODE(6868688);
NFS_COPY_CODE(6868704);
NFS_COPY_CODE(6933376);
NFS_COPY_CODE(6933392);
NFS_COPY_CODE(6933408);
NFS_COPY_CODE(6933424);
NFS_COPY_CODE(6933440);
NFS_COPY_CODE(6933456);
NFS_COPY_CODE(6933488);
NFS_COPY_CODE(6933504);
NFS_COPY_CODE(6933520);
NFS_COPY_CODE(6933536);
NFS_COPY_CODE(6933552);
NFS_COPY_CODE(6933568);
NFS_COPY_CODE(6933584);
NFS_COPY_CODE(6933600);
NFS_COPY_CODE(6933616);
NFS_COPY_CODE(6933632);
NFS_COPY_CODE(6933648);
NFS_COPY_CODE(6934640);
NFS_COPY_CODE(6934656);
NFS_COPY_CODE(6983424);

NFS_COPY_RDATA(0x00897A30)
const NfsDouble NFS_COPY_NAME(rdata_00897A30) = 1000.0;

NFS_COPY_RDATA(0x008A7D20)
const Rdata_008A7D20 NFS_COPY_NAME(rdata_008A7D20) = {"KeyboardDevice", {}};

NFS_COPY_RDATA(0x008A7D30)
const Rdata_008A7D30 NFS_COPY_NAME(rdata_008A7D30) = "MouseDevice";

NFS_COPY_RDATA(0x008A7D3C)
const Rdata_008A7D3C NFS_COPY_NAME(rdata_008A7D3C) = {"GameDevice", {}};

NFS_COPY_RDATA(0x008A8460)
const Rdata_008A8460 NFS_COPY_NAME(rdata_008A8460) = {
    "JOYLOG_CHANNEL_PATHFINDER_TIMEOUT", {}
};

NFS_COPY_RDATA(0x008A8484)
const Rdata_008A8484 NFS_COPY_NAME(rdata_008A8484) = {
    "JOYLOG_CHANNEL_SOUND_LOADING", {}
};

NFS_COPY_RDATA(0x008A84A4)
const Rdata_008A84A4 NFS_COPY_NAME(rdata_008A84A4) = {
    "JOYLOG_CHANNEL_PRINTF", {}
};

NFS_COPY_RDATA(0x008A84BC)
const Rdata_008A84BC NFS_COPY_NAME(rdata_008A84BC) = {
    "JOYLOG_CHANNEL_RANDOM", {}
};

NFS_COPY_RDATA(0x008A84D4)
const Rdata_008A84D4 NFS_COPY_NAME(rdata_008A84D4) = {
    "JOYLOG_CHANNEL_MEMORY_CARD", {}
};

NFS_COPY_RDATA(0x008A84F0)
const Rdata_008A84F0 NFS_COPY_NAME(rdata_008A84F0) = {
    "JOYLOG_CHANNEL_MOVIE_PLAYER_STATUS", {}
};

NFS_COPY_RDATA(0x008A8514)
const Rdata_008A8514 NFS_COPY_NAME(rdata_008A8514) = {
    "JOYLOG_CHANNEL_QUEUEDFILENAME", {}
};

NFS_COPY_RDATA(0x008A8534)
const Rdata_008A8534 NFS_COPY_NAME(rdata_008A8534) = {
    "JOYLOG_CHANNEL_QUEUEDFILE_STATUS", {}
};

NFS_COPY_RDATA(0x008A8558)
const Rdata_008A8558 NFS_COPY_NAME(rdata_008A8558) =
    "JOYLOG_CHANNEL_LOOP_COUNTER";

NFS_COPY_RDATA(0x008A8574)
const Rdata_008A8574 NFS_COPY_NAME(rdata_008A8574) = "JOYLOG_CHANNEL_CHECKSUM";

NFS_COPY_RDATA(0x008A858C)
const Rdata_008A858C NFS_COPY_NAME(rdata_008A858C) = "JOYLOG_CHANNEL_TIMESTEP";

NFS_COPY_RDATA(0x008A85A4)
const Rdata_008A85A4 NFS_COPY_NAME(rdata_008A85A4) = {
    "JOYLOG_CHANNEL_JOYEVENTS", {}
};

NFS_COPY_RDATA(0x008A85C0)
const Rdata_008A85C0 NFS_COPY_NAME(rdata_008A85C0) = {
    "JOYLOG_CHANNEL_CONFIG", {}
};

NFS_COPY_RDATA(0x008A8E20)
const Rdata_008A8E20 NFS_COPY_NAME(rdata_008A8E20) = {"CaptureJoylog.jlg", {}};

NFS_COPY_RDATA(0x008A8E34)
const Rdata_008A8E34 NFS_COPY_NAME(rdata_008A8E34) = {"ReplayJoylog.jlg", {}};

NFS_COPY_RDATA(0x008AB610)
const Rdata_008AB610 NFS_COPY_NAME(rdata_008AB610) = {
    &nfs_code_6934656, &nfs_code_6868704, &nfs_code_6933424, &nfs_code_6933456,
    &nfs_code_6933504, &nfs_code_6933376, &nfs_code_6933392, &nfs_code_6933408,
    &nfs_code_6933568, &nfs_code_6933440, &nfs_code_6933488, &nfs_code_6933520,
    &nfs_code_6933536, &nfs_code_6933552, &nfs_code_6933584, &nfs_code_6933600,
    &nfs_code_6933616, &nfs_code_6934640, &nfs_code_4204768, &nfs_code_6983424,
    &nfs_code_4220416, &nfs_code_6868688, &nfs_code_4261152, &nfs_code_4209648,
    &nfs_code_4209664, &nfs_code_6868672, &nfs_code_4209696, &nfs_code_4261184,
    &nfs_code_4261200, &nfs_code_6933632, &nfs_code_6933648
};

NFS_COPY_CODE(6868816);
NFS_COPY_CODE(6868848);
NFS_COPY_CODE(6868880);
NFS_COPY_CODE(6868944);
NFS_COPY_CODE(6868960);
NFS_COPY_CODE(6869072);
NFS_COPY_CODE(6869136);
NFS_COPY_CODE(6933824);
NFS_COPY_CODE(6934496);
NFS_COPY_CODE(6981744);
NFS_COPY_CODE(6983280);
NFS_COPY_CODE(7034368);
NFS_COPY_CODE(7039104);
NFS_COPY_CODE(7039120);
NFS_COPY_CODE(7039152);
NFS_COPY_CODE(7039184);
NFS_COPY_CODE(7039200);
NFS_COPY_CODE(7039216);
NFS_COPY_CODE(7039232);
NFS_COPY_CODE(7039456);
NFS_COPY_CODE(7039472);
NFS_COPY_CODE(7039488);
NFS_COPY_CODE(7048336);
NFS_COPY_CODE(7048528);

NFS_COPY_RDATA(0x008AC12C)
const Rdata_008AC12C NFS_COPY_NAME(rdata_008AC12C) = {
    {
        &nfs_code_7034368, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    },
    {}
};

NFS_COPY_RDATA(0x008AC658)
const Rdata_008AC658 NFS_COPY_NAME(rdata_008AC658) = {
    &nfs_code_7039216, &nfs_code_6869072, &nfs_code_7039104,
    &nfs_code_6868944, &nfs_code_6981744, &nfs_code_7039232,
    &nfs_code_7039200, &nfs_code_6868880, &nfs_code_6933424,
    &nfs_code_6933456, &nfs_code_6933504, &nfs_code_6933376,
    &nfs_code_6933392, &nfs_code_6933408, &nfs_code_6933568,
    &nfs_code_6933440, &nfs_code_6933488, &nfs_code_6933520,
    &nfs_code_6933536, &nfs_code_6933552, &nfs_code_7039120,
    &nfs_code_7039152, &nfs_code_6869136, &nfs_code_7039184,
    &nfs_code_4204768, &nfs_code_7048336, &nfs_code_4220416,
    &nfs_code_6868848, &nfs_code_4261152, &nfs_code_4209648,
    &nfs_code_4209664, &nfs_code_6868960, &nfs_code_6933824,
    &nfs_code_4261184, &nfs_code_4261200, &nfs_code_6933632,
    &nfs_code_6933648, &nfs_code_6868816, &nfs_code_7039488,
    &nfs_code_6869072, &nfs_code_7039104, &nfs_code_6868944,
    &nfs_code_6983280, &nfs_code_7039232, &nfs_code_7039472,
    &nfs_code_6868880, &nfs_code_6933424, &nfs_code_6933456,
    &nfs_code_6933504, &nfs_code_6933376, &nfs_code_6933392,
    &nfs_code_6933408, &nfs_code_6933568, &nfs_code_6933440,
    &nfs_code_6933488, &nfs_code_6933520, &nfs_code_6933536,
    &nfs_code_6933552, &nfs_code_7039120, &nfs_code_7039152,
    &nfs_code_6869136, &nfs_code_7039456, &nfs_code_4204768,
    &nfs_code_7048528, &nfs_code_4220416, &nfs_code_6868848,
    &nfs_code_4261152, &nfs_code_4209648, &nfs_code_4209664,
    &nfs_code_6868960, &nfs_code_6933824, &nfs_code_4261184,
    &nfs_code_4261200, &nfs_code_6933632, &nfs_code_6933648,
    &nfs_code_6934496,
};

NFS_COPY_RDATA(0x008ADFE0)
const Rdata_008ADFE0 NFS_COPY_NAME(rdata_008ADFE0) = {
    3.141592654,
    {
        0x10080400u, 0x00102018u, 0x01010101u, 0x02020202u, 0x10080804u,
        0x00201010u, 0x00100804u, 0x0004000cu, 0x00182010u, 0x00000000u,
        0x00201000u, 0x18201020u, 0x20101010u, 0x00000000u, 0x00001020u,
        0x00000000u, 0x18100820u
    },
    {},
    {
        0x10100804u, 0x00201810u, 0x00080804u, 0x10181008u, 0x00200010u,
        0x0000100cu
    },
    {}, {0x08040410u, 0x18102000u, 0x01010101u, 0x01010101u, 0x00000001u}, {},
    0x00000020u
};

NFS_COPY_RDATA(0x008AFBB0)
const Rdata_008AFBB0 NFS_COPY_NAME(rdata_008AFBB0) = {
    "ERROR: failed to disable autocenter property for device %d. OK if non FF wheel plugged in.\012",
    {}
};

NFS_COPY_RDATA(0x008AFC10)
const Rdata_008AFC10 NFS_COPY_NAME(rdata_008AFC10) = {
    "ERROR: Failed to obtain an interface for the enumerated FF device %d.\012",
    {}
};

NFS_COPY_RDATA(0x008AFC58)
const Rdata_008AFC58 NFS_COPY_NAME(rdata_008AFC58) = {
    "ERROR: couldn't set cooperative level for wheel on channel %d\012", {}
};

NFS_COPY_RDATA(0x008AFC98)
const Rdata_008AFC98 NFS_COPY_NAME(rdata_008AFC98) = {
    "ERROR: couldn't set data format for wheel on channel %d\012", {}
};

NFS_COPY_RDATA(0x008AFCD4)
const Rdata_008AFCD4 NFS_COPY_NAME(rdata_008AFCD4) = {
    "ERROR: SetProperty failed\012", {}
};

NFS_COPY_RDATA(0x008AFCF0)
const Rdata_008AFCF0 NFS_COPY_NAME(rdata_008AFCF0) = {
    "Wheel got unplugged on channel %d!\012", {}
};

NFS_COPY_RDATA(0x008AFD18)
const Rdata_008AFD18 NFS_COPY_NAME(rdata_008AFD18) = {
    "ERROR: could not retrieve positional information for wheel on channel %d\012",
    {}
};

NFS_COPY_RDATA(0x008AFD64)
const Rdata_008AFD64 NFS_COPY_NAME(rdata_008AFD64) = {
    "ERROR: ReadChannel %d: failed to set actuators to ON\012", {}
};

NFS_COPY_RDATA(0x008AFDA0)
const Rdata_008AFDA0 NFS_COPY_NAME(rdata_008AFDA0) =
    "ERROR: trying to read a wheel on channel %d that doesn't have a handle\012";

NFS_COPY_RDATA(0x008AFDE8)
const Rdata_008AFDE8 NFS_COPY_NAME(rdata_008AFDE8) = {
    "ERROR: Failed to create ramp effect on channel %d\012", {}
};

NFS_COPY_RDATA(0x008AFE1C)
const Rdata_008AFE1C NFS_COPY_NAME(rdata_008AFE1C) = {
    "ERROR: Failed to update ramp force on channel %d\012", {}
};

NFS_COPY_RDATA(0x008AFE50)
const Rdata_008AFE50 NFS_COPY_NAME(rdata_008AFE50) = {
    "ERROR: Failed to create periodic effect on channel %d\012", {}
};

NFS_COPY_RDATA(0x008AFE88)
const Rdata_008AFE88 NFS_COPY_NAME(rdata_008AFE88) = {
    "ERROR: Failed to update periodic force on channel %d\012", {}
};

NFS_COPY_RDATA(0x008AFF00)
const Rdata_008AFF00 NFS_COPY_NAME(rdata_008AFF00) = {
    "ERROR: failed to enumerate force feedback axes for device 1\012", {}
};

NFS_COPY_RDATA(0x008AFF40)
const Rdata_008AFF40 NFS_COPY_NAME(rdata_008AFF40) = {
    "ERROR: failed to enumerate force feedback axes for device 0\012", {}
};

NFS_COPY_RDATA(0x008AFF80)
const Rdata_008AFF80 NFS_COPY_NAME(rdata_008AFF80) =
    "ERROR: could not enumerate devices\012";

NFS_COPY_RDATA(0x008AFFA4)
const Rdata_008AFFA4 NFS_COPY_NAME(rdata_008AFFA4) = {
    "ERROR: couldn't enumerate objects for wheel on channel %d\012", {}
};

NFS_COPY_RDATA(0x008B0024)
const Rdata_008B0024 NFS_COPY_NAME(rdata_008B0024) =
    "EZ Wheel Wrapper v4.60.001\012";

NFS_COPY_RDATA(0x008C814C)
const Rdata_008C814C NFS_COPY_NAME(rdata_008C814C) = {
    "f:\\vs70builds\\3077\\vc\\crtbld\\crt\\src\\_flsbuf.c", {}
};

NFS_COPY_CODE(6503968);
NFS_COPY_CODE(6503984);
NFS_COPY_CODE(6504000);
NFS_COPY_CODE(6504016);
NFS_COPY_CODE(6540144);

using ActionDeviceBaseTable = NfsCodePtr[14];
static_assert(sizeof(ActionDeviceBaseTable) == 0x38);
NFS_COPY_RDATA(0x008A7B50)
const ActionDeviceBaseTable NFS_COPY_NAME(rdata_008A7B50) = {
    &nfs_code_6540144, &nfs_code_6503968, &nfs_code_6503984, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_8147456,
    &nfs_code_6504000, &nfs_code_6504016, &nfs_code_6451472, &nfs_code_6451552,
    &nfs_code_6451616, &nfs_code_6451680,
};

// Legacy input names referenced by the scan-code and action registries.
NFS_COPY_RDATA(0x008A56BC)
const Rdata_008A56BC NFS_COPY_NAME(rdata_008A56BC) = "SC_SUBTRACT";

NFS_COPY_RDATA(0x008A56C8)
const Rdata_008A56C8 NFS_COPY_NAME(rdata_008A56C8) = {"SC_DECIMAL", {}};

NFS_COPY_RDATA(0x008A56D4)
const Rdata_008A56D4 NFS_COPY_NAME(rdata_008A56D4) = {"SC_NUMPAD0", {}};

NFS_COPY_RDATA(0x008A56E0)
const Rdata_008A56E0 NFS_COPY_NAME(rdata_008A56E0) = {"SC_NUMPAD9", {}};

NFS_COPY_RDATA(0x008A56EC)
const Rdata_008A56EC NFS_COPY_NAME(rdata_008A56EC) = {"SC_NUMPAD8", {}};

NFS_COPY_RDATA(0x008A56F8)
const Rdata_008A56F8 NFS_COPY_NAME(rdata_008A56F8) = {"SC_NUMPAD7", {}};

NFS_COPY_RDATA(0x008A5704)
const Rdata_008A5704 NFS_COPY_NAME(rdata_008A5704) = {"SC_NUMPAD6", {}};

NFS_COPY_RDATA(0x008A5710)
const Rdata_008A5710 NFS_COPY_NAME(rdata_008A5710) = {"SC_NUMPAD5", {}};

NFS_COPY_RDATA(0x008A571C)
const Rdata_008A571C NFS_COPY_NAME(rdata_008A571C) = {"SC_NUMPAD4", {}};

NFS_COPY_RDATA(0x008A5728)
const Rdata_008A5728 NFS_COPY_NAME(rdata_008A5728) = {"SC_NUMPAD3", {}};

NFS_COPY_RDATA(0x008A5734)
const Rdata_008A5734 NFS_COPY_NAME(rdata_008A5734) = {"SC_NUMPAD2", {}};

NFS_COPY_RDATA(0x008A5740)
const Rdata_008A5740 NFS_COPY_NAME(rdata_008A5740) = {"SC_NUMPAD1", {}};

NFS_COPY_RDATA(0x008A574C)
const Rdata_008A574C NFS_COPY_NAME(rdata_008A574C) = "SC_BACK";

NFS_COPY_RDATA(0x008A5754)
const Rdata_008A5754 NFS_COPY_NAME(rdata_008A5754) = {"SC_INSERT", {}};

NFS_COPY_RDATA(0x008A5760)
const Rdata_008A5760 NFS_COPY_NAME(rdata_008A5760) = {"SC_SPACE", {}};

NFS_COPY_RDATA(0x008A576C)
const Rdata_008A576C NFS_COPY_NAME(rdata_008A576C) = {"SC_ESCAPE", {}};

NFS_COPY_RDATA(0x008A5778)
const Rdata_008A5778 NFS_COPY_NAME(rdata_008A5778) = {"SC_RETURN", {}};

NFS_COPY_RDATA(0x008A5784)
const Rdata_008A5784 NFS_COPY_NAME(rdata_008A5784) = "SC_PAGEDOWN";

NFS_COPY_RDATA(0x008A5790)
const Rdata_008A5790 NFS_COPY_NAME(rdata_008A5790) = {"SC_PAGEUP", {}};

NFS_COPY_RDATA(0x008A579C)
const Rdata_008A579C NFS_COPY_NAME(rdata_008A579C) = {"SC_NUMPADENTER", {}};

NFS_COPY_RDATA(0x008A57AC)
const Rdata_008A57AC NFS_COPY_NAME(rdata_008A57AC) = "SC_RALT";

NFS_COPY_RDATA(0x008A57B4)
const Rdata_008A57B4 NFS_COPY_NAME(rdata_008A57B4) = "SC_LALT";

NFS_COPY_RDATA(0x008A57BC)
const Rdata_008A57BC NFS_COPY_NAME(rdata_008A57BC) = "SC_RBRACKET";

NFS_COPY_RDATA(0x008A57C8)
const Rdata_008A57C8 NFS_COPY_NAME(rdata_008A57C8) = "SC_LBRACKET";

NFS_COPY_RDATA(0x008A57D4)
const Rdata_008A57D4 NFS_COPY_NAME(rdata_008A57D4) = {"SC_EQUALS", {}};

NFS_COPY_RDATA(0x008A57E0)
const Rdata_008A57E0 NFS_COPY_NAME(rdata_008A57E0) = {"SC_MINUS", {}};

NFS_COPY_RDATA(0x008A57EC)
const Rdata_008A57EC NFS_COPY_NAME(rdata_008A57EC) = {"SC_F1", {}};

NFS_COPY_RDATA(0x008A57F4)
const Rdata_008A57F4 NFS_COPY_NAME(rdata_008A57F4) = {"SC_V", {}};

NFS_COPY_RDATA(0x008A57FC)
const Rdata_008A57FC NFS_COPY_NAME(rdata_008A57FC) = {"SC_C", {}};

NFS_COPY_RDATA(0x008A5804)
const Rdata_008A5804 NFS_COPY_NAME(rdata_008A5804) = {"SC_X", {}};

NFS_COPY_RDATA(0x008A580C)
const Rdata_008A580C NFS_COPY_NAME(rdata_008A580C) = {"SC_Z", {}};

NFS_COPY_RDATA(0x008A5814)
const Rdata_008A5814 NFS_COPY_NAME(rdata_008A5814) =
    "DEBUG_ACTION_TOGGLECARCOLOR";

NFS_COPY_RDATA(0x008A5830)
const Rdata_008A5830 NFS_COPY_NAME(rdata_008A5830) = {
    "DEBUG_ACTION_TOGGLECAM", {}
};

NFS_COPY_RDATA(0x008A5848)
const Rdata_008A5848 NFS_COPY_NAME(rdata_008A5848) = {"FE_ACTION_B5", {}};

NFS_COPY_RDATA(0x008A5858)
const Rdata_008A5858 NFS_COPY_NAME(rdata_008A5858) = {"FE_ACTION_B4", {}};

NFS_COPY_RDATA(0x008A5868)
const Rdata_008A5868 NFS_COPY_NAME(rdata_008A5868) = {"FE_ACTION_B3", {}};

NFS_COPY_RDATA(0x008A5878)
const Rdata_008A5878 NFS_COPY_NAME(rdata_008A5878) = {"FE_ACTION_B1", {}};

NFS_COPY_RDATA(0x008A5888)
const Rdata_008A5888 NFS_COPY_NAME(rdata_008A5888) = {"FE_ACTION_B0", {}};

NFS_COPY_RDATA(0x008A5898)
const Rdata_008A5898 NFS_COPY_NAME(rdata_008A5898) = "FE_ACTION_RTRIG";

NFS_COPY_RDATA(0x008A58A8)
const Rdata_008A58A8 NFS_COPY_NAME(rdata_008A58A8) = "FE_ACTION_LTRIG";

NFS_COPY_RDATA(0x008A58B8)
const Rdata_008A58B8 NFS_COPY_NAME(rdata_008A58B8) = "FE_ACTION_START";

NFS_COPY_RDATA(0x008A58C8)
const Rdata_008A58C8 NFS_COPY_NAME(rdata_008A58C8) = {"FE_ACTION_CANCEL", {}};

NFS_COPY_RDATA(0x008A58DC)
const Rdata_008A58DC NFS_COPY_NAME(rdata_008A58DC) = {"FE_ACTION_ACCEPT", {}};

NFS_COPY_RDATA(0x008A58F0)
const Rdata_008A58F0 NFS_COPY_NAME(rdata_008A58F0) = {"SC_BACKSLASH", {}};

NFS_COPY_RDATA(0x008A5900)
const Rdata_008A5900 NFS_COPY_NAME(rdata_008A5900) = {"FE_ACTION_LTRIGGER", {}};

NFS_COPY_RDATA(0x008A5914)
const Rdata_008A5914 NFS_COPY_NAME(rdata_008A5914) = {"FE_ACTION_RTRIGGER", {}};

NFS_COPY_RDATA(0x008A5928)
const Rdata_008A5928 NFS_COPY_NAME(rdata_008A5928) = {"SC_D", {}};

NFS_COPY_RDATA(0x008A5930)
const Rdata_008A5930 NFS_COPY_NAME(rdata_008A5930) = {"SC_S", {}};

NFS_COPY_RDATA(0x008A5938)
const Rdata_008A5938 NFS_COPY_NAME(rdata_008A5938) = {"SC_A", {}};

NFS_COPY_RDATA(0x008A5940)
const Rdata_008A5940 NFS_COPY_NAME(rdata_008A5940) = {"SC_W", {}};

NFS_COPY_RDATA(0x008A5948)
const Rdata_008A5948 NFS_COPY_NAME(rdata_008A5948) = {"FE_ACTION_DOWN", {}};

NFS_COPY_RDATA(0x008A5958)
const Rdata_008A5958 NFS_COPY_NAME(rdata_008A5958) = {"FE_ACTION_UP", {}};

NFS_COPY_RDATA(0x008A5968)
const Rdata_008A5968 NFS_COPY_NAME(rdata_008A5968) = "FE_ACTION_RIGHT";

NFS_COPY_RDATA(0x008A5978)
const Rdata_008A5978 NFS_COPY_NAME(rdata_008A5978) = {"FE_ACTION_LEFT", {}};

NFS_COPY_RDATA(0x008A5988)
const Rdata_008A5988 NFS_COPY_NAME(rdata_008A5988) = "CAM_ACTION_PULLBACK";

NFS_COPY_RDATA(0x008A599C)
const Rdata_008A599C NFS_COPY_NAME(rdata_008A599C) = "CAM_ACTION_LOOKBACK";

NFS_COPY_RDATA(0x008A59B0)
const Rdata_008A59B0 NFS_COPY_NAME(rdata_008A59B0) = {"CAM_ACTION_CHANGE", {}};

NFS_COPY_RDATA(0x008A59C4)
const Rdata_008A59C4 NFS_COPY_NAME(rdata_008A59C4) = {"FE_ACTION_B2", {}};

NFS_COPY_RDATA(0x008A59D4)
const Rdata_008A59D4 NFS_COPY_NAME(rdata_008A59D4) = {"GAME_ACTION_RESET", {}};

NFS_COPY_RDATA(0x008A59E8)
const Rdata_008A59E8 NFS_COPY_NAME(rdata_008A59E8) = "GAME_ACTION_SHIFTUP";

NFS_COPY_RDATA(0x008A59FC)
const Rdata_008A59FC NFS_COPY_NAME(rdata_008A59FC) = {
    "GAME_ACTION_SHIFTDOWN", {}
};

NFS_COPY_RDATA(0x008A5A14)
const Rdata_008A5A14 NFS_COPY_NAME(rdata_008A5A14) = "GAME_ACTION_NOS";

NFS_COPY_RDATA(0x008A5A24)
const Rdata_008A5A24 NFS_COPY_NAME(rdata_008A5A24) = "GAME_ACTION_GAMEBREAKER";

NFS_COPY_RDATA(0x008A5A3C)
const Rdata_008A5A3C NFS_COPY_NAME(rdata_008A5A3C) = {
    "GAME_ACTION_HANDBRAKE", {}
};

NFS_COPY_RDATA(0x008A5A54)
const Rdata_008A5A54 NFS_COPY_NAME(rdata_008A5A54) = {
    "GAME_ACTION_STEERRIGHT", {}
};

NFS_COPY_RDATA(0x008A5A6C)
const Rdata_008A5A6C NFS_COPY_NAME(rdata_008A5A6C) = {
    "GAME_ACTION_STEERLEFT", {}
};

NFS_COPY_RDATA(0x008A5A84)
const Rdata_008A5A84 NFS_COPY_NAME(rdata_008A5A84) = {"GAME_ACTION_BRAKE", {}};

NFS_COPY_RDATA(0x008A5A98)
const Rdata_008A5A98 NFS_COPY_NAME(rdata_008A5A98) = "GAME_ACTION_GAS";

NFS_COPY_RDATA(0x008A6244)
const Rdata_008A6244 NFS_COPY_NAME(rdata_008A6244) = {"HUDACTION_NEXTSONG", {}};

NFS_COPY_RDATA(0x008A6258)
const Rdata_008A6258 NFS_COPY_NAME(rdata_008A6258) = {"HUDACTION_SKIPNIS", {}};

NFS_COPY_RDATA(0x008A626C)
const Rdata_008A626C NFS_COPY_NAME(rdata_008A626C) = "HUDACTION_PAD_RIGHT";

NFS_COPY_RDATA(0x008A6280)
const Rdata_008A6280 NFS_COPY_NAME(rdata_008A6280) = {"HUDACTION_PAD_DOWN", {}};

NFS_COPY_RDATA(0x008A6294)
const Rdata_008A6294 NFS_COPY_NAME(rdata_008A6294) = {"HUDACTION_PAD_LEFT", {}};

NFS_COPY_RDATA(0x008A62A8)
const Rdata_008A62A8 NFS_COPY_NAME(rdata_008A62A8) = {
    "HUDACTION_ENGAGE_EVENT", {}
};

NFS_COPY_RDATA(0x008A62C0)
const Rdata_008A62C0 NFS_COPY_NAME(rdata_008A62C0) = {
    "HUDACTION_PAUSEREQUEST", {}
};

NFS_COPY_RDATA(0x008AFB80)
const Rdata_008AFB80 NFS_COPY_NAME(rdata_008AFB80) = {
    "ERROR: failed to create a DInput object\012", {}
};


NFS_COPY_RDATA(0x008AA27C)
const input::InputPlayerTypeName NFS_COPY_NAME(inputPlayerTypeName) = "InputPlayer";
NFS_COPY_ALIAS(rdata_008AA27C, inputPlayerTypeName, 0);

}  // namespace nfs::copy

namespace nfs::copy {

using logitechWheelDeviceTokenStorage = char[8];
NFS_COPY_RDATA(0x008A7A60)
const logitechWheelDeviceTokenStorage NFS_COPY_NAME(logitechWheelDeviceToken) = "LGWheel";

}  // namespace nfs::copy
