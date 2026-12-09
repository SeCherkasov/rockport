#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::message {

struct Subscription {
    using Callback = void (*)(void* event, void* subscription);

    unsigned payload[4];
    Callback callback;
    unsigned eventId;
    unsigned handler;
    unsigned eventKind;
    unsigned char matchAnyKind;
    unsigned char unk_21[3];

    // Adapt the one-word payload to its existing register/stack callback.
    static void InvokeSingleWordDelegate(void* event, void* subscription);
    // Bound delegates use payload[1] as self; adjusted delegates add it to payload[2].
    static void InvokeBoundDelegate(void* event, void* subscription);
    static void InvokeAdjustedDelegate(void* event, void* subscription);

    // Dispatch a borrowed event only when its identifier and kind match.
    void Dispatch(void* event) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL DispatchNative(Subscription* self, void* event)
        __attribute__((force_align_arg_pointer));
};
static_assert(sizeof(Subscription) == 0x24);
static_assert(offsetof(Subscription, callback) == 0x10);
static_assert(offsetof(Subscription, eventId) == 0x14);
static_assert(offsetof(Subscription, handler) == 0x18);
static_assert(offsetof(Subscription, eventKind) == 0x1c);
static_assert(offsetof(Subscription, matchAnyKind) == 0x20);

class ObserverList {
public:
    static ObserverList* Construct(void* storage);
    void Reserve(unsigned capacity);
    void InsertCopies(Subscription* where, unsigned count,
                      const Subscription& value);
    Subscription* InsertOne(Subscription* where, const Subscription& value);
    Subscription* Erase(Subscription* where);
    void Register(const Subscription& entry);
    void Remove(unsigned handler);
    void Notify(void* event);
    void SetHandlerValue(unsigned handler, unsigned char value);
    void ReleaseStorage();
    bool Empty() const;

private:
    void Append(const Subscription& entry);

    unsigned unk_00_;
    Subscription* begin_;
    Subscription* end_;
    Subscription* capacityEnd_;

    friend struct ObserverListLayout;
};
static_assert(sizeof(ObserverList) == 0x10);

}  // namespace nfs::message
