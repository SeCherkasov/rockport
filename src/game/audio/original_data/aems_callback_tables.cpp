#include "game/audio/banks/aems_callback_tables.h"
#include "core/original_data/copy.h"
#include "game/audio/events/compiled_event_record.h"
#include "game/audio/events/event_parameter_clamp.h"
#include "game/audio/events/random_weighted_selection.h"
#include "game/audio/events/shuffled_event_sequence.h"

namespace nfs::audio {

NFS_COPY_CODE(8495920);
NFS_COPY_CODE(8496020);
NFS_COPY_CODE(8496034);
NFS_COPY_CODE(8496060);
NFS_COPY_CODE(8496209);
NFS_COPY_CODE(8492738);
NFS_COPY_CODE(8492750);
NFS_COPY_CODE(8492758);
NFS_COPY_CODE(8492766);
NFS_COPY_CODE(8493521);
NFS_COPY_CODE(8493583);
NFS_COPY_CODE(8493843);
NFS_COPY_CODE(8493897);
NFS_COPY_CODE(8493968);
NFS_COPY_CODE(8494014);
NFS_COPY_CODE(8494087);
NFS_COPY_CODE(8494278);
NFS_COPY_CODE(8494534);
NFS_COPY_CODE(8494679);
NFS_COPY_CODE(8494705);
NFS_COPY_CODE(8494751);
NFS_COPY_CODE(8494805);
NFS_COPY_CODE(8494859);
NFS_COPY_CODE(8494935);
NFS_COPY_CODE(8494973);
NFS_COPY_CODE(8494983);
NFS_COPY_CODE(8494994);
NFS_COPY_CODE(8495014);
NFS_COPY_CODE(8496428);
NFS_COPY_CODE(8496669);
NFS_COPY_CODE(8496903);
NFS_COPY_CODE(8497062);
NFS_COPY_CODE(8497101);
NFS_COPY_CODE(8497120);
NFS_COPY_CODE(8494789);
NFS_COPY_CODE(8494843);
NFS_COPY_CODE(8494906);
NFS_COPY_CODE(8494963);
NFS_COPY_CODE(8497140);
NFS_COPY_CODE(8493173);
NFS_COPY_CODE(8493461);

// Keep the existing link order: retail indexes these rows without bounds checks.
NFS_COPY_DATA(0x0090BBF0)
AemsCallbackTables aemsCallbackTables = {
    .openEntry = {&nfs_code_8495920, nullptr, nullptr, nullptr},
    .stopPlayer = {&nfs_code_8496020, nullptr, nullptr, nullptr},
    .pausePlayer = {&nfs_code_8496034, nullptr, nullptr, nullptr},
    .resumePlayer = {&nfs_code_8496060, nullptr, nullptr, nullptr},
    .advancePlayer = {&nfs_code_8496209, nullptr, nullptr, nullptr},
    .moduleRelocation = {
        &nfs_code_8492738, &nfs_code_8492750, &nfs_code_8492758, &nfs_code_8492766,
        reinterpret_cast<AemsCallback>(&CompiledEventRecord::Destroy),
        reinterpret_cast<AemsCallback>(&EventParameterClamp::Update),
        &nfs_code_8493521,
        &nfs_code_8493583,
        reinterpret_cast<AemsCallback>(&ShuffledEventSequence::Draw),
        reinterpret_cast<AemsCallback>(&RandomWeightedSelection::Update),
        &nfs_code_8493843,
        &nfs_code_8493897,
        &nfs_code_8493968, &nfs_code_8494014, &nfs_code_8494087, &nfs_code_8494278,
        &nfs_code_8494534, &nfs_code_8494679, &nfs_code_8494705, &nfs_code_8494751,
        &nfs_code_8494805, &nfs_code_8494859, &nfs_code_8494935, &nfs_code_8494973,
        &nfs_code_8494983, &nfs_code_8494994, &nfs_code_8495014, &nfs_code_8496428,
        &nfs_code_8496669, &nfs_code_8496903, &nfs_code_8497062, &nfs_code_8497101,
        &nfs_code_8497120, &nfs_code_8494789, &nfs_code_8494843, &nfs_code_8494906,
        &nfs_code_8494963, &nfs_code_8497140, &nfs_code_8493173, &nfs_code_8493461,
    },
};

// These labels are retained for byte and callback-target comparison only.
NFS_COPY_ALIAS(data_0090BBF0, group_0090BBF0, 0x0);
NFS_COPY_ALIAS(data_0090BC00, group_0090BBF0, 0x10);
NFS_COPY_ALIAS(data_0090BC10, group_0090BBF0, 0x20);
NFS_COPY_ALIAS(data_0090BC20, group_0090BBF0, 0x30);
NFS_COPY_ALIAS(data_0090BC30, group_0090BBF0, 0x40);
NFS_COPY_ALIAS(data_0090BC40, group_0090BBF0, 0x50);

}  // namespace nfs::audio
