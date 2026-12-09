#include "game/message/events/event_record_storage.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {

// Distinct native seats retain thiscall ingress and the full storage reply.
// Payloads are captured by value before any destination store.
#define ONE_WORD_RECORD(Address, Table) \
void* NFS_THISCALL Initialize_##Address(void* storage, void* value) \
    __attribute__((no_icf, force_align_arg_pointer)); \
void* NFS_THISCALL Initialize_##Address(void* storage, void* value) { \
    return EventRecordStorage::InitializeOne(storage, Table, value); \
}

#define TWO_WORD_RECORD(Address, Table) \
void* NFS_THISCALL Initialize_##Address(void* storage, void* first, void* second) \
    __attribute__((no_icf, force_align_arg_pointer)); \
void* NFS_THISCALL Initialize_##Address(void* storage, void* first, void* second) { \
    return EventRecordStorage::InitializeTwo(storage, Table, first, second); \
}

ONE_WORD_RECORD(00620270, (NFS_AT_INT(rdata_008A671C, __builtin_offsetof(::nfs::copy::Rdata_008A671C, field_0C))))
ONE_WORD_RECORD(006205c0, (NFS_AT_INT(rdata_008A67BC, __builtin_offsetof(::nfs::copy::Rdata_008A67BC, field_14))))
ONE_WORD_RECORD(00620c80, (NFS_AT_INT(rdata_008A687C, __builtin_offsetof(::nfs::copy::Rdata_008A687C, field_14))))
ONE_WORD_RECORD(00620f80, (NFS_AT_INT(rdata_008A690C, __builtin_offsetof(::nfs::copy::Rdata_008A690C, field_10))))
ONE_WORD_RECORD(006214f0, (NFS_AT_INT(rdata_008A6A14, __builtin_offsetof(::nfs::copy::Rdata_008A6A14, field_10))))
ONE_WORD_RECORD(00621530, (NFS_AT_INT(rdata_008A6A2C, __builtin_offsetof(::nfs::copy::Rdata_008A6A2C, field_10))))
ONE_WORD_RECORD(00621570, (NFS_AT_INT(rdata_008A6A44, __builtin_offsetof(::nfs::copy::Rdata_008A6A44, field_18))))
ONE_WORD_RECORD(00621910, (NFS_AT_INT(rdata_008A6AE8, __builtin_offsetof(::nfs::copy::Rdata_008A6AE8, field_10))))
ONE_WORD_RECORD(00621bc0, (NFS_AT_INT(rdata_008A6B64, __builtin_offsetof(::nfs::copy::Rdata_008A6B64, field_0C))))
ONE_WORD_RECORD(00621c40, (NFS_AT_INT(rdata_008A6B78, __builtin_offsetof(::nfs::copy::Rdata_008A6B78, field_18))))
ONE_WORD_RECORD(00622370, (NFS_AT_INT(rdata_008A6CF0, __builtin_offsetof(::nfs::copy::Rdata_008A6CF0, field_14))))
ONE_WORD_RECORD(00622550, (NFS_AT_INT(rdata_008A6D90, __builtin_offsetof(::nfs::copy::Rdata_008A6D90, field_14))))
ONE_WORD_RECORD(006225d0, (NFS_AT_INT(rdata_008A6DC0, __builtin_offsetof(::nfs::copy::Rdata_008A6DC0, field_0C))))
ONE_WORD_RECORD(006226b0, (NFS_AT_INT(rdata_008A6E00, __builtin_offsetof(::nfs::copy::Rdata_008A6E00, field_14))))
ONE_WORD_RECORD(00622d00, (NFS_AT_INT(rdata_008A6F30, __builtin_offsetof(::nfs::copy::Rdata_008A6F30, field_0C))))
ONE_WORD_RECORD(00622dc0, (NFS_AT_INT(rdata_008A6F44, __builtin_offsetof(::nfs::copy::Rdata_008A6F44, field_0C))))
ONE_WORD_RECORD(00623b90, (NFS_AT_INT(rdata_008A7150, __builtin_offsetof(::nfs::copy::Rdata_008A7150, field_0C))))
ONE_WORD_RECORD(00623c10, (NFS_AT_INT(rdata_008A717C, __builtin_offsetof(::nfs::copy::Rdata_008A717C, field_10))))
ONE_WORD_RECORD(006249a0, (NFS_AT_INT(rdata_008A736C, __builtin_offsetof(::nfs::copy::Rdata_008A736C, field_0C))))
ONE_WORD_RECORD(00624d10, (NFS_AT_INT(rdata_008A7400, __builtin_offsetof(::nfs::copy::Rdata_008A7400, field_10))))
ONE_WORD_RECORD(00624e70, (NFS_AT_INT(rdata_008A7438, __builtin_offsetof(::nfs::copy::Rdata_008A7438, field_14))))
ONE_WORD_RECORD(00625160, (NFS_AT_INT(rdata_008A7500, __builtin_offsetof(::nfs::copy::Rdata_008A7500, field_14))))
ONE_WORD_RECORD(00625350, (NFS_AT_INT(rdata_008A7568, __builtin_offsetof(::nfs::copy::Rdata_008A7568, field_14))))
ONE_WORD_RECORD(006255d0, (NFS_AT_INT(rdata_008A75F0, __builtin_offsetof(::nfs::copy::Rdata_008A75F0, field_14))))
ONE_WORD_RECORD(00625970, (NFS_AT_INT(rdata_008A76C4, __builtin_offsetof(::nfs::copy::Rdata_008A76C4, field_0C))))
ONE_WORD_RECORD(00625a00, (NFS_AT_INT(rdata_008A76F4, __builtin_offsetof(::nfs::copy::Rdata_008A76F4, field_10))))
TWO_WORD_RECORD(006209e0, (NFS_AT_INT(rdata_008A6834, __builtin_offsetof(::nfs::copy::Rdata_008A6834, field_10))))
TWO_WORD_RECORD(00621070, (NFS_AT_INT(rdata_008A6930, __builtin_offsetof(::nfs::copy::Rdata_008A6930, field_10))))
TWO_WORD_RECORD(006212f0, (NFS_AT_INT(rdata_008A69AC, __builtin_offsetof(::nfs::copy::Rdata_008A69AC, field_14))))
TWO_WORD_RECORD(00621820, (NFS_AT_INT(rdata_008A6AAC, __builtin_offsetof(::nfs::copy::Rdata_008A6AAC, field_14))))
TWO_WORD_RECORD(006218d0, (NFS_AT_INT(rdata_008A6AC8, __builtin_offsetof(::nfs::copy::Rdata_008A6AC8, field_18))))
TWO_WORD_RECORD(006219b0, (NFS_AT_INT(rdata_008A6B00, __builtin_offsetof(::nfs::copy::Rdata_008A6B00, field_10))))
TWO_WORD_RECORD(006222a0, (NFS_AT_INT(rdata_008A6C90, __builtin_offsetof(::nfs::copy::Rdata_008A6C90, field_1C))))
TWO_WORD_RECORD(006223b0, (NFS_AT_INT(rdata_008A6D0C, __builtin_offsetof(::nfs::copy::Rdata_008A6D0C, field_0C))))
TWO_WORD_RECORD(00622590, (NFS_AT_INT(rdata_008A6DAC, __builtin_offsetof(::nfs::copy::Rdata_008A6DAC, field_0C))))
TWO_WORD_RECORD(006226f0, (NFS_AT_INT(rdata_008A6E1C, __builtin_offsetof(::nfs::copy::Rdata_008A6E1C, field_0C))))
TWO_WORD_RECORD(00622cc0, (NFS_AT_INT(rdata_008A6F18, __builtin_offsetof(::nfs::copy::Rdata_008A6F18, field_10))))
TWO_WORD_RECORD(00623470, (NFS_AT_INT(rdata_008A7030, __builtin_offsetof(::nfs::copy::Rdata_008A7030, field_0C))))
TWO_WORD_RECORD(00623ad0, (NFS_AT_INT(rdata_008A7118, __builtin_offsetof(::nfs::copy::Rdata_008A7118, field_08))))
TWO_WORD_RECORD(00623b00, (NFS_AT_INT(rdata_008A7128, __builtin_offsetof(::nfs::copy::Rdata_008A7128, field_10))))
TWO_WORD_RECORD(00624810, (NFS_AT_INT(rdata_008A7314, __builtin_offsetof(::nfs::copy::Rdata_008A7314, field_18))))
TWO_WORD_RECORD(00624ba0, (NFS_AT_INT(rdata_008A73B8, __builtin_offsetof(::nfs::copy::Rdata_008A73B8, field_10))))
TWO_WORD_RECORD(00624df0, (NFS_AT_INT(rdata_008A7418, __builtin_offsetof(::nfs::copy::Rdata_008A7418, field_18))))
TWO_WORD_RECORD(00624ec0, (NFS_AT_INT(rdata_008A7454, __builtin_offsetof(::nfs::copy::Rdata_008A7454, field_1C))))
TWO_WORD_RECORD(00624f10, (NFS_AT_INT(rdata_008A7478, __builtin_offsetof(::nfs::copy::Rdata_008A7478, field_0C))))
TWO_WORD_RECORD(006252d0, (NFS_AT_INT(rdata_008A7554, __builtin_offsetof(::nfs::copy::Rdata_008A7554, field_0C))))
TWO_WORD_RECORD(00625590, (NFS_AT_INT(rdata_008A75D8, __builtin_offsetof(::nfs::copy::Rdata_008A75D8, field_10))))
TWO_WORD_RECORD(00625710, (NFS_AT_INT(rdata_008A763C, __builtin_offsetof(::nfs::copy::Rdata_008A763C, field_10))))
TWO_WORD_RECORD(00625760, (NFS_AT_INT(rdata_008A7654, __builtin_offsetof(::nfs::copy::Rdata_008A7654, field_08))))
TWO_WORD_RECORD(00625790, (NFS_AT_INT(rdata_008A7664, __builtin_offsetof(::nfs::copy::Rdata_008A7664, field_0C))))
TWO_WORD_RECORD(006257c0, (NFS_AT_INT(rdata_008A7678, __builtin_offsetof(::nfs::copy::Rdata_008A7678, field_10))))
TWO_WORD_RECORD(00625840, (NFS_AT_INT(rdata_008A7690, __builtin_offsetof(::nfs::copy::Rdata_008A7690, field_14))))

#undef TWO_WORD_RECORD
#undef ONE_WORD_RECORD

}  // namespace
}  // namespace nfs::message

NFS_BIND_CODE(0x00620270, nfs::message::Initialize_00620270);
NFS_DIAGNOSTIC_CODE(0x00620270, nfs::message::Initialize_00620270);
NFS_BIND_CODE(0x006205c0, nfs::message::Initialize_006205c0);
NFS_DIAGNOSTIC_CODE(0x006205c0, nfs::message::Initialize_006205c0);
NFS_BIND_CODE(0x00620c80, nfs::message::Initialize_00620c80);
NFS_DIAGNOSTIC_CODE(0x00620c80, nfs::message::Initialize_00620c80);
NFS_BIND_CODE(0x00620f80, nfs::message::Initialize_00620f80);
NFS_DIAGNOSTIC_CODE(0x00620f80, nfs::message::Initialize_00620f80);
NFS_BIND_CODE(0x006214f0, nfs::message::Initialize_006214f0);
NFS_DIAGNOSTIC_CODE(0x006214f0, nfs::message::Initialize_006214f0);
NFS_BIND_CODE(0x00621530, nfs::message::Initialize_00621530);
NFS_DIAGNOSTIC_CODE(0x00621530, nfs::message::Initialize_00621530);
NFS_BIND_CODE(0x00621570, nfs::message::Initialize_00621570);
NFS_DIAGNOSTIC_CODE(0x00621570, nfs::message::Initialize_00621570);
NFS_BIND_CODE(0x00621910, nfs::message::Initialize_00621910);
NFS_DIAGNOSTIC_CODE(0x00621910, nfs::message::Initialize_00621910);
NFS_BIND_CODE(0x00621bc0, nfs::message::Initialize_00621bc0);
NFS_DIAGNOSTIC_CODE(0x00621bc0, nfs::message::Initialize_00621bc0);
NFS_BIND_CODE(0x00621c40, nfs::message::Initialize_00621c40);
NFS_DIAGNOSTIC_CODE(0x00621c40, nfs::message::Initialize_00621c40);
NFS_BIND_CODE(0x00622370, nfs::message::Initialize_00622370);
NFS_DIAGNOSTIC_CODE(0x00622370, nfs::message::Initialize_00622370);
NFS_BIND_CODE(0x00622550, nfs::message::Initialize_00622550);
NFS_DIAGNOSTIC_CODE(0x00622550, nfs::message::Initialize_00622550);
NFS_BIND_CODE(0x006225d0, nfs::message::Initialize_006225d0);
NFS_DIAGNOSTIC_CODE(0x006225d0, nfs::message::Initialize_006225d0);
NFS_BIND_CODE(0x006226b0, nfs::message::Initialize_006226b0);
NFS_DIAGNOSTIC_CODE(0x006226b0, nfs::message::Initialize_006226b0);
NFS_BIND_CODE(0x00622d00, nfs::message::Initialize_00622d00);
NFS_DIAGNOSTIC_CODE(0x00622d00, nfs::message::Initialize_00622d00);
NFS_BIND_CODE(0x00622dc0, nfs::message::Initialize_00622dc0);
NFS_DIAGNOSTIC_CODE(0x00622dc0, nfs::message::Initialize_00622dc0);
NFS_BIND_CODE(0x00623b90, nfs::message::Initialize_00623b90);
NFS_DIAGNOSTIC_CODE(0x00623b90, nfs::message::Initialize_00623b90);
NFS_BIND_CODE(0x00623c10, nfs::message::Initialize_00623c10);
NFS_DIAGNOSTIC_CODE(0x00623c10, nfs::message::Initialize_00623c10);
NFS_BIND_CODE(0x006249a0, nfs::message::Initialize_006249a0);
NFS_DIAGNOSTIC_CODE(0x006249a0, nfs::message::Initialize_006249a0);
NFS_BIND_CODE(0x00624d10, nfs::message::Initialize_00624d10);
NFS_DIAGNOSTIC_CODE(0x00624d10, nfs::message::Initialize_00624d10);
NFS_BIND_CODE(0x00624e70, nfs::message::Initialize_00624e70);
NFS_DIAGNOSTIC_CODE(0x00624e70, nfs::message::Initialize_00624e70);
NFS_BIND_CODE(0x00625160, nfs::message::Initialize_00625160);
NFS_DIAGNOSTIC_CODE(0x00625160, nfs::message::Initialize_00625160);
NFS_BIND_CODE(0x00625350, nfs::message::Initialize_00625350);
NFS_DIAGNOSTIC_CODE(0x00625350, nfs::message::Initialize_00625350);
NFS_BIND_CODE(0x006255d0, nfs::message::Initialize_006255d0);
NFS_DIAGNOSTIC_CODE(0x006255d0, nfs::message::Initialize_006255d0);
NFS_BIND_CODE(0x00625970, nfs::message::Initialize_00625970);
NFS_DIAGNOSTIC_CODE(0x00625970, nfs::message::Initialize_00625970);
NFS_BIND_CODE(0x00625a00, nfs::message::Initialize_00625a00);
NFS_DIAGNOSTIC_CODE(0x00625a00, nfs::message::Initialize_00625a00);
NFS_BIND_CODE(0x006209e0, nfs::message::Initialize_006209e0);
NFS_DIAGNOSTIC_CODE(0x006209e0, nfs::message::Initialize_006209e0);
NFS_BIND_CODE(0x00621070, nfs::message::Initialize_00621070);
NFS_DIAGNOSTIC_CODE(0x00621070, nfs::message::Initialize_00621070);
NFS_BIND_CODE(0x006212f0, nfs::message::Initialize_006212f0);
NFS_DIAGNOSTIC_CODE(0x006212f0, nfs::message::Initialize_006212f0);
NFS_BIND_CODE(0x00621820, nfs::message::Initialize_00621820);
NFS_DIAGNOSTIC_CODE(0x00621820, nfs::message::Initialize_00621820);
NFS_BIND_CODE(0x006218d0, nfs::message::Initialize_006218d0);
NFS_DIAGNOSTIC_CODE(0x006218d0, nfs::message::Initialize_006218d0);
NFS_BIND_CODE(0x006219b0, nfs::message::Initialize_006219b0);
NFS_DIAGNOSTIC_CODE(0x006219b0, nfs::message::Initialize_006219b0);
NFS_BIND_CODE(0x006222a0, nfs::message::Initialize_006222a0);
NFS_DIAGNOSTIC_CODE(0x006222a0, nfs::message::Initialize_006222a0);
NFS_BIND_CODE(0x006223b0, nfs::message::Initialize_006223b0);
NFS_DIAGNOSTIC_CODE(0x006223b0, nfs::message::Initialize_006223b0);
NFS_BIND_CODE(0x00622590, nfs::message::Initialize_00622590);
NFS_DIAGNOSTIC_CODE(0x00622590, nfs::message::Initialize_00622590);
NFS_BIND_CODE(0x006226f0, nfs::message::Initialize_006226f0);
NFS_DIAGNOSTIC_CODE(0x006226f0, nfs::message::Initialize_006226f0);
NFS_BIND_CODE(0x00622cc0, nfs::message::Initialize_00622cc0);
NFS_DIAGNOSTIC_CODE(0x00622cc0, nfs::message::Initialize_00622cc0);
NFS_BIND_CODE(0x00623470, nfs::message::Initialize_00623470);
NFS_DIAGNOSTIC_CODE(0x00623470, nfs::message::Initialize_00623470);
NFS_BIND_CODE(0x00623ad0, nfs::message::Initialize_00623ad0);
NFS_DIAGNOSTIC_CODE(0x00623ad0, nfs::message::Initialize_00623ad0);
NFS_BIND_CODE(0x00623b00, nfs::message::Initialize_00623b00);
NFS_DIAGNOSTIC_CODE(0x00623b00, nfs::message::Initialize_00623b00);
NFS_BIND_CODE(0x00624810, nfs::message::Initialize_00624810);
NFS_DIAGNOSTIC_CODE(0x00624810, nfs::message::Initialize_00624810);
NFS_BIND_CODE(0x00624ba0, nfs::message::Initialize_00624ba0);
NFS_DIAGNOSTIC_CODE(0x00624ba0, nfs::message::Initialize_00624ba0);
NFS_BIND_CODE(0x00624df0, nfs::message::Initialize_00624df0);
NFS_DIAGNOSTIC_CODE(0x00624df0, nfs::message::Initialize_00624df0);
NFS_BIND_CODE(0x00624ec0, nfs::message::Initialize_00624ec0);
NFS_DIAGNOSTIC_CODE(0x00624ec0, nfs::message::Initialize_00624ec0);
NFS_BIND_CODE(0x00624f10, nfs::message::Initialize_00624f10);
NFS_DIAGNOSTIC_CODE(0x00624f10, nfs::message::Initialize_00624f10);
NFS_BIND_CODE(0x006252d0, nfs::message::Initialize_006252d0);
NFS_DIAGNOSTIC_CODE(0x006252d0, nfs::message::Initialize_006252d0);
NFS_BIND_CODE(0x00625590, nfs::message::Initialize_00625590);
NFS_DIAGNOSTIC_CODE(0x00625590, nfs::message::Initialize_00625590);
NFS_BIND_CODE(0x00625710, nfs::message::Initialize_00625710);
NFS_DIAGNOSTIC_CODE(0x00625710, nfs::message::Initialize_00625710);
NFS_BIND_CODE(0x00625760, nfs::message::Initialize_00625760);
NFS_DIAGNOSTIC_CODE(0x00625760, nfs::message::Initialize_00625760);
NFS_BIND_CODE(0x00625790, nfs::message::Initialize_00625790);
NFS_DIAGNOSTIC_CODE(0x00625790, nfs::message::Initialize_00625790);
NFS_BIND_CODE(0x006257c0, nfs::message::Initialize_006257c0);
NFS_DIAGNOSTIC_CODE(0x006257c0, nfs::message::Initialize_006257c0);
NFS_BIND_CODE(0x00625840, nfs::message::Initialize_00625840);
NFS_DIAGNOSTIC_CODE(0x00625840, nfs::message::Initialize_00625840);
