#include "game/anim/channels/child_channel_group.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
unsigned Half(unsigned address) {
    return *reinterpret_cast<const volatile unsigned short*>(address);
}
void Store(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(address) = value;
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }

struct GroupView {
    unsigned address;
    unsigned Definition() const { return Word(address + 0x0cu); }
    unsigned PublishedChildren() const { return Word(address + 0x10u); }
    void PublishChildren(unsigned children) const { Store(address + 0x10u, children); }
};
struct DefinitionView {
    unsigned address;
    unsigned Count() const { return Half(address + 0x08u); }
    unsigned LastIdAddress(unsigned index) const { return address + 0x0cu + index * 4u; }
};

// Each manager publication/vtable load is explicit. All three one-word
// operations share the witnessed thiscall/RET4 packet; the unsigned result
// captures physical EAX without inventing a semantic release/free result.
struct ManagerView {
    unsigned address;
    unsigned vtable;
    static ManagerView Current() {
        const unsigned address = reinterpret_cast<unsigned>(::nfs::anim::ReadCurrentAnimationChannelManagerVolatile());
        return ManagerView{address, Word(address)};
    }
    using Packet = unsigned NFS_THISCALL(void*, unsigned);
    unsigned Call(unsigned slot, unsigned value) const {
        auto* const operation = reinterpret_cast<Packet*>(Word(vtable + slot));
        return operation(reinterpret_cast<void*>(address), value);
    }
};
}  // namespace

unsigned ChildChannelGroup::ResolveBody(unsigned self, unsigned firstManager,
                                        unsigned heldVtable) {
    const GroupView group{self};
    // First manager/vtable are captured before the actual saved EDI home;
    // descriptor/count follow that home, matching native48F32D..48F33B.
    const DefinitionView definition{group.Definition()};
    const unsigned bytes = definition.Count() * 4u;
    unsigned reply = ManagerView{firstManager, heldVtable}.Call(0x14u, bytes);
    group.PublishChildren(reply);
    // Allocation can republish/change descriptor contents. The held
    // definition pointer stays, but its count is read afresh after the call.
    unsigned index = definition.Count() - 1u;
    if (Signed(index) < 0) return reply;
    unsigned idAddress = definition.LastIdAddress(index);
    do {
        const unsigned id = Word(idAddress);
        // The id precedes the fresh manager/vtable read, not an argument
        // expression evaluated after it. The child array is late post-call.
        const ManagerView manager = ManagerView::Current();
        reply = manager.Call(0x24u, id);
        const unsigned children = group.PublishedChildren();
        Store(children + index * 4u, reply);
        --index;
        idAddress -= 4u;
    } while (Signed(index) >= 0);
    return reply;
}

unsigned ChildChannelGroup::RetireBody(unsigned self, unsigned newDefinition) {
    const GroupView group{self};
    // The count is intentionally from the NEW definition, after its raw
    // publication and the conditional EDI save. Do not substitute old count.
    unsigned index = DefinitionView{newDefinition}.Count() - 1u;
    if (Signed(index) >= 0) {
        do {
            const unsigned children = group.PublishedChildren();
            // Native reads manager publication before the child value, but
            // does not read its vtable until after that child read.
            const unsigned manager = reinterpret_cast<unsigned>(::nfs::anim::ReadCurrentAnimationChannelManagerVolatile());
            const unsigned child = Word(children + index * 4u);
            const unsigned vtable = Word(manager);
            ManagerView{manager, vtable}.Call(0x2cu, child);
            --index;
        } while (Signed(index) >= 0);
    }
    // This stage has a different late-read order: manager, current array,
    // then vtable. Final publication clear is after the actual EDI POP.
    const unsigned manager = reinterpret_cast<unsigned>(::nfs::anim::ReadCurrentAnimationChannelManagerVolatile());
    const unsigned children = group.PublishedChildren();
    const unsigned vtable = Word(manager);
    return ManagerView{manager, vtable}.Call(0x18u, children);
}

}  // namespace nfs::anim
