#pragma once

#include <cstddef>

namespace nfs::frontend {

// Borrowed construction prefix written by 0x005890F0. This does not describe
// an allocation extent or imply C++ inheritance for widgets sharing the prefix.
struct __attribute__((may_alias)) WidgetConstructionPrefix {
    unsigned table;
    unsigned unk_4;
    unsigned unk_8;
    unsigned originXWord;
    unsigned originYWord;
    unsigned spanXWord;
    unsigned spanYWord;
    unsigned insetXWord;
    unsigned insetYWord;
    void* frame;
    unsigned char stateFlag;
    unsigned char unk_29;
    unsigned char accepted;
    unsigned char unk_2b;
    unsigned unk_2c;
    unsigned unk_30;
    unsigned unk_34;

    WidgetConstructionPrefix* __attribute__((force_align_arg_pointer))
    Initialize(unsigned char flag);
    WidgetConstructionPrefix* __attribute__((force_align_arg_pointer))
    InitializeDerived(unsigned flagWord, unsigned derivedTable);
};

static_assert(offsetof(WidgetConstructionPrefix, table) == 0);
static_assert(offsetof(WidgetConstructionPrefix, originXWord) == 0xc);
static_assert(offsetof(WidgetConstructionPrefix, originYWord) == 0x10);
static_assert(offsetof(WidgetConstructionPrefix, spanXWord) == 0x14);
static_assert(offsetof(WidgetConstructionPrefix, spanYWord) == 0x18);
static_assert(offsetof(WidgetConstructionPrefix, insetXWord) == 0x1c);
static_assert(offsetof(WidgetConstructionPrefix, insetYWord) == 0x20);
static_assert(offsetof(WidgetConstructionPrefix, frame) == 0x24);
static_assert(offsetof(WidgetConstructionPrefix, stateFlag) == 0x28);
static_assert(offsetof(WidgetConstructionPrefix, unk_29) == 0x29);
static_assert(offsetof(WidgetConstructionPrefix, accepted) == 0x2a);
static_assert(offsetof(WidgetConstructionPrefix, unk_2b) == 0x2b);
static_assert(offsetof(WidgetConstructionPrefix, unk_2c) == 0x2c);
static_assert(offsetof(WidgetConstructionPrefix, unk_30) == 0x30);
static_assert(offsetof(WidgetConstructionPrefix, unk_34) == 0x34);

}  // namespace nfs::frontend
