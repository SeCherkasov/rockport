#include "game/file/streams/buffers.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) void StreamBuffers::Allocate(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamBuffers::AllocateIncoming) : "memory");
}

__attribute__((naked, noipa)) void StreamBuffers::Release(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamBuffers::ReleaseIncoming) : "memory");
}

__attribute__((naked, noipa)) int StreamBuffers::Fill(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamBuffers::FillIncoming) : "memory");
}

__attribute__((naked, noipa)) int StreamBuffers::WriteByte(int, Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamBuffers::WriteIncoming) : "memory");
}

__attribute__((naked, noipa)) int StreamBuffers::BeginConsole(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamBuffers::BeginIncoming) : "memory");
}

__attribute__((naked, noipa)) void StreamBuffers::EndConsole(int, Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamBuffers::EndIncoming) : "memory");
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007dbb00, nfs::file::StreamBuffers::Allocate);
NFS_DIAGNOSTIC_CODE(0x007dbb00, nfs::file::StreamBuffers::Allocate);
NFS_BIND_CODE(0x007d7660, nfs::file::StreamBuffers::Release);
NFS_DIAGNOSTIC_CODE(0x007d7660, nfs::file::StreamBuffers::Release);
NFS_BIND_CODE(0x007db3e0, nfs::file::StreamBuffers::Fill);
NFS_DIAGNOSTIC_CODE(0x007db3e0, nfs::file::StreamBuffers::Fill);
NFS_BIND_CODE(0x007d47d0, nfs::file::StreamBuffers::WriteByte);
NFS_DIAGNOSTIC_CODE(0x007d47d0, nfs::file::StreamBuffers::WriteByte);
NFS_BIND_CODE(0x007d11b0, nfs::file::StreamBuffers::BeginConsole);
NFS_DIAGNOSTIC_CODE(0x007d11b0, nfs::file::StreamBuffers::BeginConsole);
NFS_BIND_CODE(0x007d1300, nfs::file::StreamBuffers::EndConsole);
NFS_DIAGNOSTIC_CODE(0x007d1300, nfs::file::StreamBuffers::EndConsole);
