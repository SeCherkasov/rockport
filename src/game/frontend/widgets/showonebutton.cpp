#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// ShowOneButton, zFe2.obj.

namespace nfs::frontend {
// 0x00598970, 51 bytes. Variadic front of DialogInterface::ShowOneButton
// (0x005988B0, cdecl): the seven named words go on with a 1 slotted in
// before the seventh and the address of the first unnamed word last. The
// callee answers ShowDialog's pointer and so does this. cdecl, bare `ret`.
using ShowOneButton598970Fn = void*(unsigned a, unsigned b, unsigned c,
                                    unsigned d, unsigned e, unsigned f,
                                    int one, unsigned g, void* rest);

void* ShowOneButton_598970(unsigned a, unsigned b, unsigned c, unsigned d,
                           unsigned e, unsigned f, unsigned g, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, g);
    void* const answer =
        ::nfs::CodeAt<ShowOneButton598970Fn>(0x005988b0u)(
            a, b, c, d, e, f, 1, g, reinterpret_cast<void*>(rest));
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005989B0, 120 bytes. One-button dialog from a localized format: the
// string of the seventh argument (0x56bb80, key in edx, falling back to
// 0x9BB9CCC3) is copied into a 0x200-byte frame buffer (0x460ca0) and
// shown through ShowOneButton (0x5988b0) with the first six arguments, 1
// and the variadic tail after the key. Cdecl, variadic, bare ret.
void* ShowOneButton_5989b0(unsigned first, unsigned second, unsigned third,
                           unsigned button, unsigned fourth, unsigned sixth,
                           unsigned key, ...) {
    using SearchFn = const char* NFS_REGPARM3(unsigned, unsigned);
    using CopyFn = char* (char*, const char*, int);
    using ShowFn = void*(unsigned, unsigned, unsigned, unsigned, unsigned,
                         unsigned, unsigned char, const char*, void*);
    const char* text = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, key);
    if (text == nullptr) {
        text = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, 0x9bb9ccc3u);
    }
    char buffer[0x200];
    ::nfs::CodeAt<CopyFn>(0x00460ca0u)(buffer, text, 0x200);
    __builtin_va_list arguments;
    __builtin_va_start(arguments, key);
    void* const shown = ::nfs::CodeAt<ShowFn>(0x005988b0u)(
        first, second, third, button, fourth, sixth, 1, buffer,
        reinterpret_cast<void*>(arguments));
    __builtin_va_end(arguments);
    return shown;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00598A30, 47 bytes. Six-word variadic front of ShowOneButton
// (0x005988B0, cdecl): the fifth word goes twice, a 1 is slotted in before
// the sixth, and the address of the first unnamed word comes last.
// Answers ShowDialog's pointer as the callee does. cdecl, bare `ret`.
using ShowOneButton598a30Fn = void*(unsigned a, unsigned b, unsigned c,
                                    unsigned d, unsigned e, unsigned e2,
                                    int one, unsigned f, void* rest);

void* ShowOneButton_598a30(unsigned a, unsigned b, unsigned c, unsigned d,
                           unsigned e, unsigned f, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, f);
    void* const answer =
        ::nfs::CodeAt<ShowOneButton598a30Fn>(0x005988b0u)(
            a, b, c, d, e, e, 1, f, reinterpret_cast<void*>(rest));
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00598970, nfs::frontend::ShowOneButton_598970);
NFS_DIAGNOSTIC_CODE(0x00598970, nfs::frontend::ShowOneButton_598970);
NFS_BIND_CODE(0x005989b0, nfs::frontend::ShowOneButton_5989b0);
NFS_DIAGNOSTIC_CODE(0x005989b0, nfs::frontend::ShowOneButton_5989b0);
NFS_BIND_CODE(0x00598a30, nfs::frontend::ShowOneButton_598a30);
NFS_DIAGNOSTIC_CODE(0x00598a30, nfs::frontend::ShowOneButton_598a30);
