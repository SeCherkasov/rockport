#include "core/original_data/shared/text_tokens.h"
#include "game/race/status/race_publication.h"
#include "game/race/racers/racer_info.h"
#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { unsigned RandomBelow(unsigned); }

namespace nfs::str {
unsigned Hash(const char*);
int Format(char*, const char*, ...);
int Compare(const char*, const char*);
}

namespace nfs::race {
namespace {
using Word = unsigned __attribute__((may_alias));
using SignedWord = int __attribute__((may_alias));
unsigned CurrentStatus() {
    return *reinterpret_cast<const volatile Word*>(::nfs::race::PublishedRaceStatus::Address());
}
int RacerCount(unsigned status) {
    return *reinterpret_cast<const volatile SignedWord*>(status + 0x1958u);
}

// Hash's text word remains pending below HasString's hash word. The byte
// provider is deliberately captured as physical EAX, without a guessed API.
unsigned __attribute__((naked, noipa)) ProbeNameSet() {
    __asm__ volatile(
        "pushl $" NFS_ASM_AT(rdata_008A3924, +0x0, 0x008a3924) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[hash]\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(5684224) "\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [hash] "i"(&str::Hash) : "memory");
}

// Keep RandomBelow's bound pending through Format, Hash and localization.
// The same published 32-byte buffer is used by all three calls and retries.
const char* __attribute__((naked, noipa)) DrawName(char*) {
    __asm__ volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%esi\n\t"
        "pushl $150\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[random]\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(rdata_008A3914, +0x0, 0x008a3914) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[format]\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[hash]\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        "addl $24,%%esp\n\t.cfi_adjust_cfa_offset -24\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [random] "i"(&math::RandomBelow), [format] "i"(&str::Format),
           [hash] "i"(&str::Hash) : "memory");
}
} // namespace

unsigned NFS_THISCALL RacerInfo::ChooseRandomName(RacerInfo* racer) {
    const unsigned exists = ProbeNameSet();
    if ((exists & 0xffu) == 0) {
        static_cast<volatile RacerInfo*>(racer)->displayName = NFS_AT(unknownUppercaseText);
        return exists;
    }

    char text[0x20];
    for (;;) {
        const char* const name = DrawName(text);
        unsigned status = CurrentStatus();
        int count = RacerCount(status);
        bool taken = false;
        if (count > 0) {
            int index = 0;
            unsigned offset = 0;
            do {
                const unsigned other = *reinterpret_cast<const volatile Word*>(
                    status + offset + 0x20u);
                if (other != 0) {
                    if (str::Compare(name, reinterpret_cast<const char*>(other)) == 0) {
                        taken = true;
                        break;
                    }
                    // A failed comparison may replace the race status. A null
                    // name performs no callback and retains the held pointer.
                    status = CurrentStatus();
                }
                count = RacerCount(status);
                ++index;
                offset += sizeof(RacerInfo);
            } while (index < count);
        }
        if (taken) continue;
        static_cast<volatile RacerInfo*>(racer)->displayName = reinterpret_cast<unsigned>(name);
        return status;
    }
}
} // namespace nfs::race

NFS_BIND_CODE(0x005dc800, nfs::race::RacerInfo::ChooseRandomName);
NFS_DIAGNOSTIC_CODE(0x005dc800, nfs::race::RacerInfo::ChooseRandomName);
