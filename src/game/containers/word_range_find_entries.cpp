#include "game/containers/word_range.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::containers {
namespace {
// Distinct native seats retain cdecl3/full-pointer replies.
#define FIND_WORD_ENTRY(Identity) \
unsigned* FindWord_##Identity(unsigned* first, unsigned* last, const unsigned* value) \
    __attribute__((no_icf, force_align_arg_pointer, optimize("no-optimize-sibling-calls"))); \
unsigned* FindWord_##Identity(unsigned* first, unsigned* last, const unsigned* value) { \
    return FindWord(first, last, value); \
}
FIND_WORD_ENTRY(453320)
FIND_WORD_ENTRY(46fc20)
FIND_WORD_ENTRY(46fdb0)
FIND_WORD_ENTRY(46fe00)
FIND_WORD_ENTRY(46fe50)
FIND_WORD_ENTRY(4b81b0)
FIND_WORD_ENTRY(4b8300)
FIND_WORD_ENTRY(4b8350)
FIND_WORD_ENTRY(4b83a0)
FIND_WORD_ENTRY(4b83f0)
FIND_WORD_ENTRY(4e4c90)
FIND_WORD_ENTRY(579370)
FIND_WORD_ENTRY(5e1cc0)
FIND_WORD_ENTRY(62a3b0)
FIND_WORD_ENTRY(66f5e0)
FIND_WORD_ENTRY(66f630)
FIND_WORD_ENTRY(66f6a0)
FIND_WORD_ENTRY(695c90)
FIND_WORD_ENTRY(695ce0)
FIND_WORD_ENTRY(695d30)
FIND_WORD_ENTRY(695d80)
FIND_WORD_ENTRY(695dd0)
FIND_WORD_ENTRY(695e40)
FIND_WORD_ENTRY(6ec4e0)
FIND_WORD_ENTRY(6ec530)
FIND_WORD_ENTRY(740190)
FIND_WORD_ENTRY(76c2a0)
#undef FIND_WORD_ENTRY
}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x00453320, nfs::containers::FindWord_453320);
NFS_DIAGNOSTIC_CODE(0x00453320, nfs::containers::FindWord_453320);
NFS_BIND_CODE(0x0046fc20, nfs::containers::FindWord_46fc20);
NFS_DIAGNOSTIC_CODE(0x0046fc20, nfs::containers::FindWord_46fc20);
NFS_BIND_CODE(0x0046fdb0, nfs::containers::FindWord_46fdb0);
NFS_DIAGNOSTIC_CODE(0x0046fdb0, nfs::containers::FindWord_46fdb0);
NFS_BIND_CODE(0x0046fe00, nfs::containers::FindWord_46fe00);
NFS_DIAGNOSTIC_CODE(0x0046fe00, nfs::containers::FindWord_46fe00);
NFS_BIND_CODE(0x0046fe50, nfs::containers::FindWord_46fe50);
NFS_DIAGNOSTIC_CODE(0x0046fe50, nfs::containers::FindWord_46fe50);
NFS_BIND_CODE(0x004b81b0, nfs::containers::FindWord_4b81b0);
NFS_DIAGNOSTIC_CODE(0x004b81b0, nfs::containers::FindWord_4b81b0);
NFS_BIND_CODE(0x004b8300, nfs::containers::FindWord_4b8300);
NFS_DIAGNOSTIC_CODE(0x004b8300, nfs::containers::FindWord_4b8300);
NFS_BIND_CODE(0x004b8350, nfs::containers::FindWord_4b8350);
NFS_DIAGNOSTIC_CODE(0x004b8350, nfs::containers::FindWord_4b8350);
NFS_BIND_CODE(0x004b83a0, nfs::containers::FindWord_4b83a0);
NFS_DIAGNOSTIC_CODE(0x004b83a0, nfs::containers::FindWord_4b83a0);
NFS_BIND_CODE(0x004b83f0, nfs::containers::FindWord_4b83f0);
NFS_DIAGNOSTIC_CODE(0x004b83f0, nfs::containers::FindWord_4b83f0);
NFS_BIND_CODE(0x004e4c90, nfs::containers::FindWord_4e4c90);
NFS_DIAGNOSTIC_CODE(0x004e4c90, nfs::containers::FindWord_4e4c90);
NFS_BIND_CODE(0x00579370, nfs::containers::FindWord_579370);
NFS_DIAGNOSTIC_CODE(0x00579370, nfs::containers::FindWord_579370);
NFS_BIND_CODE(0x005e1cc0, nfs::containers::FindWord_5e1cc0);
NFS_DIAGNOSTIC_CODE(0x005e1cc0, nfs::containers::FindWord_5e1cc0);
NFS_BIND_CODE(0x0062a3b0, nfs::containers::FindWord_62a3b0);
NFS_DIAGNOSTIC_CODE(0x0062a3b0, nfs::containers::FindWord_62a3b0);
NFS_BIND_CODE(0x0066f5e0, nfs::containers::FindWord_66f5e0);
NFS_DIAGNOSTIC_CODE(0x0066f5e0, nfs::containers::FindWord_66f5e0);
NFS_BIND_CODE(0x0066f630, nfs::containers::FindWord_66f630);
NFS_DIAGNOSTIC_CODE(0x0066f630, nfs::containers::FindWord_66f630);
NFS_BIND_CODE(0x0066f6a0, nfs::containers::FindWord_66f6a0);
NFS_DIAGNOSTIC_CODE(0x0066f6a0, nfs::containers::FindWord_66f6a0);
NFS_BIND_CODE(0x00695c90, nfs::containers::FindWord_695c90);
NFS_DIAGNOSTIC_CODE(0x00695c90, nfs::containers::FindWord_695c90);
NFS_BIND_CODE(0x00695ce0, nfs::containers::FindWord_695ce0);
NFS_DIAGNOSTIC_CODE(0x00695ce0, nfs::containers::FindWord_695ce0);
NFS_BIND_CODE(0x00695d30, nfs::containers::FindWord_695d30);
NFS_DIAGNOSTIC_CODE(0x00695d30, nfs::containers::FindWord_695d30);
NFS_BIND_CODE(0x00695d80, nfs::containers::FindWord_695d80);
NFS_DIAGNOSTIC_CODE(0x00695d80, nfs::containers::FindWord_695d80);
NFS_BIND_CODE(0x00695dd0, nfs::containers::FindWord_695dd0);
NFS_DIAGNOSTIC_CODE(0x00695dd0, nfs::containers::FindWord_695dd0);
NFS_BIND_CODE(0x00695e40, nfs::containers::FindWord_695e40);
NFS_DIAGNOSTIC_CODE(0x00695e40, nfs::containers::FindWord_695e40);
NFS_BIND_CODE(0x006ec4e0, nfs::containers::FindWord_6ec4e0);
NFS_DIAGNOSTIC_CODE(0x006ec4e0, nfs::containers::FindWord_6ec4e0);
NFS_BIND_CODE(0x006ec530, nfs::containers::FindWord_6ec530);
NFS_DIAGNOSTIC_CODE(0x006ec530, nfs::containers::FindWord_6ec530);
NFS_BIND_CODE(0x00740190, nfs::containers::FindWord_740190);
NFS_DIAGNOSTIC_CODE(0x00740190, nfs::containers::FindWord_740190);
NFS_BIND_CODE(0x0076c2a0, nfs::containers::FindWord_76c2a0);
NFS_DIAGNOSTIC_CODE(0x0076c2a0, nfs::containers::FindWord_76c2a0);

// Preserve the six aliases already sharing the 453320 seat.
NFS_BIND_CODE(0x0040e160, nfs::containers::FindWord_453320);
NFS_DIAGNOSTIC_CODE(0x0040e160, nfs::containers::FindWord_453320);
NFS_BIND_CODE(0x0040e5e0, nfs::containers::FindWord_453320);
NFS_DIAGNOSTIC_CODE(0x0040e5e0, nfs::containers::FindWord_453320);
NFS_BIND_CODE(0x0040e600, nfs::containers::FindWord_453320);
NFS_DIAGNOSTIC_CODE(0x0040e600, nfs::containers::FindWord_453320);
NFS_BIND_CODE(0x0040f920, nfs::containers::FindWord_453320);
NFS_DIAGNOSTIC_CODE(0x0040f920, nfs::containers::FindWord_453320);
NFS_BIND_CODE(0x0040f970, nfs::containers::FindWord_453320);
NFS_DIAGNOSTIC_CODE(0x0040f970, nfs::containers::FindWord_453320);
NFS_BIND_CODE(0x0040f9c0, nfs::containers::FindWord_453320);
NFS_DIAGNOSTIC_CODE(0x0040f9c0, nfs::containers::FindWord_453320);
