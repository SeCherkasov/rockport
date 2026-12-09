#include "game/net/http/http_fetch.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include <cstddef>
#include <bit>

namespace nfs::net {
namespace {

struct __attribute__((may_alias)) GetArguments {
    void* volatile fetch;
    volatile int port;
    const char* volatile session;
};
static_assert(offsetof(GetArguments, fetch) == 0);
static_assert(offsetof(GetArguments, port) == 4);
static_assert(offsetof(GetArguments, session) == 8);
static_assert(sizeof(GetArguments) == 12);

struct GetFrame {
    char request[0x200];
    volatile unsigned cookie;
};
static_assert(offsetof(GetFrame, cookie) == 0x200);
static_assert(sizeof(GetFrame) == 0x204);

}  // namespace

int HttpFetch::Get(void* fetch, const char* host, int port,
    const char* path, const char* session) {
    GetArguments arguments{fetch, port, session};
    return GetIncoming(&arguments, host, path);
}

int HttpFetch::GetIncoming(void* original, const char* host, const char* path) {
    auto& arguments = *static_cast<GetArguments*>(original);
    GetFrame frame;
    frame.cookie = runtime::StackCookie::Capture();
    asm volatile("" : "+r"(host) :: "memory");
    const char* const session = arguments.session;
    ::nfs::str::format::PrintfFormatter::PrintBuffer(frame.request,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C8240)), path, session, host);
    const int port = arguments.port;
    void* const fetch = arguments.fetch;
    const int answer = OpenRequest(host, port, frame.request, fetch);
    return std::bit_cast<int>(runtime::StackCookie::PreserveReply(
        frame.cookie, std::bit_cast<unsigned>(answer)));
}

// Native EDX=host, ECX=path; three original caller words are borrowed.
int __attribute__((naked, noipa)) GetFetchEntry_863a40() {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&HttpFetch::GetIncoming) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00863a40, nfs::net::GetFetchEntry_863a40);
NFS_DIAGNOSTIC_CODE(0x00863a40, nfs::net::GetFetchEntry_863a40);
