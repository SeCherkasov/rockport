#pragma once

#include <array>

namespace nfs::message {

using ActionQueueSubscribe = unsigned(unsigned payload, unsigned target, unsigned sender);
using ActionQueuePost = void(unsigned argument);

struct ActionQueueRegistration {
    ActionQueueSubscribe* subscribe;
    ActionQueuePost* post;
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    unsigned originalPost;
#endif

    // The observer carries the posting entry as one payload word.
    unsigned PostWord() const {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(post);
#else
        return originalPost;
#endif
    }
};

inline constexpr unsigned kActionQueueRegistrationCount = 65;
extern const std::array<ActionQueueRegistration, kActionQueueRegistrationCount>
    kActionQueueRegistrations;

}  // namespace nfs::message
