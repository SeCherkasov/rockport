#pragma once

#include <cstddef>
#include <cstdint>

#include "core/original.h"

namespace nfs::frontend {

struct TextInputField;

// Layout shared by the global tracker and the native text-input entry points.
struct __attribute__((packed, may_alias)) TextInputTracker {
    char savedText[256];
    unsigned short wideText[256];
    int wideLength;
    char encodedText[256];
    unsigned mode;
    unsigned keyPresses;
    int lengthLimit;
    unsigned char active;
    unsigned char reserved[3];
    TextInputField* currentField;

    static TextInputTracker* Global();
    static void DispatchCharacter(int key);
    static void __attribute__((noipa, force_align_arg_pointer))
        ResetGlobal();
    static char* __attribute__((noipa, force_align_arg_pointer))
        GlobalEncodedText();

    bool HasActiveField() const volatile {
        return active != 0 && currentField != nullptr;
    }
    void SetActive(bool enabled) volatile {
        active = enabled;
    }

    void Initialize();
    void Reset();
    bool AcceptsCharacter(int code) const;
    void Setup(TextInputField* field, unsigned modeWord, const char* text, int limit);
    int Encode();
    char* EncodedText() __attribute__((noipa));
    int RestoreSavedText() __attribute__((noipa));
    bool HandleKey(int key) __attribute__((cdecl, noipa));
    void CopyDisplayText(char* destination, int room);

    static TextInputTracker* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeStorage(TextInputTracker*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ResetStorage(TextInputTracker*);
    static bool NFS_THISCALL __attribute__((naked, noipa))
        AcceptsCharacterStorage(const TextInputTracker*, int);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        EncodeStorage(TextInputTracker*);
    static char* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        EncodedTextStorage(TextInputTracker*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetupStorage(TextInputTracker*, TextInputField*, unsigned, const char*, int);
    static void NFS_THISCALL __attribute__((naked, noipa))
        CopyDisplayTextStorage(TextInputTracker*, char*, int);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        RestoreSavedTextStorage(TextInputTracker*);
private:
    struct __attribute__((may_alias)) SetupParameters {
        TextInputField* field;
        unsigned modeWord;
        const char* text;
        int limit;
    };
    struct __attribute__((may_alias)) DisplayParameters { char* destination; int room; };
    static_assert(offsetof(SetupParameters, field) == 0);
    static_assert(offsetof(SetupParameters, modeWord) == 4);
    static_assert(offsetof(SetupParameters, text) == 8);
    static_assert(offsetof(SetupParameters, limit) == 12);
    static_assert(sizeof(SetupParameters) == 16);
    static_assert(offsetof(DisplayParameters, destination) == 0);
    static_assert(offsetof(DisplayParameters, room) == 4);
    static_assert(sizeof(DisplayParameters) == 8);
    bool AcceptsCharacterBorrowed(const volatile int& code) const;
    void FinishSetup(const char* text);
    static bool __attribute__((noipa, force_align_arg_pointer))
        AcceptsCharacterArguments(const TextInputTracker*, const volatile int*);
    static void __attribute__((noipa, force_align_arg_pointer))
        SetupArguments(TextInputTracker*, const volatile SetupParameters*);
    static void __attribute__((noipa, force_align_arg_pointer))
        CopyDisplayTextArguments(TextInputTracker*, const volatile DisplayParameters*);
};

static_assert(sizeof(void*) == 4);
static_assert(offsetof(TextInputTracker, savedText) == 0);
static_assert(offsetof(TextInputTracker, wideText) == 0x100);
static_assert(offsetof(TextInputTracker, wideLength) == 0x300);
static_assert(offsetof(TextInputTracker, encodedText) == 0x304);
static_assert(offsetof(TextInputTracker, mode) == 0x404);
static_assert(offsetof(TextInputTracker, keyPresses) == 0x408);
static_assert(offsetof(TextInputTracker, lengthLimit) == 0x40c);
static_assert(offsetof(TextInputTracker, active) == 0x410);
static_assert(offsetof(TextInputTracker, reserved) == 0x411);
static_assert(offsetof(TextInputTracker, currentField) == 0x414);
static_assert(sizeof(TextInputTracker) == 0x418);

}  // namespace nfs::frontend
