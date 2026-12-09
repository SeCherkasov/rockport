#include "game/audio/banks/sound_bank_handles.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/legacy/csis_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
// Native 83198B takes the handle in ECX and one opaque descriptor word on
// the stack, returns full EAX, and consumes that word. Its owner is unchanged.
using BindRecordHandle = int NFS_THISCALL(void*, unsigned);
struct RecordBinding {
    void* handle;
    unsigned descriptorWord;
};
static_assert(sizeof(unsigned) == 4);

int BindRecordHandles(const RecordBinding* bindings, unsigned count, int reply) {
    for (unsigned index = 0; index != count; ++index) {
        const RecordBinding& binding = bindings[index];
        const int nextReply = ::nfs::CodeAt<BindRecordHandle>(0x0083198bu)(
            binding.handle, binding.descriptorWord);
        reply |= nextReply;
    }
    return reply;
}
} // namespace

__attribute__((noipa, force_align_arg_pointer)) int SoundBankHandles::CacheEngines() {
    // The engine set begins with a function handle; the remaining six are
    // record handles. A failed binding never suppresses a later binding.
    const int functionReply = MessageBankDirectoryLookup::FindFunctionLocked(
        reinterpret_cast<void*>(NFS_AT(bss_0091486C)),
        reinterpret_cast<const void*>(NFS_AT(data_008F0240)));
    const RecordBinding records[] = {
        {reinterpret_cast<void*>(NFS_AT(bss_00914824)), NFS_AT(data_008F0248)},
        {reinterpret_cast<void*>(NFS_AT(bss_009147EC)), NFS_AT(data_008F0250)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091488C)), NFS_AT(data_008F0258)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914814)), NFS_AT(data_008F0260)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091485C)), NFS_AT(data_008F0268)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091487C)), NFS_AT(data_008F0270)},
    };
    return BindRecordHandles(records, 6, functionReply);
}

__attribute__((noipa, force_align_arg_pointer)) int SoundBankHandles::CacheEnvironment() {
    const RecordBinding records[] = {
        {reinterpret_cast<void*>(NFS_AT(bss_00914A4C)), NFS_AT(data_008F0278)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914944)), NFS_AT(data_008F0280)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914924)), NFS_AT(data_008F0288)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091482C)), NFS_AT(data_008F0290)},
        {reinterpret_cast<void*>(NFS_AT(bss_009147FC)), NFS_AT(data_008F0298)},
        {reinterpret_cast<void*>(NFS_AT(bss_009147D4)), NFS_AT(data_008F02A0)},
        {reinterpret_cast<void*>(NFS_AT(bss_009148D4)), NFS_AT(data_008F02A8)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914844)), NFS_AT(data_008F02B0)},
    };
    return BindRecordHandles(records, 8, 0);
}

__attribute__((noipa, force_align_arg_pointer)) int SoundBankHandles::CacheMain() {
    const RecordBinding records[] = {
        {reinterpret_cast<void*>(NFS_AT(bss_0091480C)), NFS_AT(data_008F02D8)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914894)), NFS_AT(data_008F02E0)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914874)), NFS_AT(data_008F02E8)},
        {reinterpret_cast<void*>(NFS_AT(bss_009148A4)), NFS_AT(data_008F02F0)},
        {reinterpret_cast<void*>(NFS_AT(bss_009147DC)), NFS_AT(data_008F02F8)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091484C)), NFS_AT(data_008F0300)},
        {reinterpret_cast<void*>(NFS_AT(bss_009148CC)), NFS_AT(data_008F0308)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091483C)), NFS_AT(data_008F0310)},
        {reinterpret_cast<void*>(NFS_AT(bss_009147E4)), NFS_AT(data_008F0318)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914A7C)), NFS_AT(data_008F0320)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091481C)), NFS_AT(data_008F0328)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091489C)), NFS_AT(data_008F0330)},
        {reinterpret_cast<void*>(NFS_AT(bss_00914A28)), NFS_AT(data_008F0338)},
    };
    return BindRecordHandles(records, 13, 0);
}

__attribute__((noipa, force_align_arg_pointer)) int SoundBankHandles::CacheFrontend() {
    const RecordBinding records[] = {
        {reinterpret_cast<void*>(NFS_AT(bss_00914884)), NFS_AT(data_008F02B8)},
        {reinterpret_cast<void*>(NFS_AT(bss_0091493C)), NFS_AT(data_008F02C0)},
        {reinterpret_cast<void*>(NFS_AT(bss_009148F8)), NFS_AT(data_008F02C8)},
        {reinterpret_cast<void*>(NFS_AT(bss_009147F4)), NFS_AT(data_008F02D0)},
    };
    return BindRecordHandles(records, 4, 0);
}

} // namespace nfs::audio
NFS_BIND_CODE(0x004ad0f0, nfs::audio::SoundBankHandles::CacheEngines);
NFS_DIAGNOSTIC_CODE(0x004ad0f0, nfs::audio::SoundBankHandles::CacheEngines);
NFS_BIND_CODE(0x004ad510, nfs::audio::SoundBankHandles::CacheEnvironment);
NFS_DIAGNOSTIC_CODE(0x004ad510, nfs::audio::SoundBankHandles::CacheEnvironment);
NFS_BIND_CODE(0x004ac950, nfs::audio::SoundBankHandles::CacheMain);
NFS_DIAGNOSTIC_CODE(0x004ac950, nfs::audio::SoundBankHandles::CacheMain);
NFS_BIND_CODE(0x004ac3f0, nfs::audio::SoundBankHandles::CacheFrontend);
NFS_DIAGNOSTIC_CODE(0x004ac3f0, nfs::audio::SoundBankHandles::CacheFrontend);

// Static startup entries for the AEMS bank handles, in their native order.
NFS_BIND_CODE(0x00885d20, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914934)>);
NFS_DIAGNOSTIC_CODE(0x00885d20, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914934)>);
NFS_BIND_CODE(0x00885d30, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091491C)>);
NFS_DIAGNOSTIC_CODE(0x00885d30, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091491C)>);
NFS_BIND_CODE(0x00885d40, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091486C)>);
NFS_DIAGNOSTIC_CODE(0x00885d40, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091486C)>);
NFS_BIND_CODE(0x00885d50, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914824)>);
NFS_DIAGNOSTIC_CODE(0x00885d50, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914824)>);
NFS_BIND_CODE(0x00885d60, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147EC)>);
NFS_DIAGNOSTIC_CODE(0x00885d60, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147EC)>);
NFS_BIND_CODE(0x00885d70, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091488C)>);
NFS_DIAGNOSTIC_CODE(0x00885d70, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091488C)>);
NFS_BIND_CODE(0x00885d80, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914814)>);
NFS_DIAGNOSTIC_CODE(0x00885d80, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914814)>);
NFS_BIND_CODE(0x00885d90, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091485C)>);
NFS_DIAGNOSTIC_CODE(0x00885d90, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091485C)>);
NFS_BIND_CODE(0x00885da0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091487C)>);
NFS_DIAGNOSTIC_CODE(0x00885da0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091487C)>);
NFS_BIND_CODE(0x00885db0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A4C)>);
NFS_DIAGNOSTIC_CODE(0x00885db0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A4C)>);
NFS_BIND_CODE(0x00885dc0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914944)>);
NFS_DIAGNOSTIC_CODE(0x00885dc0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914944)>);
NFS_BIND_CODE(0x00885dd0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914924)>);
NFS_DIAGNOSTIC_CODE(0x00885dd0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914924)>);
NFS_BIND_CODE(0x00885de0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091482C)>);
NFS_DIAGNOSTIC_CODE(0x00885de0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091482C)>);
NFS_BIND_CODE(0x00885df0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147FC)>);
NFS_DIAGNOSTIC_CODE(0x00885df0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147FC)>);
NFS_BIND_CODE(0x00885e00, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147D4)>);
NFS_DIAGNOSTIC_CODE(0x00885e00, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147D4)>);
NFS_BIND_CODE(0x00885e10, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148D4)>);
NFS_DIAGNOSTIC_CODE(0x00885e10, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148D4)>);
NFS_BIND_CODE(0x00885e20, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914844)>);
NFS_DIAGNOSTIC_CODE(0x00885e20, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914844)>);
NFS_BIND_CODE(0x00885e30, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914884)>);
NFS_DIAGNOSTIC_CODE(0x00885e30, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914884)>);
NFS_BIND_CODE(0x00885e40, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091493C)>);
NFS_DIAGNOSTIC_CODE(0x00885e40, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091493C)>);
NFS_BIND_CODE(0x00885e50, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148F8)>);
NFS_DIAGNOSTIC_CODE(0x00885e50, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148F8)>);
NFS_BIND_CODE(0x00885e60, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147F4)>);
NFS_DIAGNOSTIC_CODE(0x00885e60, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147F4)>);
NFS_BIND_CODE(0x00885e70, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091480C)>);
NFS_DIAGNOSTIC_CODE(0x00885e70, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091480C)>);
NFS_BIND_CODE(0x00885e80, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914894)>);
NFS_DIAGNOSTIC_CODE(0x00885e80, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914894)>);
NFS_BIND_CODE(0x00885e90, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914874)>);
NFS_DIAGNOSTIC_CODE(0x00885e90, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914874)>);
NFS_BIND_CODE(0x00885ea0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148A4)>);
NFS_DIAGNOSTIC_CODE(0x00885ea0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148A4)>);
NFS_BIND_CODE(0x00885eb0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147DC)>);
NFS_DIAGNOSTIC_CODE(0x00885eb0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147DC)>);
NFS_BIND_CODE(0x00885ec0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091484C)>);
NFS_DIAGNOSTIC_CODE(0x00885ec0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091484C)>);
NFS_BIND_CODE(0x00885ed0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148CC)>);
NFS_DIAGNOSTIC_CODE(0x00885ed0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148CC)>);
NFS_BIND_CODE(0x00885ee0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091483C)>);
NFS_DIAGNOSTIC_CODE(0x00885ee0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091483C)>);
NFS_BIND_CODE(0x00885ef0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147E4)>);
NFS_DIAGNOSTIC_CODE(0x00885ef0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009147E4)>);
NFS_BIND_CODE(0x00885f00, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A7C)>);
NFS_DIAGNOSTIC_CODE(0x00885f00, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A7C)>);
NFS_BIND_CODE(0x00885f10, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091481C)>);
NFS_DIAGNOSTIC_CODE(0x00885f10, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091481C)>);
NFS_BIND_CODE(0x00885f20, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091489C)>);
NFS_DIAGNOSTIC_CODE(0x00885f20, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_0091489C)>);
NFS_BIND_CODE(0x00885f30, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A28)>);
NFS_DIAGNOSTIC_CODE(0x00885f30, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A28)>);
NFS_BIND_CODE(0x00885f40, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914854)>);
NFS_DIAGNOSTIC_CODE(0x00885f40, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914854)>);
NFS_BIND_CODE(0x00885f50, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148AC)>);
NFS_DIAGNOSTIC_CODE(0x00885f50, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148AC)>);
NFS_BIND_CODE(0x00885f60, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148B4)>);
NFS_DIAGNOSTIC_CODE(0x00885f60, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148B4)>);
NFS_BIND_CODE(0x00885f70, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914804)>);
NFS_DIAGNOSTIC_CODE(0x00885f70, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914804)>);
NFS_BIND_CODE(0x00885f80, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914864)>);
NFS_DIAGNOSTIC_CODE(0x00885f80, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914864)>);
NFS_BIND_CODE(0x00885f90, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A54)>);
NFS_DIAGNOSTIC_CODE(0x00885f90, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914A54)>);
NFS_BIND_CODE(0x00885fa0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914834)>);
NFS_DIAGNOSTIC_CODE(0x00885fa0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_00914834)>);
NFS_BIND_CODE(0x00885fb0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148C4)>);
NFS_DIAGNOSTIC_CODE(0x00885fb0, nfs::audio::CsisFunctionHandle::InitializeGlobal<NFS_COPY_LOCATION(bss_009148C4)>);
