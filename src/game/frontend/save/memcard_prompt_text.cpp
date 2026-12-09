#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/save/memcard_prompt_text.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::frontend {
void* FindKeyed_585b50(unsigned key);
float NFS_THISCALL FEngFont_GetHeight(void* font);
void* NFS_THISCALL Emit_516be0(void* engine, void* event, const char* package,
                             int position, int flags);
unsigned FindOrFallback(unsigned key);

namespace {

// Only the fields used by these three operations are described.
struct PromptScreen {
    unsigned char unknown00[0x10];
    const char* package;
    unsigned char unknown14[0x1c];
    void* primaryBlurb;
    void* secondaryBlurb;
    unsigned char unknown38[8];
    char profileName;
};
static_assert(offsetof(PromptScreen, package) == 0x10);
static_assert(offsetof(PromptScreen, primaryBlurb) == 0x30);
static_assert(offsetof(PromptScreen, secondaryBlurb) == 0x34);
static_assert(offsetof(PromptScreen, profileName) == 0x40);

constexpr unsigned kPromptFont = 0x545570c6u;
constexpr unsigned kShortSpeech = 0x79b0c1c7u;
constexpr unsigned kMediumSpeech = 0xa13adcafu;
constexpr unsigned kLongSpeech = 0x792bc959u;
constexpr unsigned kCorruptProfile = 0xc5ec352du;

#define PROMPT_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define PROMPT_CLOBBERS "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// Keep the font key pending across WideLength. Native reuses the original
// incoming text word first for signed FILD and then for the rounded F32 length.
PROMPT_FRAME void* MeasureWideText(volatile unsigned* incomingText) {
    volatile unsigned frame = 0;
    void* font;
    asm volatile(
        "pushl %[fontKey]\n\tcall %P[find]\n\tmovl %%eax, %%edi\n\t"
        "pushl (%%ebx)\n\tcall %P[length]\n\tmovl %%eax, (%%ebx)\n\t"
        "fildl (%%ebx)\n\taddl $8, %%esp\n\tfstps (%%ebx)"
        : "=&D"(font)
        : "b"(incomingText), [fontKey] "i"(kPromptFont),
          [find] "i"(&FindKeyed_585b50), [length] "i"(&str::WideLength),
          [frame] "m"(frame)
        : "eax", PROMPT_CLOBBERS);
    return font;
}

// The product stays on x87 through both comparisons. The three common message
// words are already pending when the comparison status and fresh engine are
// read. The accepted engine entry consumes all four words (RET16).
PROMPT_FRAME int PostDuration(void* screen, void* font,
                             const volatile unsigned* roundedLength) {
    volatile unsigned frame = 0;
    int result;
    asm volatile(
        "movl %%edi, %%ecx\n\tcall %P[height]\n\tfmuls (%%ebx)\n\t"
        "movl 0x10(%%esi), %%esi\n\tpushl $255\n\tpushl $-4\n\t"
        "fcoms %[shortLimit]\n\tpushl %%esi\n\tfnstsw %%ax\n\t"
        "testb $5, %%ah\n\tjp 1f\n\tmovl %[engine], %%ecx\n\t"
        "fstp %%st(0)\n\tpushl %[shortEvent]\n\tcall %P[emit]\n\tjmp 3f\n\t"
        "1:\n\tfcomps %[longLimit]\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\t"
        "jp 2f\n\tmovl %[engine], %%ecx\n\tpushl %[mediumEvent]\n\t"
        "call %P[emit]\n\tjmp 3f\n\t"
        "2:\n\tmovl %[engine], %%ecx\n\tpushl %[longEvent]\n\tcall %P[emit]\n\t3:"
        : "=a"(result), "+S"(screen)
        : "D"(font), "b"(roundedLength), [height] "i"(&FEngFont_GetHeight),
          [emit] "i"(&Emit_516be0), [shortEvent] "i"(kShortSpeech),
          [mediumEvent] "i"(kMediumSpeech), [longEvent] "i"(kLongSpeech),
          [shortLimit] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_0089B86C))),
          [longLimit] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_0089B868))),
          [engine] "m"(*reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController))),
          [frame] "m"(frame)
        : PROMPT_CLOBBERS);
    return result;
}

// The localization key remains the fourth word below the formatter packet.
// The profile-name address is formed only after localization returns.
PROMPT_FRAME void FormatCorruptProfile(void* screen, char* destination) {
    volatile unsigned frame = 0;
    asm volatile(
        "pushl %[key]\n\tcall %P[localize]\n\tleal 0x40(%%esi), %%ecx\n\t"
        "pushl %%ecx\n\tpushl %%eax\n\tpushl %%edi\n\tcall %P[format]\n\t"
        "addl $16, %%esp"
        : : "S"(screen), "D"(destination), [key] "i"(kCorruptProfile),
            [localize] "i"(&FindOrFallback), [format] "i"(&str::Format),
            [frame] "m"(frame)
        : "eax", PROMPT_CLOBBERS);
}

#undef PROMPT_FRAME
#undef PROMPT_CLOBBERS
} // namespace

extern "C" int MemcardPromptDurationBorrow(void* screen, volatile unsigned* incomingText) {
    void* const font = MeasureWideText(incomingText);
    return PostDuration(screen, font, incomingText);
}

// Borrow the physical incoming DWORD, rather than a C++ copy of its value.
__attribute__((naked, noipa))
int NFS_THISCALL MemcardPromptText::ChooseDuration(void*, const unsigned short*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[borrow]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [borrow] "i"(&MemcardPromptDurationBorrow) : "memory");
}

int NFS_THISCALL MemcardPromptText::SetText(void* raw, const char* text) {
    auto* const screen = static_cast<volatile PromptScreen*>(raw);
    ::nfs::frontend::FEString::Format(screen->primaryBlurb, text);
    void* const second = screen->secondaryBlurb;
    if (second != nullptr) {
        ::nfs::frontend::FEString::Format(second, text);
    }
    unsigned short wideText[0x400];
    str::WidenCopy(reinterpret_cast<short*>(wideText), text);
    return ChooseDuration(raw, wideText);
}

int NFS_THISCALL MemcardPromptText::ShowCorruptProfile(void* screen) {
    reinterpret_cast<::nfs::frontend::MemoryCardDialogScreen*>(screen)->ShowOK(kCorruptProfile, 0x0d000000u);
    char message[0x200];
    FormatCorruptProfile(screen, message);
    return SetText(screen, message);
}

} // namespace nfs::frontend

NFS_BIND_CODE(0x00527790, nfs::frontend::MemcardPromptText::SetText);
NFS_DIAGNOSTIC_CODE(0x00527790, nfs::frontend::MemcardPromptText::SetText);
NFS_BIND_CODE(0x00519670, nfs::frontend::MemcardPromptText::ChooseDuration);
NFS_DIAGNOSTIC_CODE(0x00519670, nfs::frontend::MemcardPromptText::ChooseDuration);
NFS_BIND_CODE(0x00544270, nfs::frontend::MemcardPromptText::ShowCorruptProfile);
NFS_DIAGNOSTIC_CODE(0x00544270, nfs::frontend::MemcardPromptText::ShowCorruptProfile);
