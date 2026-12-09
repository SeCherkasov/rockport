#pragma once

#include <cstddef>

namespace nfs::frontend {
struct SubtitleEntries;
// File records remain eight bytes; the terminal record only needs its first word.
struct __attribute__((may_alias)) SubtitleRecord {
    unsigned short timestamp;
    unsigned short unk_02;
    unsigned textKey;
};
struct __attribute__((may_alias)) SubTitler {
    union { int field_0; unsigned volatile cursor; };
    union { void* field_4; void* volatile block; };
    union { void* field_8; void* volatile primaryText; };
    union { void* field_c; void* volatile secondaryText; };
    union { void* field_10; void* volatile anchor; };
    int field_14;
    int field_18;
    union { unsigned char field_1c; unsigned char volatile tutorial; };
    unsigned char volatile paused;

    SubTitler* Initialize();
    unsigned Load(const char* file, const char* screen);
    unsigned OpenWhenEnabled(const char* file, const char* screen);
    unsigned Settle();
private:
    friend struct SubtitleEntries;
    unsigned LoadArguments(const volatile unsigned* words);
    unsigned OpenArguments(const volatile unsigned* words);
    void ReleaseBlock();
    static bool HasTerminator(const void* data, int length);
    static void* FindWidget(const char* screen, unsigned key, bool textOnly);
    static unsigned ResetTextBinding(void* volatile& widget, void* initial);
    unsigned CurrentTextKey() const;
    unsigned ShowPlainCaption(unsigned hash);
    unsigned ShowTutorialCaption();
    unsigned ClearTutorialCaptions();
    static unsigned SelectScript(void* widget, unsigned key, unsigned incoming);
    unsigned ShowSeededCaption(void* volatile& widget, const char* suffix);
};
static_assert(sizeof(SubtitleRecord) == 8);
static_assert(offsetof(SubtitleRecord, textKey) == 4);
static_assert(sizeof(SubTitler) == 0x20);
static_assert(offsetof(SubTitler, field_0) == 0);
static_assert(offsetof(SubTitler, field_4) == 4);
static_assert(offsetof(SubTitler, field_8) == 8);
static_assert(offsetof(SubTitler, field_c) == 0xc);
static_assert(offsetof(SubTitler, field_10) == 0x10);
static_assert(offsetof(SubTitler, field_14) == 0x14);
static_assert(offsetof(SubTitler, field_18) == 0x18);
static_assert(offsetof(SubTitler, field_1c) == 0x1c);
static_assert(offsetof(SubTitler, paused) == 0x1d);
}  // namespace nfs::frontend
