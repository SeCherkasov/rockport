#include "game/memory/release_transport.h"
#include "game/audio/nis/nis_rev_detail.h"
#include "game/nis/registry.h"

namespace nfs::audio {
using namespace nis_rev_detail;
namespace {
NFS_NIS_PACKET int FindScene(NISRevManager* self, const volatile unsigned& key) {
    int index;
    asm volatile(
        "push %[key]\n\tmovb $0,0x88(%%esi)\n\tcall %P[find]\n\tadd $4,%%esp"
        : "=a"(index) : "S"(self), [key] "m"(key), [find] "i"(&nis::FindByHash)
        : NFS_NIS_CLOBBERS);
    return index;
}
NFS_NIS_PACKET int FormatAndExists(char* path, const char* format, const char* name) {
    int exists;
    asm volatile(
        "push %[name]\n\tpush %[format]\n\tpush %%esi\n\tcall %P[formatCall]\n\t"
        "push %%esi\n\tcall %P[exists]\n\tadd $16,%%esp"
        : "=a"(exists) : "S"(path), [name] "m"(name), [format] "m"(format),
          [formatCall] "i"(&str::Format), [exists] "i"(&file::Exists)
        : NFS_NIS_CLOBBERS);
    return exists;
}
struct OpenedFile { int length; file::FileHandle* handle; };
NFS_NIS_PACKET void GetSizeAndOpen(char* path, OpenedFile& opened) {
    int length;
    file::FileHandle* handle;
    asm volatile(
        "push %%esi\n\tcall %P[size]\n\tpush $1\n\tmov %%eax,%%edi\n\t"
        "push $1\n\tpush %%esi\n\tcall %P[open]\n\tadd $16,%%esp"
        : "=a"(handle), "=D"(length) : "S"(path),
          [size] "i"(&file::GetSize), [open] "i"(&file::Open_65f680)
        : NFS_NIS_CLOBBERS);
    opened.length = length;
    opened.handle = handle;
}
NFS_NIS_PACKET const void* ReadAndClose(NISRevManager* self,
                                      file::FileHandle* handle, int length) {
    const void* block;
    asm volatile(
        "mov 4(%%esi),%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "push %%eax\n\tcall %P[free]\n\tadd $4,%%esp\n\tmovl $0,4(%%esi)\n\t"
        "1: push $0x1040\n\tpush %%ebx\n\tcall %P[allocate]\n\t"
        "push %%ebx\n\tpush %%eax\n\tpush %%edi\n\t"
        "mov %%eax,4(%%esi)\n\tcall %P[read]\n\t"
        "push %%edi\n\tcall %P[close]\n\t"
        "mov 4(%%esi),%%eax\n\tadd $24,%%esp"
        : "=a"(block) : "S"(self), "D"(handle), "b"(length), [free] "i"(&::nfs::memory::runtime::ReleaseUnspecified),
          [allocate] "i"(&memory::HeapAlloc), [read] "i"(&file::Read),
          [close] "i"(&file::Close)
        : NFS_NIS_CLOBBERS);
    return block;
}
}

void NISRevManager::Open(const volatile unsigned& sceneKey) {
    const int index = FindScene(this, sceneKey);
    if (index == -1) return;
    const volatile nis::Entry* const entries = nis::SequenceEntries();
    const char* const name = entries[index].name;
    char path[0x34];
    if (FormatAndExists(path,
            reinterpret_cast<const char*>(NFS_AT(rdata_00896C64)), name) == 0) {
        static_cast<volatile NISRevManager*>(this)->ready = 0;
        return;
    }
    OpenedFile opened;
    GetSizeAndOpen(path, opened);
    if (opened.handle == nullptr) return;
    DecodeTracks(ReadAndClose(this, opened.handle, opened.length));
    static_cast<volatile NISRevManager*>(this)->ready = 1;
}
void NISRevManager::DecodeTracks(const void* block) {
    unsigned cursor = reinterpret_cast<unsigned>(block);
    auto* const fields = static_cast<volatile NISRevManager*>(this);
    for (unsigned i = 0; i != 16; ++i) {
        const unsigned count = *reinterpret_cast<const volatile unsigned*>(cursor);
        cursor += 4u;
        fields->tracks[i].count = count;
        if (count != 0) {
            fields->tracks[i].samples = reinterpret_cast<const void*>(cursor);
            cursor += count * 12u;
        }
    }
}
}  // namespace nfs::audio
