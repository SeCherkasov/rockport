#include "game/audio/banks/message_bank_runtime.h"
#include "core/hook.h"
#include "game/audio/banks/message_bank_generator_storage.h"

namespace nfs::audio {
unsigned AccumulateCounter_830d40(); // Accepted generator step, result discarded.
void MessageBankRuntime::SeedGenerator(unsigned seed) {
    volatile auto& words = MessageBankGeneratorWords();
    unsigned value = seed - 0x0dd2f1aau;
    words.highWord = value;
    value -= 0x69fbe76du;
    words.upperMiddleWord = value;
    value += 0x3df3b646u;
    words.middleWord = value;
    value += 0x40dde76du;
    words.lowerMiddleWord = value;
    value -= 0x68cd851fu;
    words.lowWord = value;
    value += 0xd1a9fbe7u;
    words.stepCount = value;
    const unsigned tenth = static_cast<unsigned>((static_cast<unsigned long long>(seed) * 0xcccccccdull) >> 32) >> 2;
    int remainder = static_cast<int>(tenth & 0x8000001fu);
    if (remainder < 0) remainder = ((remainder - 1) | static_cast<int>(0xffffffe0u)) + 1;
    for (int steps = 0x20 - remainder; steps > 0; --steps) AccumulateCounter_830d40();
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00830e30, nfs::audio::MessageBankRuntime::SeedGenerator);
NFS_DIAGNOSTIC_CODE(0x00830e30, nfs::audio::MessageBankRuntime::SeedGenerator);
