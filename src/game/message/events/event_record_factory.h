#pragma once

namespace nfs::message {

// A borrowed source word, including a pointer representation in a native S4 cell.
// No enclosing source-object layout or ownership is implied.
typedef unsigned EventSourceWord __attribute__((may_alias));

struct EventRecordFactory {
    using SourceWordConstructor = void* (*)(void* storage, unsigned word);

    static void* ConstructFromBorrowedSource(
        const volatile EventSourceWord* sourceWord, SourceWordConstructor construct)
        __attribute__((force_align_arg_pointer));

    static void* CreateFromGlobalWord(unsigned table,
                                      const volatile EventSourceWord& payloadWord)
        __attribute__((force_align_arg_pointer));
    static void* CreateEmpty(unsigned table)
        __attribute__((force_align_arg_pointer));
    static void* CreateFromSourceWord(unsigned table,
                                     const volatile EventSourceWord* sourceWord)
        __attribute__((force_align_arg_pointer));
};

}  // namespace nfs::message
