#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::str {
char* ToUpper(char* text);
unsigned Hash(const char* text);
}  // namespace nfs::str



namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00516300 -- the base name without its extension: the destination in
// eax, the source in esi, nothing on the stack, and the destination comes
// back in eax (the caller pushes it at 0x0051647C). The original reads no
// ecx, so the thunk may carry the target there. Ours:
// nfs::frontend::BaseNameWithoutExtension_516300 behind its own thunk.
NFS_PASS_EAX_ESI_CDECL_R(char*, BaseName_516450,
                         (char*, const char*), 0x00516300u)

// 0x00460F50 bToUpper, cdecl, one word; the answer is not read.
using ToUpper_516450Fn = char*(char* text);
// 0x00465A70 Heap_Alloc, cdecl: the size, then the flags (0 here).
using HeapAlloc_516450Fn = void*(unsigned size, unsigned flags);
// 0x00460CA0 bStrNCpy, cdecl, three words; the answer is not read.
using CopyN_516450Fn = char*(char* destination, const char* source,
                             int room);
// 0x00460BF0 bStringHash, cdecl, one word.
using Hash_516450Fn = unsigned(const char* text);

}  // namespace

// 0x00516450, 149 bytes. stdcall, `ret 0xC`, and ecx is not read. The first
// word is never read either; the second is the number of records and the
// third the records, 0x18 bytes each: +0x04 a file name, +0x08 its kind,
// +0x10 what the name becomes and +0x14 a word cleared here. For each record
// the base name of the file, without its extension, is upper-cased in a
// 0x100-byte frame buffer; kind 4 gets a heap copy of it (0x100 bytes,
// bStrNCpy with room 0x100), every other kind its bStringHash (kinds 1 and 2
// and the rest reach two separate call sites in the original with the same
// effect). The answer is `mov al,1` on every path, including a count that
// is not positive.
bool NFS_STDCALL PrepareNames_516450([[maybe_unused]] void* unused,
                                     int count, unsigned char* records) {
    if (count > 0) {
        char buffer[0x100];
        unsigned char* record = records;
        for (int left = count; left != 0; --left) {
            char* const base =
                BaseName_516450(buffer, At<const char*>(record, 0x4));
            ::nfs::Named<ToUpper_516450Fn>(&::nfs::str::ToUpper)(base);
            if (At<int>(record, 0x8) == 4) {
                char* const copy = static_cast<char*>(
                    ::nfs::Named<HeapAlloc_516450Fn>(&::nfs::memory::HeapAlloc)(0x100u,
                                                                   0u));
                ::nfs::CodeAt<CopyN_516450Fn>(0x00460ca0u)(copy, buffer,
                                                           0x100);
                At<char*>(record, 0x10) = copy;
            } else {
                At<unsigned>(record, 0x10) =
                    ::nfs::Named<Hash_516450Fn>(&::nfs::str::Hash)(buffer);
            }
            At<unsigned>(record, 0x14) = 0;
            record += 0x18;
        }
    }
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00516450, nfs::frontend::PrepareNames_516450);
NFS_DIAGNOSTIC_CODE(0x00516450, nfs::frontend::PrepareNames_516450);
