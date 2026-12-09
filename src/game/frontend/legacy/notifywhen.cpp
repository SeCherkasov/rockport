#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// NotifyWhen, zFe2.obj.

namespace nfs::frontend {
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

// 0x00574290, 50 bytes. When 0x0054E760 (cdecl: the second and third
// arguments and the word +0x2C; byte answer) agrees, the object's own
// slot +0x4 gets the first argument and message 0x0C407210. thiscall,
// `ret 0xc`.
using Check574290Fn = unsigned char(unsigned a, unsigned b, unsigned c);
using Notify574290Fn = void NFS_THISCALL(void* self, unsigned a,
                                         unsigned message);

void NFS_THISCALL NotifyWhen_574290(void* self, unsigned a, unsigned b,
                                    unsigned c) {
    if (::nfs::CodeAt<Check574290Fn>(0x0054e760u)(
            b, c, At<unsigned>(self, 0x2c)) == 0) {
        return;
    }
    Slot<Notify574290Fn>(self, 0x4)(self, a, 0x0c407210u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00574290, nfs::frontend::NotifyWhen_574290);
NFS_DIAGNOSTIC_CODE(0x00574290, nfs::frontend::NotifyWhen_574290);
