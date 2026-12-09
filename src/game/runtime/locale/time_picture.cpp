#include "core/hook.h"
#include "platform/imports.h"
#include "platform/native_stack_guard.h"
#include "platform/native_seh_unwind.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/runtime/locale/time_formatting.h"
#include "game/string/byte_string.h"

#define NFS_TIME_PICTURE_STACK_SCOPE_SYMBOL "nfs_time_picture_stack_scope"
#define NFS_TIME_PICTURE_STACK_FILTER_SYMBOL "nfs_time_picture_stack_filter"
#define NFS_TIME_PICTURE_STACK_HANDLER_SYMBOL "nfs_time_picture_stack_handler"

namespace nfs::runtime {

extern "C" int TimePictureStackFilter() __asm__(NFS_TIME_PICTURE_STACK_FILTER_SYMBOL);
extern "C" void TimePictureStackHandler() __asm__(NFS_TIME_PICTURE_STACK_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    timePictureStackScope __asm__(NFS_TIME_PICTURE_STACK_SCOPE_SYMBOL) = {
        0xffffffffu, &TimePictureStackFilter, &TimePictureStackHandler,
    };

namespace {
using AliasWord = unsigned __attribute__((may_alias));
typedef char* AliasCursor __attribute__((may_alias));

class PictureOutput {
public:
    PictureOutput(const TimeFormattingContext* context, char** cursor,
                  unsigned* remaining)
        : context_(context), cursor_(cursor), remaining_(remaining) {}

    bool HasRoom() const { return Room() != 0; }

    bool CopyCharacter(const char*& source, int line, const char* error) const {
        const auto first = static_cast<unsigned char>(*source);
        if ((context_->ctype[first] & 0x8000u) != 0 && Room() > 1) {
            if (source[1] == '\0') {
                if (DiagnosticReport::Report(2, "strftime.c", line, nullptr, error) == 1)
                    asm volatile("int3");
                return false;
            }
            CopyByte(source);
        }
        CopyByte(source);
        return true;
    }

private:
    volatile AliasWord& Room() const {
        return *reinterpret_cast<volatile AliasWord*>(remaining_);
    }

    volatile AliasCursor& Cursor() const {
        return *reinterpret_cast<volatile AliasCursor*>(cursor_);
    }

    void CopyByte(const char*& source) const {
        // The output byte can overlap either caller-owned cursor cell.
        *static_cast<volatile char*>(Cursor()) = *static_cast<const volatile char*>(source);
        Cursor() = Cursor() + 1;
        ++source;
        Room() = Room() - 1;
    }

    const TimeFormattingContext* context_;
    char** cursor_;
    unsigned* remaining_;
};

char PictureSpecifier(char token, unsigned length) {
    switch (token) {
    case 'M': return length <= 4 ? "mmbB"[length - 1] : '\0';
    case 'd': return length <= 4 ? "ddaA"[length - 1] : '\0';
    case 'y': return length == 2 ? 'y' : (length == 4 ? 'Y' : '\0');
    case 'h': return length <= 2 ? 'I' : '\0';
    case 'H': return length <= 2 ? 'H' : '\0';
    case 'm': return length <= 2 ? 'M' : '\0';
    case 's': return length <= 2 ? 'S' : '\0';
    default: return '\0';
    }
}

// 0x007E07E4: interpret the locale picture when the OS path has no buffer.
int InterpretPicture(TimeFormattingContext* context, const TimeFields* time,
                     char** cursor, unsigned* remaining, const TimeLocale* locale,
                     const char* picture) {
    constexpr char invalidPicture[] =
        "(\"Invalid MBCS character sequence passed into strftime\",0)";
    constexpr char invalidPeriod[] =
        "(\"Invalid MBCS character sequence found in locale AMPM string\",0)";
    const PictureOutput output(context, cursor, remaining);

    while (*picture != '\0' && output.HasRoom()) {
        const char token = *picture;
        const char* end = picture + 1;
        while (*end == token)
            ++end;
        const auto length = static_cast<unsigned>(end - picture);

        if (token == '\'') {
            picture = end;
            if ((length & 1u) != 0) {
                while (*picture != '\0' && output.HasRoom()) {
                    if (*picture == '\'') {
                        ++picture;
                        break;
                    }
                    if (!output.CopyCharacter(picture, 0x472, invalidPicture))
                        return 0;
                }
            }
            continue;
        }

        if (token == 't') {
            const char* period = time->hour <= 11 ? locale->am : locale->pm;
            if (length == 1 && output.HasRoom()) {
                // The single-character form copies even an empty marker's NUL.
                if (!output.CopyCharacter(period, 0x438, invalidPeriod))
                    return 0;
            } else {
                while (*period != '\0' && output.HasRoom()) {
                    if (!output.CopyCharacter(period, 0x44f, invalidPeriod))
                        return 0;
                }
            }
            picture = end;
            continue;
        }

        char specifier = PictureSpecifier(token, length);
        int alternate = length == 1;
        if (token == 'A' || token == 'a') {
            // These are full string comparisons. Unmatched A/a still emits %p.
            if (str::bytes::CompareAsciiNoCase(picture, "am/pm") == 0)
                end = picture + 5;
            else if (str::bytes::CompareAsciiNoCase(picture, "a/p") == 0)
                end = picture + 3;
            specifier = 'p';
            alternate = 0;
        }

        if (specifier != '\0') {
            if (TimeFormatting::ExpandSpecifier(context, specifier, time, cursor,
                                                remaining, locale, alternate) == 0)
                return 0;
            picture = end;
        } else if (!output.CopyCharacter(picture, 0x49f, invalidPicture)) {
            return 0;
        }
    }
    return 1;
}
}  // namespace

// 0x007E05D0: the OS formatter writes to a stack buffer, with an EH3 frame
// recovering from a failed stack probe before retrying on the heap. Preserve
// that frame, its filter/handler (0x007E0702/08) and native SYSTEMTIME bytes.
__attribute__((naked, noipa)) int TimeFormatting::ExpandPicture(
    TimeFormattingContext*, int, const TimeFields*, char**, unsigned*, const TimeLocale*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"  // 0x007E05D0
        "mov ebp,esp\n\t"  // 0x007E05D1
        "push 0xffffffff\n\t"  // 0x007E05D3
        "push offset " NFS_TIME_PICTURE_STACK_SCOPE_SYMBOL "\n\t"  // 0x007E05D5
        "push offset " NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"  // 0x007E05DA
        "mov eax,fs:0x0\n\t"  // 0x007E05DF
        "push eax\n\t"  // 0x007E05E5
        "mov DWORD PTR fs:0x0,esp\n\t"  // 0x007E05E6
        "add esp,0xffffff98\n\t"  // 0x007E05ED
        "push ebx\n\t"  // 0x007E05F0
        "push esi\n\t"  // 0x007E05F1
        "push edi\n\t"  // 0x007E05F2
        "mov DWORD PTR [ebp-0x18],esp\n\t"  // 0x007E05F3
        "mov eax,DWORD PTR [ebp+0xc]\n\t"  // 0x007E05F6
        "mov DWORD PTR [ebp-0x54],eax\n\t"  // 0x007E05F9
        "cmp DWORD PTR [ebp-0x54],0x0\n\t"  // 0x007E05FC
        "je .Lstore_picture_7e060a_%=\n\t"  // 0x007E0600
        "cmp DWORD PTR [ebp-0x54],0x1\n\t"  // 0x007E0602
        "je .Lstore_picture_7e0618_%=\n\t"  // 0x007E0606
        "jmp .Lstore_picture_7e0626_%=\n\t"  // 0x007E0608
        ".Lstore_picture_7e060a_%=:\n\t"
        "mov ecx,DWORD PTR [ebp+0x1c]\n\t"  // 0x007E060A
        "mov edx,DWORD PTR [ecx+0xa0]\n\t"  // 0x007E060D
        "mov DWORD PTR [ebp-0x24],edx\n\t"  // 0x007E0613
        "jmp .Lstore_picture_7e0632_%=\n\t"  // 0x007E0616
        ".Lstore_picture_7e0618_%=:\n\t"
        "mov eax,DWORD PTR [ebp+0x1c]\n\t"  // 0x007E0618
        "mov ecx,DWORD PTR [eax+0xa4]\n\t"  // 0x007E061B
        "mov DWORD PTR [ebp-0x24],ecx\n\t"  // 0x007E0621
        "jmp .Lstore_picture_7e0632_%=\n\t"  // 0x007E0624
        ".Lstore_picture_7e0626_%=:\n\t"
        "mov edx,DWORD PTR [ebp+0x1c]\n\t"  // 0x007E0626
        "mov eax,DWORD PTR [edx+0xa8]\n\t"  // 0x007E0629
        "mov DWORD PTR [ebp-0x24],eax\n\t"  // 0x007E062F
        ".Lstore_picture_7e0632_%=:\n\t"
        "mov ecx,DWORD PTR [ebp+0x1c]\n\t"  // 0x007E0632
        "cmp DWORD PTR [ecx+0xb0],0x1\n\t"  // 0x007E0635
        "je .Lstore_picture_7e07e4_%=\n\t"  // 0x007E063C
        "cmp DWORD PTR [ebp+0xc],0x2\n\t"  // 0x007E0642
        "je .Lstore_picture_7e0653_%=\n\t"  // 0x007E0646
        "mov edx,DWORD PTR [" NFS_ASM_IMPORT(GetDateFormatA) "]\n\t"  // 0x007E0648
        "mov DWORD PTR [ebp-0x48],edx\n\t"  // 0x007E064E
        "jmp .Lstore_picture_7e065b_%=\n\t"  // 0x007E0651
        ".Lstore_picture_7e0653_%=:\n\t"
        "mov eax,[" NFS_ASM_IMPORT(GetTimeFormatA) "]\n\t"  // 0x007E0653
        "mov DWORD PTR [ebp-0x48],eax\n\t"  // 0x007E0658
        ".Lstore_picture_7e065b_%=:\n\t"
        "mov ecx,DWORD PTR [ebp+0x10]\n\t"  // 0x007E065B
        "mov edx,DWORD PTR [ecx+0x14]\n\t"  // 0x007E065E
        "add edx,0x76c\n\t"  // 0x007E0661
        "mov WORD PTR [ebp-0x44],dx\n\t"  // 0x007E0667
        "mov eax,DWORD PTR [ebp+0x10]\n\t"  // 0x007E066B
        "mov ecx,DWORD PTR [eax+0x10]\n\t"  // 0x007E066E
        "add ecx,0x1\n\t"  // 0x007E0671
        "mov WORD PTR [ebp-0x42],cx\n\t"  // 0x007E0674
        "mov edx,DWORD PTR [ebp+0x10]\n\t"  // 0x007E0678
        "mov ax,WORD PTR [edx+0xc]\n\t"  // 0x007E067B
        "mov WORD PTR [ebp-0x3e],ax\n\t"  // 0x007E067F
        "mov ecx,DWORD PTR [ebp+0x10]\n\t"  // 0x007E0683
        "mov dx,WORD PTR [ecx+0x8]\n\t"  // 0x007E0686
        "mov WORD PTR [ebp-0x3c],dx\n\t"  // 0x007E068A
        "mov eax,DWORD PTR [ebp+0x10]\n\t"  // 0x007E068E
        "mov cx,WORD PTR [eax+0x4]\n\t"  // 0x007E0691
        "mov WORD PTR [ebp-0x3a],cx\n\t"  // 0x007E0695
        "mov edx,DWORD PTR [ebp+0x10]\n\t"  // 0x007E0699
        "mov ax,WORD PTR [edx]\n\t"  // 0x007E069C
        "mov WORD PTR [ebp-0x38],ax\n\t"  // 0x007E069F
        "mov WORD PTR [ebp-0x36],0x0\n\t"  // 0x007E06A3
        "push 0x0\n\t"  // 0x007E06A9
        "push 0x0\n\t"  // 0x007E06AB
        "mov ecx,DWORD PTR [ebp-0x24]\n\t"  // 0x007E06AD
        "push ecx\n\t"  // 0x007E06B0
        "lea edx,[ebp-0x44]\n\t"  // 0x007E06B1
        "push edx\n\t"  // 0x007E06B4
        "push 0x0\n\t"  // 0x007E06B5
        "mov eax,DWORD PTR [ebp+0x1c]\n\t"  // 0x007E06B7
        "mov ecx,DWORD PTR [eax+0xac]\n\t"  // 0x007E06BA
        "push ecx\n\t"  // 0x007E06C0
        "call DWORD PTR [ebp-0x48]\n\t"  // 0x007E06C1
        "mov DWORD PTR [ebp-0x34],eax\n\t"  // 0x007E06C4
        "cmp DWORD PTR [ebp-0x34],0x0\n\t"  // 0x007E06C7
        "je .Lstore_picture_7e07e4_%=\n\t"  // 0x007E06CB
        "mov DWORD PTR [ebp-0x4c],0x0\n\t"  // 0x007E06D1
        "mov DWORD PTR [ebp-0x4],0x0\n\t"  // 0x007E06D8
        "mov eax,DWORD PTR [ebp-0x34]\n\t"  // 0x007E06DF
        "add eax,0x3\n\t"  // 0x007E06E2
        "and eax,0xfffffffc\n\t"  // 0x007E06E5
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"  // 0x007E06E8
        "mov DWORD PTR [ebp-0x58],esp\n\t"  // 0x007E06ED
        "mov DWORD PTR [ebp-0x18],esp\n\t"  // 0x007E06F0
        "mov edx,DWORD PTR [ebp-0x58]\n\t"  // 0x007E06F3
        "mov DWORD PTR [ebp-0x50],edx\n\t"  // 0x007E06F6
        "mov DWORD PTR [ebp-0x4],0xffffffff\n\t"  // 0x007E06F9
        "jmp .Lstore_picture_7e071e_%=\n\t"  // 0x007E0700
        ".globl " NFS_TIME_PICTURE_STACK_FILTER_SYMBOL "\n"
        NFS_TIME_PICTURE_STACK_FILTER_SYMBOL ":\n\t" // 0x007E0702
        "mov eax,0x1\n\t"  // 0x007E0702
        "ret\n\t"  // 0x007E0707
        ".globl " NFS_TIME_PICTURE_STACK_HANDLER_SYMBOL "\n"
        NFS_TIME_PICTURE_STACK_HANDLER_SYMBOL ":\n\t" // 0x007E0708
        "mov esp,DWORD PTR [ebp-0x18]\n\t"  // 0x007E0708
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"  // 0x007E070B
        "mov DWORD PTR [ebp-0x50],0x0\n\t"  // 0x007E0710
        "mov DWORD PTR [ebp-0x4],0xffffffff\n\t"  // 0x007E0717
        ".Lstore_picture_7e071e_%=:\n\t"
        "cmp DWORD PTR [ebp-0x50],0x0\n\t"  // 0x007E071E
        "jne .Lstore_picture_7e074c_%=\n\t"  // 0x007E0722
        "push 0x3c8\n\t"  // 0x007E0724
        "push offset " NFS_ASM_AT(rdata_008BDF70, +0x0, 0x008bdf70) "\n\t"  // 0x007E0729
        "push 0x2\n\t"  // 0x007E072E
        "mov eax,DWORD PTR [ebp-0x34]\n\t"  // 0x007E0730
        "push eax\n\t"  // 0x007E0733
        "call %P[allocate]\n\t"  // 0x007E0734
        "add esp,0x10\n\t"  // 0x007E0739
        "mov DWORD PTR [ebp-0x50],eax\n\t"  // 0x007E073C
        "cmp DWORD PTR [ebp-0x50],0x0\n\t"  // 0x007E073F
        "je .Lstore_picture_7e074c_%=\n\t"  // 0x007E0743
        "mov DWORD PTR [ebp-0x4c],0x1\n\t"  // 0x007E0745
        ".Lstore_picture_7e074c_%=:\n\t"
        "cmp DWORD PTR [ebp-0x50],0x0\n\t"  // 0x007E074C
        "je .Lstore_picture_7e07e4_%=\n\t"  // 0x007E0750
        "mov ecx,DWORD PTR [ebp-0x34]\n\t"  // 0x007E0756
        "push ecx\n\t"  // 0x007E0759
        "mov edx,DWORD PTR [ebp-0x50]\n\t"  // 0x007E075A
        "push edx\n\t"  // 0x007E075D
        "mov eax,DWORD PTR [ebp-0x24]\n\t"  // 0x007E075E
        "push eax\n\t"  // 0x007E0761
        "lea ecx,[ebp-0x44]\n\t"  // 0x007E0762
        "push ecx\n\t"  // 0x007E0765
        "push 0x0\n\t"  // 0x007E0766
        "mov edx,DWORD PTR [ebp+0x1c]\n\t"  // 0x007E0768
        "mov eax,DWORD PTR [edx+0xac]\n\t"  // 0x007E076B
        "push eax\n\t"  // 0x007E0771
        "call DWORD PTR [ebp-0x48]\n\t"  // 0x007E0772
        "mov DWORD PTR [ebp-0x34],eax\n\t"  // 0x007E0775
        "mov ecx,DWORD PTR [ebp-0x50]\n\t"  // 0x007E0778
        "mov DWORD PTR [ebp-0x1c],ecx\n\t"  // 0x007E077B
        ".Lstore_picture_7e077e_%=:\n\t"
        "mov edx,DWORD PTR [ebp-0x34]\n\t"  // 0x007E077E
        "sub edx,0x1\n\t"  // 0x007E0781
        "mov DWORD PTR [ebp-0x34],edx\n\t"  // 0x007E0784
        "cmp DWORD PTR [ebp-0x34],0x0\n\t"  // 0x007E0787
        "jle .Lstore_picture_7e07c6_%=\n\t"  // 0x007E078B
        "mov eax,DWORD PTR [ebp+0x18]\n\t"  // 0x007E078D
        "cmp DWORD PTR [eax],0x0\n\t"  // 0x007E0790
        "jbe .Lstore_picture_7e07c6_%=\n\t"  // 0x007E0793
        "mov ecx,DWORD PTR [ebp+0x14]\n\t"  // 0x007E0795
        "mov edx,DWORD PTR [ecx]\n\t"  // 0x007E0798
        "mov eax,DWORD PTR [ebp-0x1c]\n\t"  // 0x007E079A
        "mov cl,BYTE PTR [eax]\n\t"  // 0x007E079D
        "mov BYTE PTR [edx],cl\n\t"  // 0x007E079F
        "mov edx,DWORD PTR [ebp+0x14]\n\t"  // 0x007E07A1
        "mov eax,DWORD PTR [edx]\n\t"  // 0x007E07A4
        "add eax,0x1\n\t"  // 0x007E07A6
        "mov ecx,DWORD PTR [ebp+0x14]\n\t"  // 0x007E07A9
        "mov DWORD PTR [ecx],eax\n\t"  // 0x007E07AC
        "mov edx,DWORD PTR [ebp-0x1c]\n\t"  // 0x007E07AE
        "add edx,0x1\n\t"  // 0x007E07B1
        "mov DWORD PTR [ebp-0x1c],edx\n\t"  // 0x007E07B4
        "mov eax,DWORD PTR [ebp+0x18]\n\t"  // 0x007E07B7
        "mov ecx,DWORD PTR [eax]\n\t"  // 0x007E07BA
        "sub ecx,0x1\n\t"  // 0x007E07BC
        "mov edx,DWORD PTR [ebp+0x18]\n\t"  // 0x007E07BF
        "mov DWORD PTR [edx],ecx\n\t"  // 0x007E07C2
        "jmp .Lstore_picture_7e077e_%=\n\t"  // 0x007E07C4
        ".Lstore_picture_7e07c6_%=:\n\t"
        "cmp DWORD PTR [ebp-0x4c],0x0\n\t"  // 0x007E07C6
        "je .Lstore_picture_7e07da_%=\n\t"  // 0x007E07CA
        "push 0x2\n\t"  // 0x007E07CC
        "mov eax,DWORD PTR [ebp-0x50]\n\t"  // 0x007E07CE
        "push eax\n\t"  // 0x007E07D1
        "call %P[release]\n\t"  // 0x007E07D2
        "add esp,0x8\n\t"  // 0x007E07D7
        ".Lstore_picture_7e07da_%=:\n\t"
        "mov eax,0x1\n\t"  // 0x007E07DA
        "jmp .Lstore_picture_7e0dc3_%=\n\t"  // 0x007E07DF
        ".Lstore_picture_7e07e4_%=:\n\t"
        "push DWORD PTR [ebp-0x24]\n\t"
        "push DWORD PTR [ebp+0x1c]\n\t"
        "push DWORD PTR [ebp+0x18]\n\t"
        "push DWORD PTR [ebp+0x14]\n\t"
        "push DWORD PTR [ebp+0x10]\n\t"
        "push DWORD PTR [ebp+0x8]\n\t"
        "call %P[interpret]\n\t"
        "add esp,0x18\n\t"
        ".Lstore_picture_7e0dc3_%=:\n\t"
        "lea esp,[ebp-0x84]\n\t"  // 0x007E0DC3
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"  // 0x007E0DC9
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x007E0DCC
        "pop edi\n\t"  // 0x007E0DD3
        "pop esi\n\t"  // 0x007E0DD4
        "pop ebx\n\t"  // 0x007E0DD5
        "mov esp,ebp\n\t"  // 0x007E0DD6
        "pop ebp\n\t"  // 0x007E0DD8
        "ret\n\t"  // 0x007E0DD9
        ".att_syntax prefix\n\t"
        :
        : [allocate] "i"(static_cast<void* (*)(unsigned)>(&memory::runtime::Allocate)),
          [release] "i"(&memory::runtime::Release),
          [interpret] "i"(&InterpretPicture)
        : "memory");
    __builtin_unreachable();
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x007e05d0, nfs::runtime::TimeFormatting::ExpandPicture);
NFS_DIAGNOSTIC_CODE(0x007e05d0, nfs::runtime::TimeFormatting::ExpandPicture);
