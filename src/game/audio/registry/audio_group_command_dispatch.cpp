#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
using DriverCommand = int NFS_THISCALL(void* driver, int argument);

int DispatchActivatedCommand(SoundTrackRecord* command,
                             const volatile unsigned* input) {
    if (command->driver == nullptr) return -39;

    // The native dispatch refreshes the driver after the null test. Its
    // argument remains borrowed until activation has completed.
    void* const driver = command->driver;
    const int argument = __builtin_bit_cast(int, input[1]);
    auto* const table = *reinterpret_cast<DriverCommand** volatile*>(driver);
    DriverCommand* const handle = *reinterpret_cast<DriverCommand* volatile*>(
        reinterpret_cast<unsigned>(table) + 0x18u);
    return handle(driver, argument);
}
} // namespace

int AudioGroupRegistry::SendCommandIncoming(const volatile unsigned* input) {
    if (Acquire() == 0) return -18;

    // Native reads the original key word only after acquiring the registry.
    const unsigned key = input[0];
    auto* const command = static_cast<SoundTrackRecord*>(FindCommand(key));
    int reply = -8;
    if (command != nullptr && SelectForRequest(key) != 0) {
        reply = DispatchActivatedCommand(command, input);
    }

    // Preserve the command reply across release. Native cleanup is normal
    // flow only; this operation does not introduce exceptional unlocking.
    Release();
    return reply;
}

__attribute__((naked, noipa))
int AudioGroupRegistry::SendCommand(unsigned, int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i" (&AudioGroupRegistry::SendCommandIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00829290, nfs::audio::AudioGroupRegistry::SendCommand);
NFS_DIAGNOSTIC_CODE(0x00829290, nfs::audio::AudioGroupRegistry::SendCommand);
