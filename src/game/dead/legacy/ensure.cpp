#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
void* Alloc_7f3b06(unsigned size);
}  // namespace nfs::net
namespace nfs::sweep53 {
void SetRouter_7f3fa4(void* router);
}  // namespace nfs::sweep53



namespace nfs::sweep53 {

namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::sweep53

namespace nfs::dead {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007F3E24, 62 bytes. Touches *first (0x007F3FA4) and, when the global
// at 0x009BB424 is still null, creates it: four bytes from 0x007F3B06
// built by 0x007F3B64 (thiscall, the three arguments); a failed
// allocation stores null. cdecl, `ret`; eax leaves holding 0x009BB424 on
// both exits, and the caller stores it at +0xC8 (0x005267E4).
using Touch7f3e24Fn = void(void* value);
using Alloc7f3e24Fn = void*(unsigned size);
using Build7f3e24Fn = void* NFS_THISCALL(void* self, void** first,
                                         unsigned second, unsigned third);

void* Ensure_7f3e24(void** first, unsigned second, unsigned third) {
    ::nfs::Named<Touch7f3e24Fn>(&::nfs::sweep53::SetRouter_7f3fa4)(*first);
    void* const existing = NFS_OBJ(bss_009BB424);
    if (existing != nullptr) {
        return existing;
    }
    void* object = ::nfs::Named<Alloc7f3e24Fn>(&::nfs::net::Alloc_7f3b06)(4u);
    if (object != nullptr) {
        object = ::nfs::CodeAt<Build7f3e24Fn>(0x007f3b64u)(object, first, second,
                                                   third);
    }
    NFS_OBJ(bss_009BB424) = object;
    return object;
}
}  // namespace nfs::dead

NFS_BIND_CODE(0x007f3e24, nfs::dead::Ensure_7f3e24);
NFS_DIAGNOSTIC_CODE(0x007f3e24, nfs::dead::Ensure_7f3e24);
