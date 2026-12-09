// .data: message.
//
// The original's .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.odata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/message/original_data/objects.h"

#include "game/frontend/screens/unpause_event.h"
#include "game/init/events/race_nis_event.h"
#include "game/message/events/event_callback_tables.h"
#include <bit>

namespace nfs::copy {

constexpr uint32_t kSequencerNoStepDurationBits = 0x7ff00000u;
static_assert(std::bit_cast<uint32_t>(std::bit_cast<float>(kSequencerNoStepDurationBits)) ==
              kSequencerNoStepDurationBits);
NFS_COPY_DATA(0x008F5964)
float NFS_COPY_NAME(sequencerNoStepDuration) = std::bit_cast<float>(kSequencerNoStepDurationBits);
NFS_COPY_ALIAS(data_008F5964, sequencerNoStepDuration, 0);

NFS_COPY_REF(rdata_008A5AA8);
NFS_COPY_REF(rdata_008A5AB8);
NFS_COPY_REF(rdata_008A5ACC);
NFS_COPY_REF(rdata_008A5ADC);
NFS_COPY_REF(rdata_008A5AF4);
NFS_COPY_REF(rdata_008A5B10);
NFS_COPY_REF(rdata_008A5B2C);
NFS_COPY_REF(rdata_008A5B44);
NFS_COPY_REF(rdata_008A5B5C);
NFS_COPY_REF(rdata_008A5B74);
NFS_COPY_REF(rdata_008A5B8C);
NFS_COPY_REF(rdata_008A5BA4);
NFS_COPY_REF(rdata_008A5BBC);
NFS_COPY_REF(rdata_008A5BD4);
NFS_COPY_REF(rdata_008A5BEC);
NFS_COPY_REF(rdata_008A5C04);
NFS_COPY_REF(rdata_008A5C1C);
NFS_COPY_REF(rdata_008A5C34);
NFS_COPY_REF(rdata_008A5C4C);
NFS_COPY_REF(rdata_008A5C68);
NFS_COPY_REF(rdata_008A5C84);
NFS_COPY_REF(rdata_008A5CA0);
NFS_COPY_REF(rdata_008A5CBC);
NFS_COPY_REF(rdata_008A5CD4);
NFS_COPY_REF(rdata_008A5CE8);
NFS_COPY_REF(rdata_008A5D00);
NFS_COPY_REF(rdata_008A5D14);
NFS_COPY_REF(rdata_008A5D2C);
NFS_COPY_REF(rdata_008A5D44);
NFS_COPY_REF(rdata_008A5D58);
NFS_COPY_REF(rdata_008A5D6C);
NFS_COPY_REF(rdata_008A5D84);
NFS_COPY_REF(rdata_008A5D9C);
NFS_COPY_REF(rdata_008A5DB4);
NFS_COPY_REF(rdata_008A5DCC);
NFS_COPY_REF(rdata_008A5DE0);
NFS_COPY_REF(rdata_008A5DF4);
NFS_COPY_REF(rdata_008A5E04);
NFS_COPY_REF(rdata_008A5E18);
NFS_COPY_REF(rdata_008A5E2C);
NFS_COPY_REF(rdata_008A5E3C);
NFS_COPY_REF(rdata_008A5E4C);
NFS_COPY_REF(rdata_008A5E5C);
NFS_COPY_REF(rdata_008A5E70);
NFS_COPY_REF(rdata_008A5E8C);
NFS_COPY_REF(rdata_008A5EA4);
NFS_COPY_REF(rdata_008A5EB4);
NFS_COPY_REF(rdata_008A5EC4);
NFS_COPY_REF(rdata_008A5ED4);
NFS_COPY_REF(rdata_008A5EE4);
NFS_COPY_REF(rdata_008A5EF4);
NFS_COPY_REF(rdata_008A5F04);
NFS_COPY_REF(rdata_008A5F1C);
NFS_COPY_REF(rdata_008A5F30);
NFS_COPY_REF(rdata_008A5F40);
NFS_COPY_REF(rdata_008A5F50);
NFS_COPY_REF(rdata_008A5F68);
NFS_COPY_REF(rdata_008A5F7C);
NFS_COPY_REF(rdata_008A5F9C);
NFS_COPY_REF(rdata_008A5FB8);
NFS_COPY_REF(rdata_008A5FD4);
NFS_COPY_REF(rdata_008A5FEC);
NFS_COPY_REF(rdata_008A6000);
NFS_COPY_REF(rdata_008A601C);
NFS_COPY_REF(rdata_008A6034);
NFS_COPY_REF(rdata_008A6048);
NFS_COPY_REF(rdata_008A6060);
NFS_COPY_REF(rdata_008A6074);
NFS_COPY_REF(rdata_008A6090);
NFS_COPY_REF(rdata_008A60A8);
NFS_COPY_REF(rdata_008A60C0);
NFS_COPY_REF(rdata_008A60D8);
NFS_COPY_REF(rdata_008A60F0);
NFS_COPY_REF(rdata_008A6108);
NFS_COPY_REF(rdata_008A6120);
NFS_COPY_REF(rdata_008A6134);
NFS_COPY_REF(rdata_008A614C);
NFS_COPY_REF(rdata_008A6168);
NFS_COPY_REF(rdata_008A6184);
NFS_COPY_REF(rdata_008A619C);
NFS_COPY_REF(rdata_008A61B4);
NFS_COPY_REF(rdata_008A61D0);
NFS_COPY_REF(rdata_008A61E8);
NFS_COPY_REF(rdata_008A6200);
NFS_COPY_REF(rdata_008A6218);
NFS_COPY_REF(rdata_008A622C);
NFS_COPY_REF(rdata_008A6244);
NFS_COPY_REF(rdata_008A6258);
NFS_COPY_REF(rdata_008A626C);
NFS_COPY_REF(rdata_008A6280);
NFS_COPY_REF(rdata_008A6294);
NFS_COPY_REF(rdata_008A62A8);
NFS_COPY_REF(rdata_008A62C0);
NFS_COPY_REF(rdata_008A62D8);
NFS_COPY_REF(rdata_008A62F0);
NFS_COPY_REF(rdata_008A6308);
NFS_COPY_REF(rdata_008A6320);
NFS_COPY_REF(rdata_008A6338);
NFS_COPY_REF(rdata_008A6350);
NFS_COPY_REF(rdata_008A6368);
NFS_COPY_REF(rdata_008A6380);
NFS_COPY_REF(rdata_008A6398);
NFS_COPY_REF(rdata_008A63B0);
NFS_COPY_REF(rdata_008A63CC);
NFS_COPY_REF(rdata_008A63E4);
NFS_COPY_REF(rdata_008A63FC);
NFS_COPY_REF(rdata_008A6414);
NFS_COPY_REF(rdata_008A642C);
NFS_COPY_REF(rdata_008A6444);
NFS_COPY_REF(rdata_008A6458);
NFS_COPY_REF(rdata_008A6470);
NFS_COPY_REF(rdata_008A6484);
NFS_COPY_REF(rdata_008A6498);
NFS_COPY_REF(rdata_008A64AC);
NFS_COPY_REF(rdata_008A64C4);
NFS_COPY_REF(rdata_008A64DC);
NFS_COPY_REF(rdata_008A64F4);
NFS_COPY_REF(rdata_008A6508);
NFS_COPY_REF(rdata_008A651C);
NFS_COPY_REF(rdata_008A6534);
NFS_COPY_REF(rdata_008A654C);
NFS_COPY_REF(rdata_008A6564);
NFS_COPY_REF(rdata_008A657C);
NFS_COPY_REF(rdata_008A658C);
NFS_COPY_REF(rdata_008A659C);
NFS_COPY_REF(rdata_008A65B0);
NFS_COPY_REF(rdata_008A65C4);
NFS_COPY_REF(rdata_008A65D4);
NFS_COPY_REF(rdata_008A65EC);
NFS_COPY_REF(rdata_008A6600);
NFS_COPY_REF(rdata_008A6618);
NFS_COPY_REF(rdata_008A6630);
NFS_COPY_REF(rdata_008A6644);
NFS_COPY_REF(rdata_008A6654);
NFS_COPY_REF(rdata_008A666C);
NFS_COPY_REF(rdata_008A6680);
NFS_COPY_REF(rdata_008A6698);
NFS_COPY_REF(rdata_008A66B0);

NFS_COPY_DATA(0x00902144)
uint32_t NFS_COPY_NAME(data_00902144) = 0xffffffffu;

NFS_COPY_DATA(0x00904B3C)
float NFS_COPY_NAME(data_00904B3C) = 16.0f;

NFS_COPY_DATA(0x00904B40)
float NFS_COPY_NAME(data_00904B40) = 16.0f;

}  // namespace nfs::copy

namespace nfs::message::event_callbacks {

NFS_COPY_CODE(6422352);
NFS_COPY_CODE(6423104);
NFS_COPY_CODE(6423296);
NFS_COPY_CODE(6423936);
NFS_COPY_CODE(6424992);
NFS_COPY_CODE(6425104);
NFS_COPY_CODE(6425152);
NFS_COPY_CODE(6425200);
NFS_COPY_CODE(6425776);
NFS_COPY_CODE(6426352);
NFS_COPY_CODE(6426432);
NFS_COPY_CODE(6426480);
NFS_COPY_CODE(6426544);
NFS_COPY_CODE(6426976);
NFS_COPY_CODE(6427424);
NFS_COPY_CODE(6427552);
NFS_COPY_CODE(6427600);
NFS_COPY_CODE(6427712);
NFS_COPY_CODE(6427936);
NFS_COPY_CODE(6428000);
NFS_COPY_CODE(6428096);
NFS_COPY_CODE(6428288);
NFS_COPY_CODE(6428624);
NFS_COPY_CODE(6428800);
NFS_COPY_CODE(6428928);
NFS_COPY_CODE(6429024);
NFS_COPY_CODE(6429152);
NFS_COPY_CODE(6429616);
NFS_COPY_CODE(6429680);
NFS_COPY_CODE(6429808);
NFS_COPY_CODE(6430032);
NFS_COPY_CODE(6430208);
NFS_COPY_CODE(6430496);
NFS_COPY_CODE(6431088);
NFS_COPY_CODE(6431312);
NFS_COPY_CODE(6431440);
NFS_COPY_CODE(6431648);
NFS_COPY_CODE(6431712);
NFS_COPY_CODE(6431760);
NFS_COPY_CODE(6432048);
NFS_COPY_CODE(6432128);
NFS_COPY_CODE(6432192);
NFS_COPY_CODE(6432480);
NFS_COPY_CODE(6433120);
NFS_COPY_CODE(6433280);
NFS_COPY_CODE(6433328);
NFS_COPY_CODE(6433376);
NFS_COPY_CODE(6433424);
NFS_COPY_CODE(6433472);
NFS_COPY_CODE(6433520);
NFS_COPY_CODE(6433568);
NFS_COPY_CODE(6433616);
NFS_COPY_CODE(6433808);
NFS_COPY_CODE(6433968);
NFS_COPY_CODE(6434032);
NFS_COPY_CODE(6434224);
NFS_COPY_CODE(6434304);
NFS_COPY_CODE(6434352);
NFS_COPY_CODE(6434400);
NFS_COPY_CODE(6434512);
NFS_COPY_CODE(6434608);
NFS_COPY_CODE(6434656);
NFS_COPY_CODE(6434704);
NFS_COPY_CODE(6434896);
NFS_COPY_CODE(6435136);
NFS_COPY_CODE(6435424);
NFS_COPY_CODE(6435712);
NFS_COPY_CODE(6435936);
NFS_COPY_CODE(6436000);
NFS_COPY_CODE(6436080);
NFS_COPY_CODE(6436240);
NFS_COPY_CODE(6436288);
NFS_COPY_CODE(6436432);
NFS_COPY_CODE(6436528);
NFS_COPY_CODE(6436992);
NFS_COPY_CODE(6437040);
NFS_COPY_CODE(6437440);
NFS_COPY_CODE(6437696);
NFS_COPY_CODE(6438080);
NFS_COPY_CODE(6438208);
NFS_COPY_CODE(6438320);
NFS_COPY_CODE(6438608);
NFS_COPY_CODE(6438704);
NFS_COPY_CODE(6440048);
NFS_COPY_CODE(6440336);
NFS_COPY_CODE(6440624);
NFS_COPY_CODE(6440736);
NFS_COPY_CODE(6440896);
NFS_COPY_CODE(6441120);
NFS_COPY_CODE(6441232);
NFS_COPY_CODE(6441360);
NFS_COPY_CODE(6441424);
NFS_COPY_CODE(6441504);
NFS_COPY_CODE(6441936);
NFS_COPY_CODE(6442464);
NFS_COPY_CODE(6442528);
NFS_COPY_CODE(6442672);
NFS_COPY_CODE(6442752);
NFS_COPY_CODE(6442816);
NFS_COPY_CODE(6443040);
NFS_COPY_CODE(6443264);
NFS_COPY_CODE(6443344);
NFS_COPY_CODE(6443408);
NFS_COPY_CODE(6443712);
NFS_COPY_CODE(6443776);
NFS_COPY_CODE(6444064);
NFS_COPY_CODE(6444192);
NFS_COPY_CODE(6444400);
NFS_COPY_CODE(6444480);
NFS_COPY_CODE(6444544);
NFS_COPY_CODE(6444800);
NFS_COPY_CODE(6444880);
NFS_COPY_CODE(6445040);
NFS_COPY_CODE(6445616);
NFS_COPY_CODE(6445936);
NFS_COPY_CODE(6449504);
NFS_COPY_CODE(6449520);
NFS_COPY_CODE(6449536);
NFS_COPY_CODE(6464656);
NFS_COPY_CODE(6464704);
NFS_COPY_CODE(6464800);
NFS_COPY_CODE(6464912);
NFS_COPY_CODE(6465232);
NFS_COPY_CODE(6465280);
NFS_COPY_CODE(6465600);
NFS_COPY_CODE(6465696);
NFS_COPY_CODE(6465920);
NFS_COPY_CODE(6466080);
NFS_COPY_CODE(6466128);
NFS_COPY_CODE(6466528);
NFS_COPY_CODE(6466784);
NFS_COPY_CODE(6466848);
NFS_COPY_CODE(6466960);
NFS_COPY_CODE(6467008);
NFS_COPY_CODE(6467072);
NFS_COPY_CODE(6467120);
NFS_COPY_CODE(6467184);
NFS_COPY_CODE(6467232);
NFS_COPY_CODE(6467472);
NFS_COPY_CODE(6467568);
NFS_COPY_CODE(6467744);
NFS_COPY_CODE(6467792);
NFS_COPY_CODE(6467856);
NFS_COPY_CODE(6467904);
NFS_COPY_CODE(6468336);
NFS_COPY_CODE(6468384);
NFS_COPY_CODE(6468592);
NFS_COPY_CODE(6468656);
NFS_COPY_CODE(6468720);
NFS_COPY_CODE(6468896);
NFS_COPY_CODE(6468992);
NFS_COPY_CODE(6469040);
NFS_COPY_CODE(6469104);
NFS_COPY_CODE(6469296);
NFS_COPY_CODE(6469344);
NFS_COPY_CODE(6469552);
NFS_COPY_CODE(6469632);
NFS_COPY_CODE(6469936);
NFS_COPY_CODE(6470032);
NFS_COPY_CODE(6470400);
NFS_COPY_CODE(6470464);
NFS_COPY_CODE(6470512);
NFS_COPY_CODE(6470576);
NFS_COPY_CODE(6470624);
NFS_COPY_CODE(6470736);
NFS_COPY_CODE(6470784);
NFS_COPY_CODE(6470912);
NFS_COPY_CODE(6470960);
NFS_COPY_CODE(6471072);
NFS_COPY_CODE(6471232);
NFS_COPY_CODE(6471440);
NFS_COPY_CODE(6471552);
NFS_COPY_CODE(6471616);
NFS_COPY_CODE(6471728);
NFS_COPY_CODE(6471792);
NFS_COPY_CODE(6471936);
NFS_COPY_CODE(6471984);
NFS_COPY_CODE(6472064);
NFS_COPY_CODE(6472128);
NFS_COPY_CODE(6472352);
NFS_COPY_CODE(6472816);
NFS_COPY_CODE(6472896);
NFS_COPY_CODE(6473040);
NFS_COPY_CODE(6473088);
NFS_COPY_CODE(6473168);
NFS_COPY_CODE(6473216);
NFS_COPY_CODE(6473344);
NFS_COPY_CODE(6473424);
NFS_COPY_CODE(6473568);
NFS_COPY_CODE(6473648);
NFS_COPY_CODE(6474064);
NFS_COPY_CODE(6474496);
NFS_COPY_CODE(6474640);
NFS_COPY_CODE(6474752);
NFS_COPY_CODE(6474992);
NFS_COPY_CODE(6475072);
NFS_COPY_CODE(6475216);
NFS_COPY_CODE(6475280);
NFS_COPY_CODE(6475424);
NFS_COPY_CODE(6475472);
NFS_COPY_CODE(6475552);
NFS_COPY_CODE(6475600);
NFS_COPY_CODE(6475664);
NFS_COPY_CODE(6475728);
NFS_COPY_CODE(6476032);
NFS_COPY_CODE(6476112);
NFS_COPY_CODE(6476384);
NFS_COPY_CODE(6476464);
NFS_COPY_CODE(6476512);
NFS_COPY_CODE(6476576);
NFS_COPY_CODE(6476624);
NFS_COPY_CODE(6476688);
NFS_COPY_CODE(6476752);
NFS_COPY_CODE(6476832);
NFS_COPY_CODE(6477088);
NFS_COPY_CODE(6477552);
NFS_COPY_CODE(6477632);
NFS_COPY_CODE(6477680);
NFS_COPY_CODE(6477744);
NFS_COPY_CODE(6477984);
NFS_COPY_CODE(6478160);
NFS_COPY_CODE(6478416);
NFS_COPY_CODE(6478480);
NFS_COPY_CODE(6478624);
NFS_COPY_CODE(6478720);
NFS_COPY_CODE(6478960);
NFS_COPY_CODE(6479024);
NFS_COPY_CODE(6479168);
NFS_COPY_CODE(6479232);
NFS_COPY_CODE(6479376);
NFS_COPY_CODE(6479424);
NFS_COPY_CODE(6479552);
NFS_COPY_CODE(6479600);
NFS_COPY_CODE(6479856);
NFS_COPY_CODE(6479936);
NFS_COPY_CODE(6480368);
NFS_COPY_CODE(6480464);
NFS_COPY_CODE(6480672);
NFS_COPY_CODE(6480736);
NFS_COPY_CODE(6480880);
NFS_COPY_CODE(6480944);
NFS_COPY_CODE(6481136);
NFS_COPY_CODE(6481232);
NFS_COPY_CODE(6481424);
NFS_COPY_CODE(6481472);
NFS_COPY_CODE(6481632);
NFS_COPY_CODE(6481728);
NFS_COPY_CODE(6481984);
NFS_COPY_CODE(6482064);
NFS_COPY_CODE(6482208);
NFS_COPY_CODE(6482272);
NFS_COPY_CODE(6482416);
NFS_COPY_CODE(6482480);
NFS_COPY_CODE(6482624);
NFS_COPY_CODE(6482704);
NFS_COPY_CODE(6482896);
NFS_COPY_CODE(6482976);
NFS_COPY_CODE(6483120);
NFS_COPY_CODE(6483184);
NFS_COPY_CODE(6483376);
NFS_COPY_CODE(6483488);
NFS_COPY_CODE(6483920);
NFS_COPY_CODE(6484016);
NFS_COPY_CODE(6484224);
NFS_COPY_CODE(6484320);
NFS_COPY_CODE(6484832);
NFS_COPY_CODE(6484896);
NFS_COPY_CODE(6484960);
NFS_COPY_CODE(6485120);
NFS_COPY_CODE(6485200);
NFS_COPY_CODE(6485344);
NFS_COPY_CODE(6485392);
NFS_COPY_CODE(6485472);
NFS_COPY_CODE(6485520);
NFS_COPY_CODE(6485648);
NFS_COPY_CODE(6486384);
NFS_COPY_CODE(6486464);
NFS_COPY_CODE(6486928);
NFS_COPY_CODE(6487072);
NFS_COPY_CODE(6487328);
NFS_COPY_CODE(6487424);
NFS_COPY_CODE(6487792);
NFS_COPY_CODE(6487936);
NFS_COPY_CODE(6488032);
NFS_COPY_CODE(6488112);
NFS_COPY_CODE(6488160);
NFS_COPY_CODE(6488384);
NFS_COPY_CODE(6488448);
NFS_COPY_CODE(6488624);
NFS_COPY_CODE(6488704);
NFS_COPY_CODE(6488848);
NFS_COPY_CODE(6488896);
NFS_COPY_CODE(6489088);
NFS_COPY_CODE(6489184);
NFS_COPY_CODE(6489248);
NFS_COPY_CODE(6489360);
NFS_COPY_CODE(6489408);
NFS_COPY_CODE(6489520);
NFS_COPY_CODE(6489568);
NFS_COPY_CODE(6489632);
NFS_COPY_CODE(6489680);
NFS_COPY_CODE(6489744);
NFS_COPY_CODE(6489824);
NFS_COPY_CODE(6490512);
NFS_COPY_CODE(6490592);
NFS_COPY_CODE(6490656);
NFS_COPY_CODE(6490768);
NFS_COPY_CODE(6491024);
NFS_COPY_CODE(6491072);
NFS_COPY_CODE(6491152);
NFS_COPY_CODE(6491216);
NFS_COPY_CODE(6491376);
NFS_COPY_CODE(6491424);
NFS_COPY_CODE(6491536);
NFS_COPY_CODE(6491600);
NFS_COPY_CODE(6491712);
NFS_COPY_CODE(6491776);
NFS_COPY_CODE(6491920);
NFS_COPY_CODE(6492000);
NFS_COPY_CODE(6492192);
NFS_COPY_CODE(6492272);
NFS_COPY_CODE(6492560);
NFS_COPY_CODE(6492608);
NFS_COPY_CODE(6492832);
NFS_COPY_CODE(6492880);
NFS_COPY_CODE(6493568);
NFS_COPY_CODE(6493648);
NFS_COPY_CODE(6493904);
NFS_COPY_CODE(6493968);
NFS_COPY_CODE(6494128);
NFS_COPY_CODE(6494224);
NFS_COPY_CODE(6494288);
NFS_COPY_CODE(6494400);
NFS_COPY_CODE(6494528);
NFS_COPY_CODE(6494800);
NFS_COPY_CODE(6495008);
NFS_COPY_CODE(6495424);
NFS_COPY_CODE(6495488);
NFS_COPY_CODE(6495632);
NFS_COPY_CODE(6495680);
NFS_COPY_CODE(6495920);
NFS_COPY_CODE(6495968);
NFS_COPY_CODE(6496080);
NFS_COPY_CODE(6496144);
NFS_COPY_CODE(6496256);
NFS_COPY_CODE(6496320);
NFS_COPY_CODE(6496384);
NFS_COPY_CODE(6496448);
NFS_COPY_CODE(6496544);
NFS_COPY_CODE(6496704);
NFS_COPY_CODE(6496752);
NFS_COPY_CODE(6496880);
NFS_COPY_CODE(6496928);
NFS_COPY_CODE(6497040);
NFS_COPY_CODE(6497136);
NFS_COPY_CODE(6497216);
NFS_COPY_CODE(6519760);
NFS_COPY_CODE(6519856);
NFS_COPY_CODE(6522432);
NFS_COPY_CODE(6522528);
NFS_COPY_CODE(6523376);
NFS_COPY_CODE(6525072);
NFS_COPY_CODE(6525168);
NFS_COPY_CODE(6525536);
NFS_COPY_CODE(6525632);
NFS_COPY_CODE(6525968);
NFS_COPY_CODE(6526048);
NFS_COPY_CODE(6526384);
NFS_COPY_CODE(6526480);
NFS_COPY_CODE(6526864);
NFS_COPY_CODE(6526960);
NFS_COPY_CODE(6527360);
NFS_COPY_CODE(6527472);
NFS_COPY_CODE(6527872);
NFS_COPY_CODE(6527968);
NFS_COPY_CODE(6528544);
NFS_COPY_CODE(6528640);
NFS_COPY_CODE(6529072);
NFS_COPY_CODE(6529168);
NFS_COPY_CODE(6529584);
NFS_COPY_CODE(6529680);
NFS_COPY_CODE(6530256);
NFS_COPY_CODE(6530352);
NFS_COPY_CODE(6532656);
NFS_COPY_CODE(6535488);
NFS_COPY_CODE(6559120);
NFS_COPY_CODE(6559680);
NFS_COPY_CODE(6561088);
NFS_COPY_CODE(6561168);
NFS_COPY_CODE(6562032);
NFS_COPY_CODE(6562560);

// Preserve the zero word after the indexed slots while the old map is linked.
NFS_COPY_DATA(0x008F5F40)
ParallelCallbacks NFS_COPY_NAME(eventRecorderCallbacks) = {
    {
        &nfs_code_6490592, &nfs_code_6474496, &nfs_code_6482896, &nfs_code_6466080,
        &nfs_code_6486928, &nfs_code_6489632, &nfs_code_6496256, &nfs_code_6489360,
        &nfs_code_6475472, &nfs_code_6525536, &nfs_code_6479856, &nfs_code_6497136,
        &nfs_code_6488032, &nfs_code_6493904, &nfs_code_6486384, &nfs_code_6470576,
        &nfs_code_6479168, &nfs_code_6476576, &nfs_code_6485120, &nfs_code_6471936,
        &nfs_code_6530256, &nfs_code_6472064, &nfs_code_6476384, &nfs_code_6476464,
        &nfs_code_6525968, &nfs_code_6469296, &nfs_code_6482416, &nfs_code_6495632,
        &nfs_code_6467856, &nfs_code_6477984, &nfs_code_6473168, &nfs_code_6491152,
        reinterpret_cast<NfsCodePtr>(&nfs::frontend::UnpauseEvent::FromMessage),
        &nfs_code_6467744, &nfs_code_6477552, &nfs_code_6494400, &nfs_code_6478624,
        &nfs_code_6479552, &nfs_code_6480368, &nfs_code_6466784, &nfs_code_6562032,
        &nfs_code_6475424, &nfs_code_6479376, &nfs_code_6474064, &nfs_code_6471552,
        &nfs_code_6478960, &nfs_code_6481424, &nfs_code_6464656, &nfs_code_6465696,
        &nfs_code_6487792, &nfs_code_6525072, &nfs_code_6476032, &nfs_code_6471072,
        &nfs_code_6496320, &nfs_code_6488112, &nfs_code_6523376, &nfs_code_6482208,
        &nfs_code_6467472, &nfs_code_6489184, &nfs_code_6535488, &nfs_code_6474640,
        &nfs_code_6483120, &nfs_code_6527360, &nfs_code_6475216, &nfs_code_6466960,
        &nfs_code_6496544, &nfs_code_6464800, &nfs_code_6492832, &nfs_code_6527872,
        &nfs_code_6532656, &nfs_code_6471728, &nfs_code_6490512, &nfs_code_6495424,
        &nfs_code_6477088, &nfs_code_6488848, &nfs_code_6559680, &nfs_code_6489744,
        &nfs_code_6483920, &nfs_code_6481632, &nfs_code_6491536, nullptr,
        reinterpret_cast<NfsCodePtr>(&::nfs::init::RaceNISEvent::MakeEntry), &nfs_code_6481984,
        &nfs_code_6519760, &nfs_code_6488624, &nfs_code_6484896, &nfs_code_6494224,
        &nfs_code_6484960, &nfs_code_6473344, &nfs_code_6468656, &nfs_code_6496384,
        &nfs_code_6491024, &nfs_code_6466528, &nfs_code_6493568, &nfs_code_6468592,
        &nfs_code_6468336, &nfs_code_6489520, &nfs_code_6478416, &nfs_code_6496880,
        &nfs_code_6471440, &nfs_code_6465232, &nfs_code_6482624, &nfs_code_6526384,
        &nfs_code_6522432, &nfs_code_6477632, &nfs_code_6480880, &nfs_code_6495920,
        &nfs_code_6472352, &nfs_code_6484832, &nfs_code_6467072, &nfs_code_6476688,
        &nfs_code_6485520, &nfs_code_6470912, &nfs_code_6490768, &nfs_code_6473568,
        &nfs_code_6491712, &nfs_code_6492192, &nfs_code_6489088, &nfs_code_6487328,
        &nfs_code_6529584, &nfs_code_6475664, &nfs_code_6469552, &nfs_code_6465920,
        &nfs_code_6470464, &nfs_code_6477744, &nfs_code_6470736, &nfs_code_6480672,
        &nfs_code_6529072, &nfs_code_6485472, &nfs_code_6475552, &nfs_code_6496704,
        &nfs_code_6488384, &nfs_code_6465600, &nfs_code_6469936, &nfs_code_6473040,
        &nfs_code_6491376, &nfs_code_6487936, &nfs_code_6468992, &nfs_code_6494800,
        &nfs_code_6496752, &nfs_code_6470400, &nfs_code_6472816, &nfs_code_6468896,
        &nfs_code_6526864, &nfs_code_6491920, &nfs_code_6561088, &nfs_code_6474992,
        &nfs_code_6481136, &nfs_code_6467184, &nfs_code_6483376, &nfs_code_6485392,
        &nfs_code_6496080, &nfs_code_6497040, &nfs_code_6492560, &nfs_code_6476832,
        &nfs_code_6469040, &nfs_code_6494128, &nfs_code_6485344, &nfs_code_6528544,
        &nfs_code_6562560, &nfs_code_6484224,
    },
    0
};
NFS_COPY_ALIAS(data_008F5F40, eventRecorderCallbacks, 0x0);
NFS_COPY_ALIAS(data_008F6084, eventRecorderCallbacks, 0x144);

// Preserve the zero word after the indexed slots while the old map is linked.
NFS_COPY_DATA(0x008F61C8)
ParallelCallbacks NFS_COPY_NAME(eventLoaderCallbacks) = {
    {
        &nfs_code_6441936, nullptr, &nfs_code_6436432, &nfs_code_6424992, &nfs_code_6438608,
        &nfs_code_6441424, nullptr, &nfs_code_6441232, nullptr, &nfs_code_6433376,
        &nfs_code_6434352, &nfs_code_6445936, nullptr, &nfs_code_6443776, &nfs_code_6438208,
        &nfs_code_6428000, &nfs_code_6434032, &nfs_code_6432128, &nfs_code_6437696,
        &nfs_code_6429024, &nfs_code_6436288, &nfs_code_6429152, nullptr, &nfs_code_6432048,
        &nfs_code_6433424, &nfs_code_6427552, &nfs_code_6436080, &nfs_code_6444544,
        &nfs_code_6426480, &nfs_code_6433120, &nfs_code_6429808, &nfs_code_6442528, nullptr,
        &nfs_code_6426432, nullptr, &nfs_code_6444192, &nfs_code_6433808, &nfs_code_6434304,
        &nfs_code_6434400, &nfs_code_6425104, nullptr, nullptr, &nfs_code_6434224, nullptr,
        &nfs_code_6428800, &nfs_code_6433968, &nfs_code_6435424, &nfs_code_6422352, nullptr,
        nullptr, &nfs_code_6433328, &nfs_code_6431760, &nfs_code_6428624, nullptr,
        &nfs_code_6440048, nullptr, &nfs_code_6436000, &nfs_code_6426352, &nfs_code_6441120,
        nullptr, &nfs_code_6431088, &nfs_code_6436528, &nfs_code_6433568, &nfs_code_6431440,
        &nfs_code_6425152, nullptr, &nfs_code_6423104, &nfs_code_6443408, &nfs_code_6433616,
        nullptr, &nfs_code_6428928, nullptr, &nfs_code_6444480, nullptr, &nfs_code_6440736,
        nullptr, &nfs_code_6441504, &nfs_code_6437040, &nfs_code_6435712, &nfs_code_6442752,
        nullptr, &nfs_code_6438320, &nfs_code_6435936, &nfs_code_6423936, &nfs_code_6440624,
        nullptr, &nfs_code_6444064, nullptr, &nfs_code_6430032, &nfs_code_6426976,
        &nfs_code_6445040, &nfs_code_6442464, nullptr, &nfs_code_6443712, nullptr,
        &nfs_code_6426544, &nfs_code_6441360, &nfs_code_6433280, &nfs_code_6445616, nullptr,
        &nfs_code_6423296, &nfs_code_6436240, &nfs_code_6433472, &nfs_code_6430496,
        &nfs_code_6432480, &nfs_code_6434896, &nfs_code_6444800, nullptr, nullptr,
        &nfs_code_6425200, &nfs_code_6432192, &nfs_code_6438080, &nfs_code_6428288, nullptr,
        &nfs_code_6430208, &nfs_code_6442816, &nfs_code_6443264, nullptr, &nfs_code_6438704,
        &nfs_code_6434704, &nfs_code_6431712, &nfs_code_6427600, nullptr, &nfs_code_6427936,
        nullptr, &nfs_code_6428096, &nfs_code_6434608, &nfs_code_6434656, nullptr,
        &nfs_code_6431648, nullptr, &nfs_code_6440336, nullptr, &nfs_code_6427712,
        &nfs_code_6429680, &nfs_code_6442672, nullptr, nullptr, &nfs_code_6444400, nullptr,
        nullptr, &nfs_code_6429616, nullptr, &nfs_code_6433520, &nfs_code_6443040,
        &nfs_code_6440896, &nfs_code_6431312, &nfs_code_6435136, &nfs_code_6425776,
        &nfs_code_6436992, nullptr, &nfs_code_6444880, nullptr, &nfs_code_6443344, nullptr,
        &nfs_code_6427424, nullptr, nullptr, &nfs_code_6434512, nullptr, &nfs_code_6437440,
    },
    0
};
NFS_COPY_ALIAS(data_008F61C8, eventLoaderCallbacks, 0x0);
NFS_COPY_ALIAS(data_008F61D0, eventLoaderCallbacks, 0x8);
NFS_COPY_ALIAS(data_008F61FC, eventLoaderCallbacks, 0x34);
NFS_COPY_ALIAS(data_008F6224, eventLoaderCallbacks, 0x5C);
NFS_COPY_ALIAS(data_008F6254, eventLoaderCallbacks, 0x8C);
NFS_COPY_ALIAS(data_008F6278, eventLoaderCallbacks, 0xB0);
NFS_COPY_ALIAS(data_008F62B8, eventLoaderCallbacks, 0xF0);
NFS_COPY_ALIAS(data_008F62F8, eventLoaderCallbacks, 0x130);
NFS_COPY_ALIAS(data_008F630C, eventLoaderCallbacks, 0x144);
NFS_COPY_ALIAS(data_008F6328, eventLoaderCallbacks, 0x160);
NFS_COPY_ALIAS(data_008F6344, eventLoaderCallbacks, 0x17C);
NFS_COPY_ALIAS(data_008F6358, eventLoaderCallbacks, 0x190);
NFS_COPY_ALIAS(data_008F637C, eventLoaderCallbacks, 0x1B4);
NFS_COPY_ALIAS(data_008F63A0, eventLoaderCallbacks, 0x1D8);
NFS_COPY_ALIAS(data_008F6404, eventLoaderCallbacks, 0x23C);

// The singleton record shares slot 160; its other three callbacks follow it.
NFS_COPY_DATA(0x008F6450)
ScriptCallbacks NFS_COPY_NAME(eventScriptCallbacks) = {
    {
        &nfs_code_6490656, nullptr, &nfs_code_6482976, &nfs_code_6466128, &nfs_code_6487072,
        &nfs_code_6489680, nullptr, &nfs_code_6489408, nullptr, &nfs_code_6525632,
        &nfs_code_6479936, &nfs_code_6497216, nullptr, &nfs_code_6493968, &nfs_code_6486464,
        &nfs_code_6470624, &nfs_code_6479232, &nfs_code_6476624, &nfs_code_6485200,
        &nfs_code_6471984, &nfs_code_6530352, &nfs_code_6472128, nullptr, &nfs_code_6476512,
        &nfs_code_6526048, &nfs_code_6469344, &nfs_code_6482480, &nfs_code_6495680,
        &nfs_code_6467904, &nfs_code_6478160, &nfs_code_6473216, &nfs_code_6491216, nullptr,
        &nfs_code_6467792, nullptr, &nfs_code_6494528, &nfs_code_6478720, &nfs_code_6479600,
        &nfs_code_6480464, &nfs_code_6466848, nullptr, nullptr, &nfs_code_6479424, nullptr,
        &nfs_code_6471616, &nfs_code_6479024, &nfs_code_6481472, &nfs_code_6464704, nullptr,
        nullptr, &nfs_code_6525168, &nfs_code_6476112, &nfs_code_6471232, nullptr,
        &nfs_code_6488160, nullptr, &nfs_code_6482272, &nfs_code_6467568, &nfs_code_6489248,
        nullptr, &nfs_code_6474752, &nfs_code_6483184, &nfs_code_6527472, &nfs_code_6475280,
        &nfs_code_6467008, nullptr, &nfs_code_6464912, &nfs_code_6492880, &nfs_code_6527968,
        nullptr, &nfs_code_6471792, nullptr, &nfs_code_6495488, nullptr, &nfs_code_6488896,
        nullptr, &nfs_code_6489824, &nfs_code_6484016, &nfs_code_6481728, &nfs_code_6491600,
        nullptr, &nfs_code_6559120, &nfs_code_6482064, &nfs_code_6519856, &nfs_code_6488704,
        nullptr, &nfs_code_6494288, nullptr, &nfs_code_6473424, &nfs_code_6468720,
        &nfs_code_6496448, &nfs_code_6491072, nullptr, &nfs_code_6493648, nullptr,
        &nfs_code_6468384, &nfs_code_6489568, &nfs_code_6478480, &nfs_code_6496928, nullptr,
        &nfs_code_6465280, &nfs_code_6482704, &nfs_code_6526480, &nfs_code_6522528,
        &nfs_code_6477680, &nfs_code_6480944, &nfs_code_6495968, nullptr, nullptr,
        &nfs_code_6467120, &nfs_code_6476752, &nfs_code_6485648, &nfs_code_6470960, nullptr,
        &nfs_code_6473648, &nfs_code_6491776, &nfs_code_6492272, nullptr, &nfs_code_6487424,
        &nfs_code_6529680, &nfs_code_6475728, &nfs_code_6469632, nullptr, &nfs_code_6470512,
        nullptr, &nfs_code_6470784, &nfs_code_6480736, &nfs_code_6529168, nullptr,
        &nfs_code_6475600, nullptr, &nfs_code_6488448, nullptr, &nfs_code_6470032,
        &nfs_code_6473088, &nfs_code_6491424, nullptr, nullptr, &nfs_code_6495008, nullptr,
        nullptr, &nfs_code_6472896, nullptr, &nfs_code_6526960, &nfs_code_6492000,
        &nfs_code_6561168, &nfs_code_6475072, &nfs_code_6481232, &nfs_code_6467232,
        &nfs_code_6483488, nullptr, &nfs_code_6496144, nullptr, &nfs_code_6492608, nullptr,
        &nfs_code_6469104, nullptr, nullptr, &nfs_code_6528640, nullptr, &nfs_code_6484320,
    },
    {
        &nfs_code_6449504, &nfs_code_6449520, &nfs_code_6449536,
    }
};
NFS_COPY_ALIAS(data_008F6450, eventScriptCallbacks, 0x0);
NFS_COPY_ALIAS(data_008F6458, eventScriptCallbacks, 0x8);
NFS_COPY_ALIAS(data_008F6484, eventScriptCallbacks, 0x34);
NFS_COPY_ALIAS(data_008F64AC, eventScriptCallbacks, 0x5C);
NFS_COPY_ALIAS(data_008F64DC, eventScriptCallbacks, 0x8C);
NFS_COPY_ALIAS(data_008F6500, eventScriptCallbacks, 0xB0);
NFS_COPY_ALIAS(data_008F6540, eventScriptCallbacks, 0xF0);
NFS_COPY_ALIAS(data_008F6580, eventScriptCallbacks, 0x130);
NFS_COPY_ALIAS(data_008F6594, eventScriptCallbacks, 0x144);
NFS_COPY_ALIAS(data_008F65B0, eventScriptCallbacks, 0x160);
NFS_COPY_ALIAS(data_008F65CC, eventScriptCallbacks, 0x17C);
NFS_COPY_ALIAS(data_008F65E0, eventScriptCallbacks, 0x190);
NFS_COPY_ALIAS(data_008F6604, eventScriptCallbacks, 0x1B4);
NFS_COPY_ALIAS(data_008F6628, eventScriptCallbacks, 0x1D8);
NFS_COPY_ALIAS(data_008F668C, eventScriptCallbacks, 0x23C);
NFS_COPY_ALIAS(data_008F66D0, eventScriptCallbacks, 0x280);

}  // namespace nfs::message::event_callbacks

namespace nfs::copy {

NFS_COPY_DATA(0x008F6728)
Data_008F6728 NFS_COPY_NAME(data_008F6728) = {
    {
        {0u, rdata_008A66B0_ref},
        {1u, rdata_008A6698_ref},
        {2u, rdata_008A6680_ref},
        {3u, rdata_008A666C_ref},
        {4u, rdata_008A6654_ref},
        {5u, rdata_008A6644_ref},
        {6u, rdata_008A6630_ref},
        {7u, rdata_008A6618_ref},
        {8u, rdata_008A6600_ref},
        {9u, rdata_008A65EC_ref},
        {10u, rdata_008A65D4_ref},
        {11u, rdata_008A65C4_ref},
        {12u, rdata_008A65B0_ref},
        {13u, rdata_008A659C_ref},
        {14u, rdata_008A658C_ref},
        {15u, rdata_008A657C_ref},
        {16u, rdata_008A6564_ref},
        {17u, rdata_008A654C_ref},
        {18u, rdata_008A6534_ref},
        {19u, rdata_008A651C_ref},
        {20u, rdata_008A6508_ref},
        {21u, rdata_008A64F4_ref},
        {22u, rdata_008A64DC_ref},
        {23u, rdata_008A64C4_ref},
        {24u, rdata_008A64AC_ref},
        {25u, rdata_008A6498_ref},
        {26u, rdata_008A6484_ref},
        {27u, rdata_008A6470_ref},
        {28u, rdata_008A6458_ref},
        {29u, rdata_008A6444_ref},
        {30u, rdata_008A642C_ref},
        {31u, rdata_008A6414_ref},
        {32u, rdata_008A63FC_ref},
        {33u, rdata_008A63E4_ref},
        {34u, rdata_008A63CC_ref},
        {35u, rdata_008A63B0_ref},
        {36u, rdata_008A6398_ref},
        {37u, rdata_008A6380_ref},
        {38u, rdata_008A6368_ref},
        {39u, rdata_008A6350_ref},
        {40u, rdata_008A6338_ref},
        {41u, rdata_008A6320_ref},
        {42u, rdata_008A6308_ref},
        {43u, rdata_008A62F0_ref},
        {44u, rdata_008A62D8_ref},
        {45u, rdata_008A62C0_ref},
        {46u, rdata_008A62A8_ref},
        {47u, rdata_008A6294_ref},
        {48u, rdata_008A6280_ref},
        {49u, rdata_008A626C_ref},
        {50u, rdata_008A6258_ref},
        {51u, rdata_008A6244_ref},
        {52u, rdata_008A622C_ref},
        {53u, rdata_008A6218_ref},
        {54u, rdata_008A6200_ref},
        {55u, rdata_008A61E8_ref},
        {56u, rdata_008A61D0_ref},
        {57u, rdata_008A61B4_ref},
        {58u, rdata_008A619C_ref},
        {59u, rdata_008A6184_ref},
        {60u, rdata_008A6168_ref},
        {61u, rdata_008A614C_ref},
        {62u, rdata_008A6134_ref},
        {63u, rdata_008A6120_ref},
        {64u, rdata_008A6108_ref},
        {65u, rdata_008A60F0_ref},
        {66u, rdata_008A60D8_ref},
        {67u, rdata_008A60C0_ref},
        {68u, rdata_008A60A8_ref},
        {69u, rdata_008A6090_ref},
        {70u, rdata_008A6074_ref},
        {71u, rdata_008A6060_ref},
        {72u, rdata_008A6048_ref},
        {73u, rdata_008A6034_ref},
        {74u, rdata_008A601C_ref},
        {75u, rdata_008A6000_ref},
        {76u, rdata_008A5FEC_ref},
        {77u, rdata_008A5FD4_ref},
        {78u, rdata_008A5FB8_ref},
        {79u, rdata_008A5F9C_ref},
        {80u, rdata_008A5F7C_ref},
        {81u, rdata_008A5F68_ref},
        {82u, rdata_008A5F50_ref},
        {83u, rdata_008A5F40_ref},
        {84u, rdata_008A5F30_ref},
        {85u, rdata_008A5F1C_ref},
        {86u, rdata_008A5F04_ref},
        {87u, rdata_008A5EF4_ref},
        {88u, rdata_008A5EE4_ref},
        {89u, rdata_008A5ED4_ref},
        {90u, rdata_008A5EC4_ref},
        {91u, rdata_008A5EB4_ref},
        {92u, rdata_008A5EA4_ref},
        {93u, rdata_008A5E8C_ref},
        {94u, rdata_008A5E70_ref},
        {95u, rdata_008A5E5C_ref},
        {96u, rdata_008A5E4C_ref},
        {97u, rdata_008A5E3C_ref},
        {98u, rdata_008A5E2C_ref},
        {99u, rdata_008A5E18_ref},
        {100u, rdata_008A5E04_ref},
        {101u, rdata_008A5DF4_ref},
        {102u, rdata_008A5DE0_ref},
        {103u, rdata_008A5DCC_ref},
        {104u, rdata_008A5DB4_ref},
        {105u, rdata_008A5D9C_ref},
        {106u, rdata_008A5D84_ref},
        {107u, rdata_008A5D6C_ref},
        {108u, rdata_008A5D58_ref},
        {109u, rdata_008A5D44_ref},
        {110u, rdata_008A5D2C_ref},
        {111u, rdata_008A5D14_ref},
        {112u, rdata_008A5D00_ref},
        {113u, rdata_008A5CE8_ref},
        {114u, rdata_008A5CD4_ref},
        {115u, rdata_008A5CBC_ref},
        {116u, rdata_008A5CA0_ref},
        {117u, rdata_008A5C84_ref},
        {118u, rdata_008A5C68_ref},
        {119u, rdata_008A5C4C_ref},
        {120u, rdata_008A5C34_ref},
        {121u, rdata_008A5C1C_ref},
        {122u, rdata_008A5C04_ref},
        {123u, rdata_008A5BEC_ref},
        {124u, rdata_008A5BD4_ref},
        {125u, rdata_008A5BBC_ref},
        {126u, rdata_008A5BA4_ref},
        {127u, rdata_008A5B8C_ref},
        {128u, rdata_008A5B74_ref},
        {129u, rdata_008A5B5C_ref},
        {130u, rdata_008A5B44_ref},
        {131u, rdata_008A5B2C_ref},
        {132u, rdata_008A5B10_ref},
        {133u, rdata_008A5AF4_ref},
        {134u, rdata_008A5ADC_ref},
        {135u, rdata_008A5ACC_ref},
        {136u, rdata_008A5AB8_ref},
        {137u, rdata_008A5AA8_ref},
        {0u, 0x00000000u}
    }
};
NFS_COPY_ALIAS(data_008F672C, data_008F6728, 4);

NFS_COPY_DATA(0x008F7DCC)
Data_008F7DCC NFS_COPY_NAME(data_008F7DCC) = {0x00000005u, 0x00000017u};

NFS_COPY_DATA(0x00901ACC)
uint32_t NFS_COPY_NAME(data_00901ACC) = 0xf874af01u;

NFS_COPY_DATA(0x00901AD0)
Data_00901AD0 NFS_COPY_NAME(data_00901AD0) = {
    0x00000001u, {0x00800000u, 0x7e800000u, 0x00000000u}
};

NFS_COPY_DATA(0x00901AEC)
float NFS_COPY_NAME(data_00901AEC) = 2.0f;

NFS_COPY_DATA(0x0090D8F8)
uint32_t NFS_COPY_NAME(data_0090D8F8) = 0x00000000u;

NFS_COPY_DATA(0x0090D8FC)
uint32_t NFS_COPY_NAME(data_0090D8FC) = 0x00000000u;

NFS_COPY_DATA(0x0090D900)
uint32_t NFS_COPY_NAME(data_0090D900) = 0x00000000u;

NFS_COPY_DATA(0x0090D904)
uint32_t NFS_COPY_NAME(data_0090D904) = 0x00000000u;

NFS_COPY_DATA(0x0090D908)
uint32_t NFS_COPY_NAME(data_0090D908) = 0x00000000u;

NFS_COPY_DATA(0x0090D90C)
uint32_t NFS_COPY_NAME(data_0090D90C) = 0x00000000u;

NFS_COPY_DATA(0x0090D910)
uint32_t NFS_COPY_NAME(data_0090D910) = 0x00000000u;

NFS_COPY_DATA(0x0090D914)
uint32_t NFS_COPY_NAME(data_0090D914) = 0x00000000u;

NFS_COPY_DATA(0x0090D918)
uint32_t NFS_COPY_NAME(data_0090D918) = 0x00000000u;

NFS_COPY_DATA(0x0090D91C)
uint32_t NFS_COPY_NAME(data_0090D91C) = 0x00000000u;

NFS_COPY_DATA(0x0090D920)
uint32_t NFS_COPY_NAME(data_0090D920) = 0x00000000u;

NFS_COPY_DATA(0x0090D924)
uint32_t NFS_COPY_NAME(data_0090D924) = 0x00000000u;

NFS_COPY_DATA(0x0090D928)
uint32_t NFS_COPY_NAME(data_0090D928) = 0x00000000u;

NFS_COPY_DATA(0x0090D92C)
uint32_t NFS_COPY_NAME(data_0090D92C) = 0x00000000u;

NFS_COPY_DATA(0x0090D930)
uint32_t NFS_COPY_NAME(data_0090D930) = 0x00000000u;

NFS_COPY_DATA(0x0090D934)
uint32_t NFS_COPY_NAME(data_0090D934) = 0x00000000u;

NFS_COPY_DATA(0x0090D938)
uint32_t NFS_COPY_NAME(data_0090D938) = 0x00000000u;

NFS_COPY_DATA(0x0090D93C)
uint32_t NFS_COPY_NAME(data_0090D93C) = 0x00000000u;

NFS_COPY_DATA(0x0090D940)
uint32_t NFS_COPY_NAME(data_0090D940) = 0x00000000u;

NFS_COPY_DATA(0x0090D944)
uint32_t NFS_COPY_NAME(data_0090D944) = 0x00000000u;

NFS_COPY_DATA(0x0090D948)
uint32_t NFS_COPY_NAME(data_0090D948) = 0x00000000u;

NFS_COPY_DATA(0x0090D94C)
uint32_t NFS_COPY_NAME(data_0090D94C) = 0x00000000u;

NFS_COPY_DATA(0x0090D950)
uint32_t NFS_COPY_NAME(data_0090D950) = 0x00000000u;

NFS_COPY_DATA(0x0090D954)
uint32_t NFS_COPY_NAME(data_0090D954) = 0x00000000u;

NFS_COPY_DATA(0x0090D958)
uint32_t NFS_COPY_NAME(data_0090D958) = 0x00000000u;

NFS_COPY_DATA(0x0090D95C)
uint32_t NFS_COPY_NAME(data_0090D95C) = 0x00000000u;

NFS_COPY_DATA(0x0090D960)
uint32_t NFS_COPY_NAME(data_0090D960) = 0x00000000u;

NFS_COPY_DATA(0x0090D964)
uint32_t NFS_COPY_NAME(data_0090D964) = 0x00000000u;

NFS_COPY_DATA(0x0090D968)
uint32_t NFS_COPY_NAME(data_0090D968) = 0x00000000u;

NFS_COPY_DATA(0x0090D96C)
uint32_t NFS_COPY_NAME(data_0090D96C) = 0x00000000u;

}  // namespace nfs::copy
