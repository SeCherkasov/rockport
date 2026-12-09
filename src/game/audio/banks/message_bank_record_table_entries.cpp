#include "game/audio/banks/message_bank_record_table.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((naked, noipa)) void MessageBankRecordTable::SetStorage(int, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&record_table_detail::SetStorage) : "memory");
}
__attribute__((naked, noipa)) short MessageBankRecordTable::InsertionIndex(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&record_table_detail::InsertionIndex) : "memory");
}
__attribute__((naked, noipa)) short MessageBankRecordTable::FindFirst(unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&record_table_detail::FindFirst) : "memory");
}
__attribute__((naked, noipa)) short MessageBankRecordTable::FindPair(unsigned, unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&record_table_detail::FindPair) : "memory");
}
__attribute__((naked, noipa)) int MessageBankRecordTable::AboveBound(int, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&record_table_detail::AboveBound) : "memory");
}
__attribute__((naked, noipa)) int MessageBankRecordTable::IndexOf(const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&record_table_detail::IndexOf) : "memory");
}
}
NFS_BIND_CODE(0x008326a8, nfs::audio::MessageBankRecordTable::BytesFor);
NFS_DIAGNOSTIC_CODE(0x008326a8, nfs::audio::MessageBankRecordTable::BytesFor);
NFS_BIND_CODE(0x008326b0, nfs::audio::MessageBankRecordTable::SetStorage);
NFS_DIAGNOSTIC_CODE(0x008326b0, nfs::audio::MessageBankRecordTable::SetStorage);
NFS_BIND_CODE(0x008326ec, nfs::audio::MessageBankRecordTable::InsertionIndex);
NFS_DIAGNOSTIC_CODE(0x008326ec, nfs::audio::MessageBankRecordTable::InsertionIndex);
NFS_BIND_CODE(0x008327ff, nfs::audio::MessageBankRecordTable::FindFirst);
NFS_DIAGNOSTIC_CODE(0x008327ff, nfs::audio::MessageBankRecordTable::FindFirst);
NFS_BIND_CODE(0x00832853, nfs::audio::MessageBankRecordTable::FindPair);
NFS_DIAGNOSTIC_CODE(0x00832853, nfs::audio::MessageBankRecordTable::FindPair);
NFS_BIND_CODE(0x008328cc, nfs::audio::MessageBankRecordTable::AboveBound);
NFS_DIAGNOSTIC_CODE(0x008328cc, nfs::audio::MessageBankRecordTable::AboveBound);
NFS_BIND_CODE(0x008328fa, nfs::audio::MessageBankRecordTable::IndexOf);
NFS_DIAGNOSTIC_CODE(0x008328fa, nfs::audio::MessageBankRecordTable::IndexOf);
NFS_BIND_CODE(0x00832ace, nfs::audio::MessageBankRecordTable::Insert);
NFS_DIAGNOSTIC_CODE(0x00832ace, nfs::audio::MessageBankRecordTable::Insert);
NFS_BIND_CODE(0x00832ba8, nfs::audio::MessageBankRecordTable::RecordFor);
NFS_DIAGNOSTIC_CODE(0x00832ba8, nfs::audio::MessageBankRecordTable::RecordFor);
