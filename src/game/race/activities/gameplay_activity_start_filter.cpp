#include "game/race/activities/gameplay_activity.h"
#include "game/race/objects/gameplay_object_cursor.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"

namespace nfs::race {
namespace {
unsigned Filter(const GameplayObject& node) {
    using FilterWord = unsigned short __attribute__((may_alias));
    return *reinterpret_cast<const volatile FilterWord*>(&node.flags);
}
GameplayObject* Next(const GameplayObject& node) {
    return static_cast<const volatile GameplayObject&>(node).next;
}
unsigned char ByteAttribute(attrib::CollectionHandle* attributes, unsigned key) {
    void* value = attrib::GetValuePtr(attributes, key, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(1);
    return *static_cast<const unsigned char*>(value);
}
} // namespace

unsigned GameplayActivity::StartMarkedActivitiesBorrowed(
    volatile unsigned* arguments, GameplayObjectCursor* cursor, unsigned incoming) {
    GameplayObject* const first = GameplayObjectRegistry::ActivityHead();
    cursor->mask = 0xffffffffu;
    cursor->current = first;
    if (first == nullptr) return incoming;
    unsigned stepped = incoming;
    if (Filter(*first) == 0) {
        stepped = cursor->NextActivity();
    }
    const unsigned mask = cursor->mask;
    GameplayObject* node = cursor->current;
    if (node == nullptr) return stepped;

    for (;;) {
        attrib::CollectionHandle* const attributes = &node->attributes;
        // Both lookups occur even when the first attribute is zero.
        const unsigned char allowed = ByteAttribute(attributes, 0x883c65e3u);
        const unsigned char gated = ByteAttribute(attributes, 0xaa0135e9u);
        // Native tests the public flag before allowed, including allowed=0.
        // Read only its low byte, only after the gate lookup/default callback.
        const bool gateOpen = gated == 0 ||
            *reinterpret_cast<const volatile unsigned char*>(arguments) != 0;
        if (gateOpen && allowed != 0) {
            reinterpret_cast<GameplayActivity*>(node)->Start();
        }
        node = Next(*node);
        GameplayObject* const head = GameplayObjectRegistry::ActivityHead();
        for (;;) {
            if (node == head) return reinterpret_cast<unsigned>(head);
            if ((mask & Filter(*node)) != 0) break;
            node = Next(*node);
        }
    }
}

unsigned __attribute__((naked, noipa)) NFS_STDCALL
GameplayActivity::StartMarkedActivities(unsigned) {
    // The two cursor words occupy native entryESP-8 and entryESP-4. Keep
    // the true argument at entryESP+4 and preserve incoming EAX for null head.
    __asm__ volatile(
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "mov %%esp,%%edx\n\tlea 12(%%esp),%%ecx\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 20(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "ret $4"
        :: "i"(&GameplayActivity::StartMarkedActivitiesBorrowed));
}
} // namespace nfs::race

NFS_BIND_CODE(0x005f95f0, nfs::race::GameplayActivity::StartMarkedActivities);
NFS_DIAGNOSTIC_CODE(0x005f95f0, nfs::race::GameplayActivity::StartMarkedActivities);
