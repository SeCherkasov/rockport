#include "game/input/library/input_library_memory.h"

#include <bit>

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

void ReleaseSink_7f18d7() { InputLibraryMemory::Release(); }
int SetSink_7f18ee(void* sink) {
    return std::bit_cast<int>(InputLibraryMemory::InstallRaw(sink));
}
void* Sink_7f1905() { return InputLibraryMemory::Current(); }
void* Post_7f190b(unsigned first, unsigned bytes, unsigned third,
                 unsigned fourth, unsigned fifth) {
    return reinterpret_cast<void*>(
        InputLibraryMemory::SubmitRaw(first, bytes, third, fourth, fifth));
}
int Post_7f1948(unsigned first, unsigned bytes, unsigned third,
                unsigned fourth, unsigned fifth) {
    return std::bit_cast<int>(
        InputLibraryMemory::SubmitRaw(first, bytes, third, fourth, fifth));
}
void* Alloc_7f19ab(unsigned bytes) { return InputLibraryMemory::Allocate(bytes); }
void* AllocTagged_7f19ce(unsigned bytes) {
    return InputLibraryMemory::AllocateArray(bytes);
}
int FreeOne_7f191d(void* block) {
    return std::bit_cast<int>(InputLibraryMemory::FreeRaw(block));
}
int FreeSized_7f1932(void* block, unsigned bytes) {
    return std::bit_cast<int>(InputLibraryMemory::FreeSizedRaw(block, bytes));
}
int FreeOne_7f19e5(void* block) { return FreeOne_7f191d(block); }
int FreeOne_7f305b(void* block) { return FreeOne_7f191d(block); }
__attribute__((naked, noipa))
void* Fill_7f0fe0(void*, int, unsigned) {
    asm volatile("jmp %P[fill]" : :
                 [fill] "i"(&InputLibraryMemory::FillRaw) : "memory");
}
void* Fill_7f1cd2(void* block, int value, unsigned bytes) {
    return Fill_7f0fe0(block, value, bytes);
}
void* Zero_7f1cdb(void* block, unsigned bytes) {
    return InputLibraryMemory::FillRaw(block, 0, bytes);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x007f0fe0, nfs::input::Fill_7f0fe0);
NFS_DIAGNOSTIC_CODE(0x007f0fe0, nfs::input::Fill_7f0fe0);
NFS_BIND_CODE(0x007f1873, nfs::input::Alloc_7f19ab);
NFS_DIAGNOSTIC_CODE(0x007f1873, nfs::input::Alloc_7f19ab);
NFS_BIND_CODE(0x007f18d7, nfs::input::ReleaseSink_7f18d7);
NFS_DIAGNOSTIC_CODE(0x007f18d7, nfs::input::ReleaseSink_7f18d7);
NFS_BIND_CODE(0x007f18ee, nfs::input::SetSink_7f18ee);
NFS_DIAGNOSTIC_CODE(0x007f18ee, nfs::input::SetSink_7f18ee);
NFS_BIND_CODE(0x007f1905, nfs::input::Sink_7f1905);
NFS_DIAGNOSTIC_CODE(0x007f1905, nfs::input::Sink_7f1905);
NFS_BIND_CODE(0x007f190b, nfs::input::Post_7f190b);
NFS_DIAGNOSTIC_CODE(0x007f190b, nfs::input::Post_7f190b);
NFS_BIND_CODE(0x007f1914, nfs::input::Post_7f190b);
NFS_DIAGNOSTIC_CODE(0x007f1914, nfs::input::Post_7f190b);
NFS_BIND_CODE(0x007f191d, nfs::input::FreeOne_7f191d);
NFS_DIAGNOSTIC_CODE(0x007f191d, nfs::input::FreeOne_7f191d);
NFS_BIND_CODE(0x007f1932, nfs::input::FreeSized_7f1932);
NFS_DIAGNOSTIC_CODE(0x007f1932, nfs::input::FreeSized_7f1932);
NFS_BIND_CODE(0x007f1948, nfs::input::Post_7f1948);
NFS_DIAGNOSTIC_CODE(0x007f1948, nfs::input::Post_7f1948);
NFS_BIND_CODE(0x007f19ab, nfs::input::Alloc_7f19ab);
NFS_DIAGNOSTIC_CODE(0x007f19ab, nfs::input::Alloc_7f19ab);
NFS_BIND_CODE(0x007f19ce, nfs::input::AllocTagged_7f19ce);
NFS_DIAGNOSTIC_CODE(0x007f19ce, nfs::input::AllocTagged_7f19ce);
NFS_BIND_CODE(0x007f19e5, nfs::input::FreeOne_7f19e5);
NFS_DIAGNOSTIC_CODE(0x007f19e5, nfs::input::FreeOne_7f19e5);
NFS_BIND_CODE(0x007f1cbc, nfs::input::Alloc_7f19ab);
NFS_DIAGNOSTIC_CODE(0x007f1cbc, nfs::input::Alloc_7f19ab);
NFS_BIND_CODE(0x007f1cd2, nfs::input::Fill_7f1cd2);
NFS_DIAGNOSTIC_CODE(0x007f1cd2, nfs::input::Fill_7f1cd2);
NFS_BIND_CODE(0x007f1cdb, nfs::input::Zero_7f1cdb);
NFS_DIAGNOSTIC_CODE(0x007f1cdb, nfs::input::Zero_7f1cdb);
NFS_BIND_CODE(0x007f3044, nfs::input::AllocTagged_7f19ce);
NFS_DIAGNOSTIC_CODE(0x007f3044, nfs::input::AllocTagged_7f19ce);
NFS_BIND_CODE(0x007f305b, nfs::input::FreeOne_7f305b);
NFS_DIAGNOSTIC_CODE(0x007f305b, nfs::input::FreeOne_7f305b);
