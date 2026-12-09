#include "game/runtime/locale/name_text.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"




// MarkMatches, EA library unit 14.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x007F62AF, 97 bytes. In state 2 (+0x108) marks every entry of the
// table at +0xC0 (count +0xB4, stride 0x60) whose name matches the text
// the argument points at, case-blind over 0x1F characters (0x007E66E0),
// with byte +0x5C = 1; in any other state forwards the argument to slot
// +0x28 of the object at +0x04. thiscall, one word, `ret 0x4`; the
// caller 0x007F4AFE overwrites eax.
using Forward7f62afFn = void NFS_THISCALL(void* self, void* request);

void NFS_THISCALL MarkMatches_7f62af(void* self, void* request) {
    if (At<unsigned>(self, 0x108) != 2u) {
        void* const inner = At<void*>(self, 0x4);
        Slot<Forward7f62afFn>(inner, 0x28)(inner, request);
        return;
    }
    unsigned offset = 0u;
    for (unsigned index = 0u; index < At<unsigned>(self, 0xb4); ++index) {
        unsigned char* const entry =
            At<unsigned char*>(self, 0xc0) + offset;
        const char* const name = *static_cast<const char**>(request);
        if (::nfs::runtime::LocaleNameText::ComparePrefix(
                name, reinterpret_cast<const char*>(entry), 0x1fu) == 0) {
            entry[0x5c] = 1u;
        }
        offset += 0x60u;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007f62af, nfs::net::MarkMatches_7f62af);
NFS_DIAGNOSTIC_CODE(0x007f62af, nfs::net::MarkMatches_7f62af);
