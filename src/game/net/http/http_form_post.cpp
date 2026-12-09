#include "game/net/http/http_fetch.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include <cstddef>
#include <bit>

namespace nfs::net {
int PointAtHost_8638a0(const char* host, int port);

namespace {

// The native caller retains these four words across the formatting callback.
struct __attribute__((may_alias)) FormArguments {
    void* volatile fetch;
    volatile int port;
    const char* volatile path;
    const char* volatile session;
};
static_assert(offsetof(FormArguments, fetch) == 0);
static_assert(offsetof(FormArguments, port) == 4);
static_assert(offsetof(FormArguments, path) == 8);
static_assert(offsetof(FormArguments, session) == 12);
static_assert(sizeof(FormArguments) == 16);

struct FormFrame {
    char request[0x200];
    volatile unsigned cookie;
};
static_assert(offsetof(FormFrame, cookie) == 0x200);
static_assert(sizeof(FormFrame) == 0x204);

unsigned BodyLength(const char* text) {
    unsigned cursor = reinterpret_cast<unsigned>(text);
    while (*reinterpret_cast<const volatile unsigned char*>(cursor) != 0u) {
        ++cursor;
    }
    return cursor - reinterpret_cast<unsigned>(text);
}

}  // namespace

// The accepted transport borrows EAX=request and ESI=fetch, cdecl host/port.
int __attribute__((naked, noipa)) HttpFetch::OpenRequest(
    [[maybe_unused]] const char* host, [[maybe_unused]] int port,
    [[maybe_unused]] const char* request, [[maybe_unused]] void* fetch) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-12\n\t"
        "movl 16(%%ebp),%%eax\n\tmovl 20(%%ebp),%%esi\n\t"
        "pushl 12(%%ebp)\n\tpushl 8(%%ebp)\n\tcall %P0\n\t"
        "addl $8,%%esp\n\tpopl %%esi\n\t.cfi_restore 6\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: "i"(&PointAtHost_8638a0) : "memory");
}

int HttpFetch::PostForm(void* fetch, const char* host, int port,
    const char* path, const char* session, const char* body) {
    FormArguments arguments{fetch, port, path, session};
    return PostFormIncoming(&arguments, host, body);
}

int HttpFetch::PostFormIncoming(void* original, const char* host, const char* body) {
    auto& arguments = *static_cast<FormArguments*>(original);
    FormFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    const unsigned length = BodyLength(body);
    // ESI holds this input across Print; it is not a late caller-cell read.
    asm volatile("" : "+r"(host) :: "memory");
    const char* const path = arguments.path;
    const char* const session = arguments.session;
    ::nfs::str::format::PrintfFormatter::PrintBuffer(frame.request,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C82B0)),
        path, session, static_cast<int>(length), host, body);
    const int port = arguments.port;
    void* const fetch = arguments.fetch;
    const int answer = OpenRequest(host, port, frame.request, fetch);
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        frame.cookie, std::bit_cast<unsigned>(answer)));
}

// Native EDX=host, ECX=body; EAX is unused. Four caller words remain borrowed.
int __attribute__((naked, noipa)) PostFormEntry_863aa0() {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&HttpFetch::PostFormIncoming) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00863aa0, nfs::net::PostFormEntry_863aa0);
NFS_DIAGNOSTIC_CODE(0x00863aa0, nfs::net::PostFormEntry_863aa0);
