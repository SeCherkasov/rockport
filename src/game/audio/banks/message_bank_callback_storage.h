#pragma once

#include <cstddef>

#include "game/audio/banks/message_bank_runtime.h"

namespace nfs::audio {

using MessageRecordNotification = void(void*, unsigned, unsigned, unsigned);

struct MessageDeliveryCallbacks {
    unsigned client;
    unsigned reply;
    MessageRecordNotification* notify;
    unsigned filter;
    unsigned refill;
};
static_assert(sizeof(MessageDeliveryCallbacks) == 20);
static_assert(offsetof(MessageDeliveryCallbacks, reply) == 4);
static_assert(offsetof(MessageDeliveryCallbacks, notify) == 8);
static_assert(offsetof(MessageDeliveryCallbacks, filter) == 12);
static_assert(offsetof(MessageDeliveryCallbacks, refill) == 16);

struct MessageSpeechCallbacks {
    using Format = int(const char*, ...);
    using Clock = long long();

    MessageBankRuntime::ReleaseHook* release;
    Format* formatMessage;
    unsigned reserved;
    Clock* clock;
};
static_assert(sizeof(MessageSpeechCallbacks) == 16);
static_assert(offsetof(MessageSpeechCallbacks, formatMessage) == 4);
static_assert(offsetof(MessageSpeechCallbacks, clock) == 12);

extern MessageDeliveryCallbacks messageDeliveryCallbacks __asm__("messageDeliveryCallbacks");
extern MessageSpeechCallbacks messageSpeechCallbacks __asm__("messageSpeechCallbacks");

inline volatile MessageDeliveryCallbacks& MessageDelivery() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageDeliveryCallbacks;
#else
    return *reinterpret_cast<volatile MessageDeliveryCallbacks*>(0x009c2be0u);
#endif
}

inline volatile MessageSpeechCallbacks& MessageSpeech() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageSpeechCallbacks;
#else
    return *reinterpret_cast<volatile MessageSpeechCallbacks*>(0x009c2bfcu);
#endif
}

}  // namespace nfs::audio
