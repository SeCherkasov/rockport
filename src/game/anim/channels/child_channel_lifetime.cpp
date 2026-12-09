#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/anim/channels/child_channel_group.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
void Store(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(address) = value;
}

// F is the actual saved ESI cell at entry S-14h. The three native EH
// record words retain their space; RunWithRuntimeCleanup owns the active
// registration instead. Only the proven credit/state cells are interpreted.
struct DestructionFrame {
    unsigned savedEsi;
    unsigned cleanupSelf;
    unsigned reservedPreviousRecord;
    unsigned reservedHandler;
    int cleanupState;
};
static_assert(offsetof(DestructionFrame, savedEsi) == 0x00);
static_assert(offsetof(DestructionFrame, cleanupSelf) == 0x04);
static_assert(offsetof(DestructionFrame, cleanupState) == 0x10);

struct DestructionFrameView {
    unsigned address;
    int State() const {
        return reinterpret_cast<const volatile DestructionFrame*>(address)->cleanupState;
    }
    void State(int state) const {
        reinterpret_cast<volatile DestructionFrame*>(address)->cleanupState = state;
    }
    unsigned CleanupSelf() const {
        return reinterpret_cast<const volatile DestructionFrame*>(address)->cleanupSelf;
    }
    void SaveConditionalEdi(unsigned incoming) const {
        // This home aliases actual S-18h, not a C++ local or mirror. Its
        // first write follows the held definition read, only on the array path.
        Store(address - 4u, incoming);
    }
};

struct GroupLifetime {
    DestructionFrameView frame;
    unsigned self;
    unsigned incomingEdi;
    unsigned reply;
    unsigned restoreEdi;
    volatile bool completed;
};

void ReleaseBaseCredit(void* payload) {
    auto& life = *static_cast<GroupLifetime*>(payload);
    if (!life.completed && life.frame.State() >= 0) {
        // FuncInfo8CCCDC has one credit: state0 -> -1, action86AEB0.
        // The action reads the actual saved self at F04, then4946E0 writes
        // only the base vtable. It does not retry child/array releases.
        life.frame.State(-1);
        const unsigned cleanupSelf = life.frame.CleanupSelf();
        Store(cleanupSelf, NFS_AT(animationChannelDispatch));
    }
}

void DestroyChildren(void* payload) {
    auto& life = *static_cast<GroupLifetime*>(payload);
    Store(life.self, NFS_AT(rdata_00895DF0));
    const unsigned children = Word(life.self + offsetof(ChildChannelGroup, resolvedChildren));
    life.reply = children;
    life.frame.State(0);
    if (children != 0) {
        // Native4A1202 holds this pointer before creating the conditional
        // EDI home. RetireBody reads its WORD count after that home exists.
        const unsigned definition = Word(life.self + offsetof(ChildChannelGroup, definition));
        life.frame.SaveConditionalEdi(life.incomingEdi);
        life.restoreEdi = 1;
        // Reuse the accepted reverse retirement algorithm: each child read
        // separates the manager publication and vtable read; array release
        // reads manager, late array, then vtable. Its full reply is retained.
        life.reply = ChildChannelGroup::RetireBody(life.self, definition);
    }
    // Normal completion leaves native state0 until the raw frame goes away.
    // The raw exit restores EDI before publishing the normal base vtable.
    life.completed = true;
}
}  // namespace

void* NFS_THISCALL ChildChannelGroup::Construct(void* self) {
    auto* const group = static_cast<volatile ChildChannelGroup*>(self);
    // Native order and separate BYTE writes are deliberate. The unchanged
    // field names do not infer length/capacity meanings from their constants.
    group->field_4 = 0;
    group->definition = nullptr;
    group->field_0 = NFS_AT(rdata_00895DF0);
    group->resolvedChildren = nullptr;
    group->field_14 = 0;
    group->field_15 = 0;
    group->field_8 = 15;
    return self;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned long long ChildChannelGroup::DestroyBody(unsigned frame, unsigned self,
                                                  unsigned incomingEdi) {
    GroupLifetime life{{frame}, self, incomingEdi, 0, 0, false};
    life.frame.State(-1);
    platform::RunWithRuntimeCleanup(DestroyChildren, ReleaseBaseCredit, &life);
    return (static_cast<unsigned long long>(life.restoreEdi) << 32) | life.reply;
}
}  // namespace nfs::anim
