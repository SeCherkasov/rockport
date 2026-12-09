// .rdata: array.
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
#include "game/array/road_array_tables.h"
#include "game/array/original_data/objects.h"
#include "game/array/policy_base_tables.h"

namespace nfs::copy {

NFS_COPY_CODE(4378192);
NFS_COPY_CODE(4343072);
NFS_COPY_CODE(4343088);
NFS_COPY_CODE(4343040);
NFS_COPY_CODE(4343056);
NFS_COPY_CODE(4240960);
NFS_COPY_CODE(4378352);
NFS_COPY_CODE(4343872);
NFS_COPY_CODE(4343920);
NFS_COPY_CODE(4305600);
NFS_COPY_CODE(4241728);
NFS_COPY_CODE(4241744);

NFS_COPY_RDATA(0x0089157C)
const Array42c990TableStorage NFS_COPY_NAME(array42c990Table) = {
    &nfs_code_4378192, &nfs_code_4343072, &nfs_code_4343088,
    &nfs_code_4343040, &nfs_code_4343056, &nfs_code_4240960
};
NFS_COPY_ALIAS(rdata_0089157C, array42c990Table, 0);

NFS_COPY_RDATA(0x00891594)
const RoadCellArrayTableStorage NFS_COPY_NAME(roadCellArrayTable) = {
    &nfs_code_4378352, &nfs_code_4343872, &nfs_code_4343920,
    &nfs_code_4305600, &nfs_code_4241728, &nfs_code_4241744
};
NFS_COPY_ALIAS(rdata_00891594, roadCellArrayTable, 0);


NFS_COPY_CODE(6571808);
NFS_COPY_CODE(6571840);

NFS_COPY_CODE(6459088);
NFS_COPY_CODE(6459136);
NFS_COPY_CODE(6552624);
NFS_COPY_CODE(6552640);
NFS_COPY_CODE(6552656);
NFS_COPY_CODE(6552672);
NFS_COPY_CODE(6552800);
NFS_COPY_CODE(6552816);
NFS_COPY_CODE(6552832);
NFS_COPY_CODE(6552848);

using sequencerTimingPolicyTablesSlots = NfsCodePtr[12];
NFS_COPY_RDATA(0x008A7DE8)
const sequencerTimingPolicyTablesSlots NFS_COPY_NAME(sequencerTimingPolicyTables) = {
    &nfs_code_6571808, &nfs_code_6552656, &nfs_code_6552672, &nfs_code_6552624,
    &nfs_code_6552640, &nfs_code_6459136, &nfs_code_6571840, &nfs_code_6552832,
    &nfs_code_6552848, &nfs_code_6552800, &nfs_code_6552816, &nfs_code_6459088,
};
NFS_COPY_ALIAS(rdata_008A7DE8, sequencerTimingPolicyTables, 0);

NFS_COPY_ALIAS(rdata_008A7E00, sequencerTimingPolicyTables, 0x18);

NFS_COPY_CODE(6574384);
NFS_COPY_CODE(6574416);
NFS_COPY_CODE(6736496);
NFS_COPY_CODE(6736544);
NFS_COPY_CODE(6736624);
NFS_COPY_CODE(6736672);
NFS_COPY_CODE(6736736);
NFS_COPY_CODE(6736832);
NFS_COPY_CODE(6736880);
NFS_COPY_CODE(6736928);
NFS_COPY_CODE(6736976);
NFS_COPY_CODE(6737024);
NFS_COPY_CODE(6737072);
NFS_COPY_CODE(6737120);
NFS_COPY_CODE(6737168);
NFS_COPY_CODE(6737232);
NFS_COPY_CODE(6737280);
NFS_COPY_CODE(6737328);
NFS_COPY_CODE(6737824);
NFS_COPY_CODE(6789600);
NFS_COPY_CODE(6789616);
NFS_COPY_CODE(6789632);
NFS_COPY_CODE(6789648);
NFS_COPY_CODE(6789696);
NFS_COPY_CODE(6789712);
NFS_COPY_CODE(6789728);
NFS_COPY_CODE(6789744);
NFS_COPY_CODE(6789872);
NFS_COPY_CODE(6789888);
NFS_COPY_CODE(6789904);
NFS_COPY_CODE(6789920);
NFS_COPY_CODE(6790048);
NFS_COPY_CODE(6790064);
NFS_COPY_CODE(6790080);
NFS_COPY_CODE(6790096);
NFS_COPY_CODE(6790144);
NFS_COPY_CODE(6790160);
NFS_COPY_CODE(6790176);
NFS_COPY_CODE(6790192);
NFS_COPY_CODE(6790320);
NFS_COPY_CODE(6790336);
NFS_COPY_CODE(6790352);
NFS_COPY_CODE(6790368);
NFS_COPY_CODE(6790496);
NFS_COPY_CODE(6790512);
NFS_COPY_CODE(6790528);
NFS_COPY_CODE(6790544);
NFS_COPY_CODE(6790672);
NFS_COPY_CODE(6790688);
NFS_COPY_CODE(6790704);
NFS_COPY_CODE(6790720);
NFS_COPY_CODE(6790848);
NFS_COPY_CODE(6790864);
NFS_COPY_CODE(6790880);
NFS_COPY_CODE(6790896);
NFS_COPY_CODE(6791024);
NFS_COPY_CODE(6791040);
NFS_COPY_CODE(6791056);
NFS_COPY_CODE(6791072);
NFS_COPY_CODE(6791200);
NFS_COPY_CODE(6791216);
NFS_COPY_CODE(6791232);
NFS_COPY_CODE(6791248);
NFS_COPY_CODE(6791376);
NFS_COPY_CODE(6791392);
NFS_COPY_CODE(6791408);
NFS_COPY_CODE(6791424);
NFS_COPY_CODE(6791472);
NFS_COPY_CODE(6791488);
NFS_COPY_CODE(6791504);
NFS_COPY_CODE(6791520);
NFS_COPY_CODE(6791648);
NFS_COPY_CODE(6791664);
NFS_COPY_CODE(6791680);
NFS_COPY_CODE(6791696);
NFS_COPY_CODE(6791824);
NFS_COPY_CODE(6791840);
NFS_COPY_CODE(6791856);
NFS_COPY_CODE(6791872);
NFS_COPY_CODE(6792000);
NFS_COPY_CODE(6792016);
NFS_COPY_CODE(6792032);
NFS_COPY_CODE(6792048);
NFS_COPY_CODE(6792176);
NFS_COPY_CODE(6792192);
NFS_COPY_CODE(6792208);
NFS_COPY_CODE(6792224);
NFS_COPY_CODE(6792352);
NFS_COPY_CODE(6792368);
NFS_COPY_CODE(6792384);
NFS_COPY_CODE(6792400);
NFS_COPY_CODE(6792528);
NFS_COPY_CODE(6792544);
NFS_COPY_CODE(6792560);
NFS_COPY_CODE(6792576);
NFS_COPY_CODE(6793408);
NFS_COPY_CODE(6793424);
NFS_COPY_CODE(6793440);
NFS_COPY_CODE(6793456);
NFS_COPY_CODE(6819120);
NFS_COPY_CODE(6819152);
NFS_COPY_CODE(6819184);
NFS_COPY_CODE(6819216);
NFS_COPY_CODE(6819248);
NFS_COPY_CODE(6819280);
NFS_COPY_CODE(6819312);
NFS_COPY_CODE(6819344);
NFS_COPY_CODE(6819376);
NFS_COPY_CODE(6819408);
NFS_COPY_CODE(6819440);
NFS_COPY_CODE(6819472);
NFS_COPY_CODE(6819504);
NFS_COPY_CODE(6819536);
NFS_COPY_CODE(6819568);
NFS_COPY_CODE(6819600);
NFS_COPY_CODE(6819632);
NFS_COPY_CODE(6819664);
NFS_COPY_CODE(6819696);
NFS_COPY_CODE(6819728);
NFS_COPY_CODE(6819760);

NFS_COPY_RDATA(0x008A7E80)
const Rdata_008A7E80 NFS_COPY_NAME(rdata_008A7E80) = {
    &nfs_code_6574384, &nfs_code_6552656, &nfs_code_6552672, &nfs_code_6552624,
    &nfs_code_6552640, &nfs_code_6459136, &nfs_code_6574416, &nfs_code_6552832,
    &nfs_code_6552848, &nfs_code_6552800, &nfs_code_6552816, &nfs_code_6459088
};

NFS_COPY_RDATA(0x008AA2D4)
const Rdata_008AA2D4 NFS_COPY_NAME(rdata_008AA2D4) = {
    &nfs_code_6819120, &nfs_code_6789632, &nfs_code_6789648, &nfs_code_6789600,
    &nfs_code_6789616, &nfs_code_6459088, &nfs_code_6819152, &nfs_code_6790080,
    &nfs_code_6790096, &nfs_code_6790048, &nfs_code_6790064, &nfs_code_6459088,
    &nfs_code_6819184, &nfs_code_6552832, &nfs_code_6552848, &nfs_code_6552800,
    &nfs_code_6552816, &nfs_code_6459088, &nfs_code_6819216, &nfs_code_6790176,
    &nfs_code_6790192, &nfs_code_6790144, &nfs_code_6790160, &nfs_code_6736624,
    &nfs_code_6819248, &nfs_code_6790352, &nfs_code_6790368, &nfs_code_6790320,
    &nfs_code_6790336, &nfs_code_6736672, &nfs_code_6819280, &nfs_code_6790528,
    &nfs_code_6790544, &nfs_code_6790496, &nfs_code_6790512, &nfs_code_6736736,
    &nfs_code_6819312, &nfs_code_6790704, &nfs_code_6790720, &nfs_code_6790672,
    &nfs_code_6790688, &nfs_code_6736832, &nfs_code_6819344, &nfs_code_6790880,
    &nfs_code_6790896, &nfs_code_6790848, &nfs_code_6790864, &nfs_code_6736880,
    &nfs_code_6819376, &nfs_code_6791056, &nfs_code_6791072, &nfs_code_6791024,
    &nfs_code_6791040, &nfs_code_6736928, &nfs_code_6819408, &nfs_code_6791232,
    &nfs_code_6791248, &nfs_code_6791200, &nfs_code_6791216, &nfs_code_6736976,
    &nfs_code_6819440, &nfs_code_6791408, &nfs_code_6791424, &nfs_code_6791376,
    &nfs_code_6791392, &nfs_code_6459088, &nfs_code_6819472, &nfs_code_6791504,
    &nfs_code_6791520, &nfs_code_6791472, &nfs_code_6791488, &nfs_code_6737024,
    &nfs_code_6819504, &nfs_code_6791680, &nfs_code_6791696, &nfs_code_6791648,
    &nfs_code_6791664, &nfs_code_6737072, &nfs_code_6819536, &nfs_code_6791856,
    &nfs_code_6791872, &nfs_code_6791824, &nfs_code_6791840, &nfs_code_6737120,
    &nfs_code_6819568, &nfs_code_6792032, &nfs_code_6792048, &nfs_code_6792000,
    &nfs_code_6792016, &nfs_code_6737168, &nfs_code_6819600, &nfs_code_6792208,
    &nfs_code_6792224, &nfs_code_6792176, &nfs_code_6792192, &nfs_code_6737232,
    &nfs_code_6819632, &nfs_code_6792384, &nfs_code_6792400, &nfs_code_6792352,
    &nfs_code_6792368, &nfs_code_6737280, &nfs_code_6819664, &nfs_code_6792560,
    &nfs_code_6792576, &nfs_code_6792528, &nfs_code_6792544, &nfs_code_6737328,
    &nfs_code_6819696, &nfs_code_6793440, &nfs_code_6793456, &nfs_code_6793408,
    &nfs_code_6793424, &nfs_code_6737824, &nfs_code_6819728, &nfs_code_6789728,
    &nfs_code_6789744, &nfs_code_6789696, &nfs_code_6789712, &nfs_code_6736496,
    &nfs_code_6819760, &nfs_code_6789904, &nfs_code_6789920, &nfs_code_6789872,
    &nfs_code_6789888, &nfs_code_6736544
};

NFS_COPY_CODE(6459072);
NFS_COPY_CODE(6459120);
NFS_COPY_CODE(6459568);
NFS_COPY_CODE(6459600);
NFS_COPY_CODE(6508160);
NFS_COPY_CODE(6508192);
NFS_COPY_CODE(7348880);
NFS_COPY_CODE(7348896);
NFS_COPY_CODE(7349200);
NFS_COPY_CODE(7349216);
NFS_COPY_CODE(7349456);
NFS_COPY_CODE(7349488);
NFS_COPY_CODE(7361392);
NFS_COPY_CODE(7361552);
NFS_COPY_CODE(8147456);

using MessageArrayPolicyTables = NfsCodePtr[12];
static_assert(sizeof(MessageArrayPolicyTables) == 0x30);
NFS_COPY_RDATA(0x008A7A6C)
const MessageArrayPolicyTables NFS_COPY_NAME(messageArrayPolicyTables) = {
    &nfs_code_6459568, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_6508160,
    &nfs_code_6459072, &nfs_code_6459088, &nfs_code_6459600, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_6508192, &nfs_code_6459120, &nfs_code_6459136,
};
NFS_COPY_ALIAS(rdata_008A7A6C, messageArrayPolicyTables, 0);

using SpeechArrayPolicyTables = NfsCodePtr[12];
static_assert(sizeof(SpeechArrayPolicyTables) == 0x30);
NFS_COPY_RDATA(0x008B1F70)
const SpeechArrayPolicyTables NFS_COPY_NAME(rdata_008B1F70) = {
    &nfs_code_7349456, &nfs_code_8147456, &nfs_code_8147456, &nfs_code_7361392,
    &nfs_code_7348880, &nfs_code_7348896, &nfs_code_7349488, &nfs_code_8147456,
    &nfs_code_8147456, &nfs_code_7361552, &nfs_code_7349200, &nfs_code_7349216,
};

NFS_COPY_CODE(4242528);
NFS_COPY_CODE(8147456);
NFS_COPY_CODE(4304688);
NFS_COPY_CODE(4240944);
NFS_COPY_CODE(4240960);
NFS_COPY_CODE(4242560);
NFS_COPY_CODE(4305600);
NFS_COPY_CODE(4241728);
NFS_COPY_CODE(4241744);
NFS_COPY_CODE(4242592);
NFS_COPY_CODE(4305808);
NFS_COPY_CODE(4241824);
NFS_COPY_CODE(4241840);
using Rdata_00890EC8Storage = NfsCodePtr[18];
NFS_COPY_RDATA(0x00890EC8)
constinit const Rdata_00890EC8Storage NFS_COPY_NAME(rdata_00890EC8) = {
        &nfs_code_4242528, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_4304688, &nfs_code_4240944, &nfs_code_4240960,
        &nfs_code_4242560, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_4305600, &nfs_code_4241728, &nfs_code_4241744,
        &nfs_code_4242592, &nfs_code_8147456, &nfs_code_8147456,
        &nfs_code_4305808, &nfs_code_4241824, &nfs_code_4241840
};

}  // namespace nfs::copy
