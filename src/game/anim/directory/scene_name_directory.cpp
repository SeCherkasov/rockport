#include "game/anim/directory/scene_name_directory.h"
#include "core/hook.h"

namespace nfs::anim {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& RecordWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
volatile char& NameByte(unsigned address) {
    return *reinterpret_cast<volatile char*>(address);
}
} // namespace

char* AnimationSceneDirectory::CopyIncoming(AnimationSceneDirectory* directory,
                                           const volatile unsigned* arguments) {
    const unsigned owner = reinterpret_cast<unsigned>(directory);
    const unsigned index = arguments[0];
    // Both record words are loaded, even though only the selector is used.
    const unsigned key = RecordWord(owner + 4u + index * 8u);
    (void)key;
    const unsigned selector = RecordWord(owner + 8u + index * 8u);
    const unsigned name = owner + 0x808u + (selector >> 24) * 0x40u;
    unsigned cursor = 0;
    while (NameByte(name + cursor) != '_') ++cursor;
    const unsigned first = ++cursor;
    while (NameByte(name + cursor) != '_') ++cursor;
    const unsigned length = cursor - first;
    unsigned output = arguments[1];
    // Forward byte stores preserve overlapping source/destination behavior.
    for (unsigned i = 0; i != length; ++i) {
        const char value = NameByte(name + first + i);
        NameByte(output) = value;
        ++output;
    }
    NameByte(output) = '\0';
    return reinterpret_cast<char*>(output);
}

unsigned AnimationSceneDirectory::FindIncoming(AnimationSceneDirectory* directory,
                                              const volatile unsigned* arguments) {
    char* const output = reinterpret_cast<char*>(arguments[1]);
    *reinterpret_cast<volatile char*>(output) = '\0';
    const unsigned count = directory->count;
    if (count == 0) return 0;
    const unsigned key = arguments[0];
    const unsigned owner = reinterpret_cast<unsigned>(directory);
    for (unsigned index = 0; index != count; ++index) {
        if (RecordWord(owner + 4u + index * 8u) == key) {
            return reinterpret_cast<unsigned>(CopyNameSegment(directory, index, output));
        }
    }
    return count;
}

char* NFS_THISCALL AnimationSceneDirectory::CopyNameSegment(AnimationSceneDirectory*, unsigned, char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&CopyIncoming) : "memory");
}

unsigned NFS_THISCALL AnimationSceneDirectory::CopySceneName(AnimationSceneDirectory*, unsigned, char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&FindIncoming) : "memory");
}
} // namespace nfs::anim

NFS_BIND_CODE(0x004461d0, nfs::anim::AnimationSceneDirectory::CopyNameSegment);
NFS_DIAGNOSTIC_CODE(0x004461d0, nfs::anim::AnimationSceneDirectory::CopyNameSegment);
NFS_BIND_CODE(0x00446260, nfs::anim::AnimationSceneDirectory::CopySceneName);
NFS_DIAGNOSTIC_CODE(0x00446260, nfs::anim::AnimationSceneDirectory::CopySceneName);
