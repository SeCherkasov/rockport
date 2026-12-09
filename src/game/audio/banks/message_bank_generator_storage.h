#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::audio {

struct MessageBankGeneratorStorage {
    std::uint32_t highWord;
    std::uint32_t upperMiddleWord;
    std::uint32_t middleWord;
    std::uint32_t lowerMiddleWord;
    std::uint32_t lowWord;
    std::uint32_t stepCount;
};
static_assert(sizeof(MessageBankGeneratorStorage) == 0x18);
static_assert(offsetof(MessageBankGeneratorStorage, highWord) == 0x0);
static_assert(offsetof(MessageBankGeneratorStorage, upperMiddleWord) == 0x4);
static_assert(offsetof(MessageBankGeneratorStorage, middleWord) == 0x8);
static_assert(offsetof(MessageBankGeneratorStorage, lowerMiddleWord) == 0xc);
static_assert(offsetof(MessageBankGeneratorStorage, lowWord) == 0x10);
static_assert(offsetof(MessageBankGeneratorStorage, stepCount) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MessageBankGeneratorStorage messageBankGeneratorStorage __asm__("messageBankGeneratorStorage");
#endif

[[gnu::always_inline]] inline MessageBankGeneratorStorage& MessageBankGeneratorWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageBankGeneratorStorage;
#else
    return *reinterpret_cast<MessageBankGeneratorStorage*>(NFS_DATA(0x0090d234u));
#endif
}

}  // namespace nfs::audio
