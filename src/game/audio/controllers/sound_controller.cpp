#include "game/audio/banks/aems_manager.h"
#include "game/audio/controllers/sound_controller.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
// 0x004d61d0: preserve the half-word clear and the two clock publications.
void SoundController::Initialize() {
    vtable = NFS_AT(rdata_008983E8);
    unk_1c = 0;
    car = nullptr;
    owner = nullptr;
    output = nullptr;
    unk_10 = 0;
    unk_04 = 0;
    unk_08 = 0;
    *reinterpret_cast<unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<unsigned*>(NFS_AT(bss_009142DC)) = 0;
}

// 0x004d6270 and eleven identical physical entries.
unsigned SoundController::AttachSource(unsigned* source) {
    const unsigned kind = source[5];
    const bool keeps = kind == 2 || kind == 3 || kind == 4 || kind == 0xc ||
                       kind == 5;
    car = keeps ? source : nullptr;
    owner = source;
    return kind;
}

// 0x004f4a30 and six identical physical entries. The queue callback observes
// the controller table; publish the final base table only after it returns.
namespace {
void UnregisterController(void* payload) {
    ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(payload);
}
void RestoreControllerBase(void* payload) {
    static_cast<SoundController*>(payload)->RestoreBaseTable();
}
}

void SoundController::RestoreBaseTable() {
    RestoreBaseDispatchEntry(this);
}

void SoundController::Destroy() {
    vtable = NFS_AT_INT(rdata_008983E8);
    // Native 0x86d4b0 restores the base type if unregistering unwinds.
    platform::RunWithRuntimeCleanup(UnregisterController, RestoreControllerBase, this);
}
}  // namespace nfs::audio
