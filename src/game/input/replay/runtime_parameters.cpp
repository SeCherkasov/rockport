#include "game/runtime/flow/launch_flags.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/flow/availability_override.h"
#include "game/race/session/session_race_settings.h"
#include "game/input/replay/session.h"
#include "core/hook.h"
#include "core/log.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::replay {
namespace {
template <class T>
inline unsigned LaunchWord(T& field) {
    return reinterpret_cast<unsigned>(&field);
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

template <class T>
inline void WriteAt(unsigned address, T value) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    __builtin_memcpy(reinterpret_cast<void*>(where), &value, sizeof value);
}

}  // namespace

// Preserve the order of exchanges: each operation can change replay state.
void* SynchronizeRuntimeParameters() {
    auto& replay = ::nfs::replay::CurrentSession();
    auto& launch = ::nfs::race::RuntimeLaunchOptions::Current();

    const unsigned startupFlagAddress = NFS_AT(bss_00926064);
    const auto previousStartupFlag = ReadAt<unsigned>(startupFlagAddress);
    WriteAt(startupFlagAddress, replay.Exchange(previousStartupFlag, 0x20, 1));
    const unsigned trackAddress = LaunchWord(launch.trackNumber);
    const auto previousTrack = ReadAt<unsigned>(trackAddress);
    WriteAt(trackAddress, replay.Exchange(previousTrack, 0x20, 1));

    const unsigned countAddress = LaunchWord(launch.entryCount);
    const bool wasPlaying = replay.IsPlaying();
    const auto entryCount = replay.Exchange(ReadAt<unsigned>(countAddress), 0x20, 1);
    // The third exchange can also reach EOF, so use the state before the read.
    if (wasPlaying && static_cast<int>(entryCount) >
                          race::SessionRaceSettings::kStartupEntryIndexCapacity) {
        WriteAt(startupFlagAddress, previousStartupFlag);
        WriteAt(trackAddress, previousTrack);
        replay.StopPlayback();
        LogWarn("Rejected replay with %u startup entries", entryCount);
        return nullptr;
    }
    WriteAt(countAddress, entryCount);
    WriteAt<int>(NFS_AT(bss_00926080),
                 replay.Exchange(ReadAt<int>(NFS_AT(bss_00926080)), 0x20,
                                                  1));
    WriteAt<int>(LaunchWord(launch.lapCount),
                 replay.Exchange(ReadAt<int>(LaunchWord(launch.lapCount)), 0x20,
                                                  1));
    WriteAt<int>(NFS_AT(bss_00926098),
                 replay.Exchange(ReadAt<int>(NFS_AT(bss_00926098)), 0x20,
                                                  1));
    WriteAt<int>(NFS_AT(bss_00926088),
                 replay.Exchange(ReadAt<int>(NFS_AT(bss_00926088)), 0x20,
                                                  1));
    WriteAt<int>(NFS_AT(bss_0092608C),
                 replay.Exchange(ReadAt<int>(NFS_AT(bss_0092608C)), 0x20,
                                                  1));
    WriteAt<int>(NFS_AT(bss_00926090),
                 replay.Exchange(ReadAt<int>(NFS_AT(bss_00926090)), 0x20,
                                                  1));

    WriteAt<float>(LaunchWord(launch.startupScaleBits), replay.ExchangeFloatBits(
                                    ReadAt<unsigned>(LaunchWord(launch.startupScaleBits)), 1));

    WriteAt<int>(LaunchWord(launch.catchUp),
                 replay.Exchange(ReadAt<int>(LaunchWord(launch.catchUp)), 0x20,
                                                  1));
    const auto exchangeGate = [&replay](unsigned& gate) {
        const unsigned address = LaunchWord(gate);
        WriteAt<int>(address, replay.Exchange(ReadAt<int>(address), 0x20, 1));
    };
    auto& audioGates = ::nfs::audio::AudioGates();
    exchangeGate(audioGates.masterMask);
    exchangeGate(audioGates.streamedAudioMask);
    exchangeGate(audioGates.speechEnabled);
    exchangeGate(audioGates.speechModuleEnabled);
    WriteAt<int>(NFS_AT(retailSkipMovies),
                 replay.Exchange(ReadAt<int>(NFS_AT(retailSkipMovies)), 0x20,
                                                  1));
    auto& storageGates = ::nfs::frontend::StorageGates();
    exchangeGate(storageGates.storageEnabled);
    exchangeGate(storageGates.savingEnabled);

    const unsigned availabilityAddress = LaunchWord(::nfs::frontend::ContentAvailabilityOverride::Byte());
    const int flag = replay.Exchange(
        ReadAt<unsigned char>(availabilityAddress), 0x20, 1);
    WriteAt<unsigned char>(availabilityAddress, flag != 0 ? 1 : 0);

    WriteAt<int>(NFS_AT(reducedStreamingBudget),
                 replay.Exchange(ReadAt<int>(NFS_AT(reducedStreamingBudget)), 0x20,
                                                  1));

    auto* const name =
        reinterpret_cast<::nfs::copy::Bss_00926068*>(NFS_AT(bss_00926068));
    return reinterpret_cast<void*>(static_cast<unsigned>(
        replay.SyncTextBounded(name->text, 1u, sizeof(name->text))));
}

}  // namespace nfs::replay

namespace nfs::input {
void* PruneStreams_667460() { return replay::SynchronizeRuntimeParameters(); }
}

NFS_BIND_CODE(0x00667460, nfs::input::PruneStreams_667460);
NFS_DIAGNOSTIC_CODE(0x00667460, nfs::input::PruneStreams_667460);
