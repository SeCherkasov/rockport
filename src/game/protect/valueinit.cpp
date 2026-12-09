#include "core/hook.h"
#include "core/original.h"

// Protected values built in place: the word at +0x04 is the source put
// through one of the mixing pairs (protect/ops.cpp), whose two arguments
// are the same word. The constructors answer the object; the plain
// setters answer the mixed word.

namespace nfs::protect {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Mixers: cdecl, two words, answer in eax.
using Mix666Fn = unsigned(unsigned first, unsigned second);

// 0x006669C0, 28 bytes. From the word at `source`, mixed by 0x006662B0.
// Thiscall, `ret 4`.
void* NFS_THISCALL CopyConstruct_6669c0(void* self, const unsigned* source) {
    const unsigned value = *source;
    At<unsigned>(self, 0x4) =
        ::nfs::CodeAt<Mix666Fn>(0x006662b0u)(value, value);
    return self;
}

// 0x00666A20, 28 bytes. As 0x006669C0 with the mixer 0x00666320.
// Thiscall, `ret 4`.
void* NFS_THISCALL CopyConstruct_666a20(void* self, const unsigned* source) {
    const unsigned value = *source;
    At<unsigned>(self, 0x4) =
        ::nfs::CodeAt<Mix666Fn>(0x00666320u)(value, value);
    return self;
}

// 0x00666A80, 29 bytes. Default: +0x04 first takes 0x9B35FE3A, then zero
// mixed by 0x006662B0. Thiscall, bare `ret`.
void* NFS_THISCALL Construct_666a80(void* self) {
    At<unsigned>(self, 0x4) = 0x9b35fe3au;
    At<unsigned>(self, 0x4) = ::nfs::CodeAt<Mix666Fn>(0x006662b0u)(0u, 0u);
    return self;
}

// 0x00666CE0, 29 bytes. Default: +0x04 first takes 0x6C0F87BF, then zero
// mixed by 0x00666320. Thiscall, bare `ret`.
void* NFS_THISCALL Construct_666ce0(void* self) {
    At<unsigned>(self, 0x4) = 0x6c0f87bfu;
    At<unsigned>(self, 0x4) = ::nfs::CodeAt<Mix666Fn>(0x00666320u)(0u, 0u);
    return self;
}

// 0x006E6520, 18 bytes. The short argument, sign-extended, mixed by
// 0x006E6150; the answer is the mixed word. Stdcall, `ret 4`.
unsigned NFS_STDCALL MixShort_6e6520(short value) {
    const int wide = value;
    return ::nfs::CodeAt<Mix666Fn>(0x006e6150u)(
        static_cast<unsigned>(wide), static_cast<unsigned>(wide));
}

// 0x006E6670, 25 bytes. +0x04 takes the short argument, sign-extended and
// mixed by 0x006E6150; eax keeps the mixed word. Thiscall, `ret 4`.
unsigned NFS_THISCALL SetShort_6e6670(void* self, short value) {
    const int wide = value;
    const unsigned mixed = ::nfs::CodeAt<Mix666Fn>(0x006e6150u)(
        static_cast<unsigned>(wide), static_cast<unsigned>(wide));
    At<unsigned>(self, 0x4) = mixed;
    return mixed;
}

// 0x006E6980, 29 bytes. From the short at `source`, sign-extended and
// mixed by 0x006E6150. Thiscall, `ret 4`.
void* NFS_THISCALL CopyConstruct_6e6980(void* self, const short* source) {
    const int wide = *source;
    At<unsigned>(self, 0x4) = ::nfs::CodeAt<Mix666Fn>(0x006e6150u)(
        static_cast<unsigned>(wide), static_cast<unsigned>(wide));
    return self;
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x006669c0, nfs::protect::CopyConstruct_6669c0);
NFS_DIAGNOSTIC_CODE(0x006669c0, nfs::protect::CopyConstruct_6669c0);
NFS_BIND_CODE(0x00666a20, nfs::protect::CopyConstruct_666a20);
NFS_DIAGNOSTIC_CODE(0x00666a20, nfs::protect::CopyConstruct_666a20);
NFS_BIND_CODE(0x00666a80, nfs::protect::Construct_666a80);
NFS_DIAGNOSTIC_CODE(0x00666a80, nfs::protect::Construct_666a80);
NFS_BIND_CODE(0x00666ce0, nfs::protect::Construct_666ce0);
NFS_DIAGNOSTIC_CODE(0x00666ce0, nfs::protect::Construct_666ce0);
NFS_BIND_CODE(0x006e6520, nfs::protect::MixShort_6e6520);
NFS_DIAGNOSTIC_CODE(0x006e6520, nfs::protect::MixShort_6e6520);
NFS_BIND_CODE(0x006e6670, nfs::protect::SetShort_6e6670);
NFS_DIAGNOSTIC_CODE(0x006e6670, nfs::protect::SetShort_6e6670);
NFS_BIND_CODE(0x006e6980, nfs::protect::CopyConstruct_6e6980);
NFS_DIAGNOSTIC_CODE(0x006e6980, nfs::protect::CopyConstruct_6e6980);
