#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
}  // namespace nfs::frontend
namespace nfs::str {
}  // namespace nfs::str



// PostText, zFe2.obj.

namespace nfs::frontend {
namespace {

using Find5985c0Fn = unsigned NFS_REGPARM3(unsigned unused_eax, unsigned key);
using CopyN5985c0Fn = char* (char* destination, const char* source, int count);
using Show5985c0Fn = void*(unsigned first, unsigned second, unsigned third,
                           const char* format, void* arguments);

// The two dialog posters below differ only in the body they call: the
// string for the key (0x0056BB80, key in edx), or for 0x9BB9CCC3 when the
// table has none, is copied into 0x200 bytes of the frame (0x00460CA0) and
// shown with the first three words and the caller's variadic tail.
__attribute__((always_inline)) inline void* PostTextTo_5985c0(
    unsigned target, unsigned first, unsigned second, unsigned third,
    unsigned key, void* arguments) {
    char text[0x200];
    unsigned found = ::nfs::Named<Find5985c0Fn>(&::nfs::frontend::FindByHash)(0, key);
    if (found == 0) {
        found = ::nfs::Named<Find5985c0Fn>(&::nfs::frontend::FindByHash)(0, 0x9bb9ccc3u);
    }
    ::nfs::CodeAt<CopyN5985c0Fn>(0x00460ca0u)(
        text, reinterpret_cast<const char*>(found), 0x200);
    return ::nfs::CodeAt<Show5985c0Fn>(target)(first, second, third, text,
                                               arguments);
}

}  // namespace

// 0x005985C0, 94 bytes. Posts through 0x00598510. cdecl, variadic, bare
// `ret`, answers what it answers.
void* PostText_5985c0(unsigned first, unsigned second, unsigned third,
                      unsigned key, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, key);
    void* const answer = PostTextTo_5985c0(CodeAddress(0x00598510u), first,
                                           second, third,
                                           key, rest);
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00598700, 94 bytes. The same through 0x00598620. cdecl, variadic, bare
// `ret`.
void* PostText_598700(unsigned first, unsigned second, unsigned third,
                      unsigned key, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, key);
    void* const answer = PostTextTo_5985c0(CodeAddress(0x00598620u), first,
                                           second, third,
                                           key, rest);
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00598850, 94 bytes. The same through 0x00598760, which answers
// nothing; eax is whatever it leaves. cdecl, variadic, bare `ret`.
void* PostText_598850(unsigned first, unsigned second, unsigned third,
                      unsigned key, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, key);
    void* const answer = PostTextTo_5985c0(CodeAddress(0x00598760u), first,
                                           second, third,
                                           key, rest);
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005985c0, nfs::frontend::PostText_5985c0);
NFS_DIAGNOSTIC_CODE(0x005985c0, nfs::frontend::PostText_5985c0);
NFS_BIND_CODE(0x00598700, nfs::frontend::PostText_598700);
NFS_DIAGNOSTIC_CODE(0x00598700, nfs::frontend::PostText_598700);
NFS_BIND_CODE(0x00598850, nfs::frontend::PostText_598850);
NFS_DIAGNOSTIC_CODE(0x00598850, nfs::frontend::PostText_598850);
