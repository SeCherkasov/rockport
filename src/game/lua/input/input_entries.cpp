#include "game/lua/input/chunk_input.h"
#include "core/hook.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) Lookahead_608490(void*) {
    asm volatile("jmp %P0" : : "i"(&ChunkInputStream::Lookahead) : "memory");
}
int __attribute__((naked, noipa)) RefillStream_608450(void*) {
    asm volatile("jmp %P0" : : "i"(&ChunkInputStream::Refill) : "memory");
}
void* __attribute__((naked, noipa)) Init_6084e0(void*, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&ChunkInputStream::Initialize) : "memory");
}
unsigned __attribute__((naked, noipa)) ReadStream_608510(void*, unsigned char*, unsigned) {
    asm volatile("jmp %P0" : : "i"(&ChunkInputStream::Read) : "memory");
}
void* __attribute__((naked, noipa)) Read_608670(void*, void*, unsigned*) {
    asm volatile("jmp %P0" : : "i"(&FileChunkReader::Read) : "memory");
}
void* __attribute__((naked, noipa)) Take_6086b0(void*, void*, unsigned*) {
    asm volatile("jmp %P0" : : "i"(&BufferChunkReader::Take) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00608490, nfs::lua::Lookahead_608490);
NFS_DIAGNOSTIC_CODE(0x00608490, nfs::lua::Lookahead_608490);
NFS_BIND_CODE(0x00608450, nfs::lua::RefillStream_608450);
NFS_DIAGNOSTIC_CODE(0x00608450, nfs::lua::RefillStream_608450);
NFS_BIND_CODE(0x006084e0, nfs::lua::Init_6084e0);
NFS_DIAGNOSTIC_CODE(0x006084e0, nfs::lua::Init_6084e0);
NFS_BIND_CODE(0x00608510, nfs::lua::ReadStream_608510);
NFS_DIAGNOSTIC_CODE(0x00608510, nfs::lua::ReadStream_608510);
NFS_BIND_CODE(0x00608670, nfs::lua::Read_608670);
NFS_DIAGNOSTIC_CODE(0x00608670, nfs::lua::Read_608670);
NFS_BIND_CODE(0x006086b0, nfs::lua::Take_6086b0);
NFS_DIAGNOSTIC_CODE(0x006086b0, nfs::lua::Take_6086b0);
