#include "game/anim/channels/channel_interfaces.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/channels/child_channel_group.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using BindRecord = void NFS_THISCALL(void*, AnimationChannelRecord*);
using Acquire = void* NFS_THISCALL(void*, int);
struct __attribute__((may_alias)) ChannelOperations {
    unsigned unknown00[16];
    BindRecord* volatile bindRecord;
};
struct __attribute__((may_alias)) ChannelInterface {
    ChannelOperations* volatile operations;
};
struct __attribute__((may_alias)) ManagerOperations {
    unsigned unknown00[7];
    Acquire* volatile acquire;
};
struct __attribute__((may_alias)) ChannelManager {
    ManagerOperations* volatile operations;
};
static_assert(offsetof(ChannelOperations, bindRecord) == 0x40);
static_assert(offsetof(ManagerOperations, acquire) == 0x1c);

void Bind(ChannelInterface* channel, AnimationChannelRecord* record) {
    ChannelOperations* const operations = channel->operations;
    auto* const bind = operations->bindRecord;
    bind(channel, record);
}
}  // namespace

void* AnimationChannelRecord::CopyKind(void* output) {
    const unsigned short value = kind;
    *reinterpret_cast<volatile unsigned short*>(output) = value;
    return output;
}

void* AnimationChannelRecord::GetInterface() {
    unsigned short value;
    const auto* const output = static_cast<const unsigned short*>(CopyKind(&value));
    const unsigned recordKind = *output;
    if (recordKind == 22u || recordKind == 23u) {
        auto* const channel = reinterpret_cast<ChannelInterface*>(reinterpret_cast<unsigned>(this) - 0x18u);
        Bind(channel, this);
        return channel;
    }
    if (recordKind == 25u) {
        auto* const channel = reinterpret_cast<ChannelInterface*>(reinterpret_cast<unsigned>(this) - 0x10u);
        Bind(channel, this);
        return channel;
    }
    if (recordKind != 15u) return nullptr;

    auto* const manager = static_cast<ChannelManager*>(::nfs::anim::ReadCurrentAnimationChannelManagerVolatile());
    ManagerOperations* const operations = manager->operations;
    auto* const acquire = operations->acquire;
    void* const raw = acquire(manager, 15);
    ChannelInterface* channel;
    if (raw != nullptr) {
        channel = static_cast<ChannelInterface*>(ChildChannelGroup::Construct(raw));
    } else {
        // The native failed-acquisition path still reads the null interface.
        channel = nullptr;
        asm("" : "+r"(channel));
    }
    Bind(channel, this);
    return channel;
}

void* AnimationChannelBank::GetInterface(unsigned index) {
    volatile unsigned word = index;
    unsigned capturedIndex;
    return GetInterfaceArgument(word, capturedIndex);
}

void* AnimationChannelBank::GetInterfaceArgument(const volatile unsigned& index, unsigned& capturedIndex) {
    auto* const currentRecords = records;
    const unsigned currentIndex = index;
    capturedIndex = currentIndex;
    auto* const record = *reinterpret_cast<AnimationChannelRecord* volatile*>(
        reinterpret_cast<unsigned>(currentRecords) + (currentIndex << 2));
    return record->GetInterface();
}
}  // namespace nfs::anim
