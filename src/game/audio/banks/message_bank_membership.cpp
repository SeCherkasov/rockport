#include "game/audio/banks/message_bank_layout.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
unsigned ReadByte(const unsigned char* at) {
    return *static_cast<const volatile unsigned char*>(at);
}

const unsigned char* EntryAt(const unsigned char* block, unsigned index) {
    const unsigned wordOffset = ReadByte(block + 8u + index);
    return reinterpret_cast<const unsigned char*>(
        reinterpret_cast<unsigned>(block) + wordOffset * 4u);
}

bool LinkedSlotMatches(const unsigned char* entry, unsigned slot) {
    const int count = *reinterpret_cast<const volatile signed char*>(entry + 4u);
    const unsigned char* link = entry + 12u;
    for (int index = 0; index < count; ++index, link += 8u) {
        if (ReadByte(link) == slot) return true;
    }
    return false;
}
} // namespace

int MessageBankLayout::MentionsSlot(const void* entries, unsigned slot) {
    const auto* const block = static_cast<const unsigned char*>(entries);
    const unsigned count = ReadByte(block + 2u) >> 2;
    int found = 0;
    for (unsigned index = 0; index < count; ++index) {
        const unsigned char* const entry = EntryAt(block, index);
        if (ReadByte(entry + 2u) == slot) return 1;
        // A linked match records success but does not skip later entry reads.
        if (LinkedSlotMatches(entry, slot)) found = 1;
    }
    return found;
}

// Native entry: entry block in ESI and slot in the one cdecl stack word.
// Only its outgoing C++ argument packet is constructed here.
__attribute__((naked, noipa)) int MentionsSlotEntry(unsigned) {
    asm volatile("pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&MessageBankLayout::MentionsSlot) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00834a70, nfs::audio::MentionsSlotEntry);
NFS_DIAGNOSTIC_CODE(0x00834a70, nfs::audio::MentionsSlotEntry);
