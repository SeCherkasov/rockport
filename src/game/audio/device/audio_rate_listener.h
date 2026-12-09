#pragma once

#include <cstddef>

namespace nfs::audio {

using AudioRateListenerCallback = void(void* context);

// Both mixer queues dispatch this node layout, including nodes embedded in
// the dynamically allocated audio records.
struct __attribute__((may_alias)) AudioRateListenerNode {
    AudioRateListenerNode* next;
    AudioRateListenerNode* previous;
    AudioRateListenerCallback* callback;
    void* context;
};
static_assert(offsetof(AudioRateListenerNode, next) == 0x00);
static_assert(offsetof(AudioRateListenerNode, previous) == 0x04);
static_assert(offsetof(AudioRateListenerNode, callback) == 0x08);
static_assert(offsetof(AudioRateListenerNode, context) == 0x0c);
static_assert(sizeof(AudioRateListenerNode) == 0x10);

}  // namespace nfs::audio
