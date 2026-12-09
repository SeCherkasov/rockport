#include "game/attrib/collections/ugroup.h"

#include "core/original.h"
#include "game/memory/runtime_memory.h"

namespace nfs::attrib {
namespace {
using Byte = unsigned char __attribute__((may_alias));

unsigned Address(const void* object) { return reinterpret_cast<unsigned>(object); }
UGroup* Group(unsigned address) { return reinterpret_cast<UGroup*>(address); }
const volatile UGroup& Fields(const UGroup* group) { return *group; }
volatile UGroup& Fields(UGroup* group) { return *group; }
unsigned FlagByte(const UGroup* group) {
    return *reinterpret_cast<const volatile Byte*>(Address(group) + 4u);
}
unsigned Base(const UGroup* group, unsigned flags, unsigned raw) {
    return (flags & 2u) != 0u ? Address(group) + (raw << 4) : raw;
}
unsigned FirstChild(const UGroup* group) {
    const unsigned flags = FlagByte(group);
    const unsigned raw = Fields(group).recordBase;
    return Base(group, flags, raw);
}
unsigned CloneFirstEnd(const UGroup* group) {
    const unsigned packed = Fields(group).packed;
    const unsigned raw = Fields(group).recordBase;
    return Base(group, packed, raw) + ((packed >> 5) << 4);
}
unsigned CloneSecondEnd(const UGroup* group) {
    const unsigned packed = Fields(group).packed;
    const unsigned raw = Fields(group).recordBase;
    const unsigned second = Fields(group).secondCount;
    return Base(group, packed, raw) + (((packed >> 5) + second) << 4);
}

// The recursive callee mutates its actual outgoing argument cell, rather than
// a copy of the outer entry's original source/result word.
void CloneChild(UGroup* parent, unsigned source) {
    volatile unsigned outgoingSourceResult = source;
    parent->AppendCloneBorrowed(outgoingSourceResult);
}
}  // namespace

// Native 5D2240: source is held before its original S+4 becomes suffix/result.
__attribute__((noipa, force_align_arg_pointer))
UGroup* UGroup::AppendCloneBorrowed(volatile unsigned& sourceResultWord) {
    UGroup* source = Group(sourceResultWord);
    const unsigned tag = Fields(source).key;
    const unsigned sourceFlags = FlagByte(source);
    sourceResultWord = (sourceFlags & 1u) != 0u ? tag & 0xffffu : 0xffffffffu;

    const unsigned packed = Fields(this).packed;
    const unsigned raw = Fields(this).recordBase;
    const unsigned base = Base(this, packed, raw);
    int index = -1;
    if (base <= Address(source) &&
        Address(source) < base + ((packed >> 5) << 4)) {
        index = static_cast<int>(Address(source) - base) >> 4;
    }

    UGroup* const fresh = reinterpret_cast<UGroup*>(AppendFirstSlot());
    if (fresh != nullptr) {
        const unsigned suffix = sourceResultWord;
        Fields(fresh).key = suffix != 0xffffffffu ? (tag & 0xffff0000u) | suffix : tag;
        // Native publishes into original S+4 before the remaining header stores.
        sourceResultWord = Address(fresh);
        Fields(fresh).packed = 0x1cu | (suffix != 0xffffffffu ? 1u : 0u);
        Fields(fresh).secondCount = 0u;
        Fields(fresh).recordBase = 0u;
    } else {
        sourceResultWord = 0u;
    }

    if (index >= 0) {
        source = Group(FirstChild(this) + (static_cast<unsigned>(index) << 4));
    }
    unsigned child = FirstChild(source);
    while (child != CloneFirstEnd(source)) {
        CloneChild(Group(sourceResultWord), child);
        child += 0x10u;
    }
    child = CloneFirstEnd(source);
    while (child != CloneSecondEnd(source)) {
        UGroup* const parent = Group(sourceResultWord);
        parent->AppendOwnedPayloadCopy(reinterpret_cast<const UGroupRecord*>(child));
        child += 0x10u;
    }
    return Group(sourceResultWord);
}

// Native 5D2500 reads its incoming source cell only after allocating the node.
__attribute__((noipa, force_align_arg_pointer))
UGroup* UGroup::CloneDetachedBorrowed(const volatile unsigned& sourceWord) {
    UGroup* const fresh = static_cast<UGroup*>(memory::runtime::Allocate(0x10u));
    UGroup* const source = Group(sourceWord);
    UGroup* node = nullptr;
    if (fresh != nullptr) {
        const unsigned sourceFlag = Fields(source).packed & 1u;
        const unsigned suffix = sourceFlag != 0u ? Fields(source).key & 0xffffu : 0xffffffffu;
        const unsigned originalTag = Fields(source).key;
        const unsigned tag = sourceFlag != 0u ? (originalTag & 0xffff2020u) | 0x2020u : originalTag;
        Fields(fresh).key = suffix != 0xffffffffu ? (tag & 0xffff0000u) | suffix : tag;
        Fields(fresh).secondCount = 0u;
        Fields(fresh).recordBase = 0u;
        node = fresh;
        Fields(fresh).packed = 0x1cu | (suffix != 0xffffffffu ? 1u : 0u);
    }

    unsigned child = FirstChild(source);
    while (child != CloneFirstEnd(source)) {
        CloneChild(node, child);
        child += 0x10u;
    }
    child = CloneFirstEnd(source);
    while (child != CloneSecondEnd(source)) {
        node->AppendOwnedPayloadCopy(reinterpret_cast<const UGroupRecord*>(child));
        child += 0x10u;
    }
    return node;
}
}  // namespace nfs::attrib
