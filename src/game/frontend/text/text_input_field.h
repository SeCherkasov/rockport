#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

struct BaseScreen;

// BaseScreen owns this edit record; the global tracker only refers to it.
struct __attribute__((may_alias)) TextInputField {
    union {
        void* widget;
        void* field_0;
    };
    union {
        BaseScreen* owner;
        void* field_4;
    };
    union {
        unsigned caretTick;
        int field_8;
    };

    void Initialize(BaseScreen* screen, void* textWidget, unsigned modeWord,
                    const char* text, int limit);
    void Redraw(char withCaret);
    void ReturnPressed();
    void EscapePressed() __attribute__((noipa));
    void HandleMessage(unsigned message);

    static TextInputField* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(TextInputField*, BaseScreen*, void*, unsigned, const char*, int);
    static void NFS_THISCALL __attribute__((naked, noipa))
        RedrawStorage(TextInputField*, char);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ReturnPressedStorage(TextInputField*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        EscapePressedStorage(TextInputField*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        HandleMessageStorage(TextInputField*, unsigned);
private:
    struct __attribute__((may_alias)) InitializeParameters {
        BaseScreen* screen;
        void* widget;
        unsigned modeWord;
        const char* text;
        int limit;
    };
    static_assert(offsetof(InitializeParameters, screen) == 0);
    static_assert(offsetof(InitializeParameters, widget) == 4);
    static_assert(offsetof(InitializeParameters, modeWord) == 8);
    static_assert(offsetof(InitializeParameters, text) == 12);
    static_assert(offsetof(InitializeParameters, limit) == 16);
    static_assert(sizeof(InitializeParameters) == 20);
    void RedrawBorrowed(const volatile char& withCaret) __attribute__((cdecl, noipa));
    static TextInputField* __attribute__((noipa, force_align_arg_pointer))
        InitializeArguments(TextInputField*, const volatile InitializeParameters*);
    static void __attribute__((noipa, force_align_arg_pointer))
        RedrawArguments(TextInputField*, const volatile char*);
};

static_assert(offsetof(TextInputField, widget) == 0);
static_assert(offsetof(TextInputField, owner) == 4);
static_assert(offsetof(TextInputField, caretTick) == 8);
static_assert(sizeof(TextInputField) == 0xc);

}  // namespace nfs::frontend
