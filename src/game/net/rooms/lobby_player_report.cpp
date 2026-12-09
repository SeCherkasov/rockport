#include "game/net/rooms/request_storage.h"
#include "game/net/rooms/lobbycore.h"

#include "core/hook.h"
#include "game/init/build_identity.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
thread::SystemMutex& ReportMutex() {
    return thread::SystemMutex::At(reinterpret_cast<void*>(NFS_AT_INT(lobbyRequestMutex)));
}
volatile void* ReportCounter() {
    return reinterpret_cast<volatile void*>(NFS_AT_INT(lobbyRequestCounter));
}
void LeaveReportGuard() {
    platform::InterlockedDecrement(ReportCounter());
    ReportMutex().Unlock();
}
const char* BeginPlayerReport(const volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));
const char* BeginPlayerReport(const volatile unsigned* incoming) {
    ReportMutex().Lock();
    platform::InterlockedIncrement(ReportCounter());
    const char* const name = Text(incoming[0]);
    if (name == nullptr || *reinterpret_cast<const volatile unsigned char*>(name) == 0) {
        LeaveReportGuard();
        return nullptr;
    }
    return name;
}

// PERS's name/key are pending before the last byte of the actual text is cleared.
__attribute__((naked, noipa)) void WritePlayerReportName(char*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-12\n\tandl $-16,%%esp\n\t"
        "movl 8(%%ebp),%%edi\n\tmovb $0,(%%edi)\n\tincl %%edi\n\t"
        "xorl %%eax,%%eax\n\tmovl $15,%%ecx\n\trep stosl\n\tstosw\n\t"
        "pushl 12(%%ebp)\n\tpushl %[key]\n\tstosb\n\t"
        "pushl $64\n\tpushl 8(%%ebp)\n\tcall %P[write]\n\t"
        "movl -4(%%ebp),%%edi\n\t.cfi_restore 7\n\tmovl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [key] "i"(NFS_AT_INT(rdata_008B6D40)), [write] "i"(&PutEscapedParameter) : "memory");
}

// The queue's seven words are pending during lazy acquisition of its owner.
__attribute__((naked, noipa)) int QueuePlayerReport(char*, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl $0\n\tpushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\tpushl $0\n\t"
        "pushl 20(%%ebp)\n\tpushl 8(%%ebp)\n\tpushl $0x72657074\n\t"
        "call %P[root]\n\tmovl %%eax,%%ecx\n\tcall %P[queue]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [root] "i"(&LobbyCore::Global), [queue] "i"(&PendingRequestList::AllocateAndLink) : "memory");
}
int PublishPlayerReport(char*, const volatile unsigned*, const char*, unsigned)
    __attribute__((noipa, force_align_arg_pointer));
int PublishPlayerReport(char* text, const volatile unsigned* incoming,
                        const char* name, unsigned kind) {
    WritePlayerReportName(text, name);
    const char* const language = init::BuildIdentity::RegionCode();
    PutEscapedParameter(text, 64, Text(NFS_AT_INT(rdata_008B6DD8)), language);
    ParameterTextEditor::PutInteger(text, 64, Text(NFS_AT_INT(rdata_008B6F04)),
                                    static_cast<int>(kind));
    const unsigned second = incoming[3];
    const unsigned first = incoming[2];
    const int reply = QueuePlayerReport(text, first, second,
        reinterpret_cast<unsigned>(&LobbyCore::CompletePendingRequest));
    LeaveReportGuard();
    return reply;
}
} // namespace

int LobbyCore::PostPlayerReport(void* unusedReceiver, const char* name, unsigned kind,
                                void* callback, void* context) {
    return PostPlayerReportEntry(unusedReceiver, name, kind, callback, context);
}
int NFS_THISCALL LobbyCore::PostPlayerReportEntry(void*, const char*, unsigned, void*, void*) {
    // Actual text E-64, conditional savedESI E-68 and savedEDI E-72. The
    // private CFA anchor is below all three, so callbacks see native homes.
    asm volatile(
        "subl $72,%%esp\n\t.cfi_def_cfa_offset 76\n\t"
        "pushl %%ebp\n\t.cfi_def_cfa_offset 80\n\t.cfi_offset 5,-80\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "leal 80(%%ebp),%%edx\n\tpushl %%edx\n\tcall %P[begin]\n\t"
        "testl %%eax,%%eax\n\tjz 2f\n\t"
        "movl %%esi,8(%%ebp)\n\t.cfi_offset 6,-72\n\tmovl 84(%%ebp),%%esi\n\t"
        "cmpl $0x100,%%esi\n\tjb 1f\n\tcmpl $0x700,%%esi\n\tja 1f\n\t"
        "movl %%edi,4(%%ebp)\n\t.cfi_offset 7,-76\n\t"
        "pushl %%esi\n\tpushl %%eax\n\tleal 80(%%ebp),%%edx\n\tpushl %%edx\n\t"
        "leal 12(%%ebp),%%edx\n\tpushl %%edx\n\tcall %P[publish]\n\t"
        "movl 4(%%ebp),%%edi\n\t.cfi_restore 7\n\tjmp 3f\n\t"
        // The original invalid-kind exit retains both the counter and the lock.
        "1: movl $-1,%%eax\n\t"
        "3: movl 8(%%ebp),%%esi\n\t.cfi_restore 6\n\tjmp 4f\n\t"
        "2: movl $-1,%%eax\n\t"
        "4: movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,76\n\t"
        "addl $72,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $16"
        : : [begin] "i"(&BeginPlayerReport), [publish] "i"(&PublishPlayerReport) : "memory", "cc");
}
} // namespace nfs::net

NFS_BIND_CODE(0x00796f60, nfs::net::LobbyCore::PostPlayerReportEntry);
NFS_DIAGNOSTIC_CODE(0x00796f60, nfs::net::LobbyCore::PostPlayerReportEntry);
