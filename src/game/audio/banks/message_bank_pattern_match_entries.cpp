#include "game/audio/banks/message_bank_pattern_match.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) unsigned MessageBankPatternMatch::Mask(void*, const int*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : "i"(&MaskIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankPatternMatch::Matches(void*, int, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : "i"(&MatchesIncoming) : "memory");
}
__attribute__((naked, noipa)) int NFS_REGPARM3 MessageBankPatternMatch::IntersectsEntry(void*, int, void*, const unsigned*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret" : : "i"(&IntersectsIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankPatternMatch::Intersects(void*, void*, const unsigned*) {
    asm volatile("leal 12(%%esp),%%edx\n\tmovl 8(%%esp),%%ecx\n\tmovl 4(%%esp),%%eax\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret" : : "i"(&IntersectsIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0083423f, nfs::audio::MessageBankPatternMatch::Mask);
NFS_DIAGNOSTIC_CODE(0x0083423f, nfs::audio::MessageBankPatternMatch::Mask);
NFS_BIND_CODE(0x0083428e, nfs::audio::MessageBankPatternMatch::IntersectsEntry);
NFS_DIAGNOSTIC_CODE(0x0083428e, nfs::audio::MessageBankPatternMatch::IntersectsEntry);
NFS_BIND_CODE(0x00834d07, nfs::audio::MessageBankPatternMatch::Matches);
NFS_DIAGNOSTIC_CODE(0x00834d07, nfs::audio::MessageBankPatternMatch::Matches);
