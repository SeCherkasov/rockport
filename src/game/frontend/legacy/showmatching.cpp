#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// ShowMatching, zFe.obj.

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

// 0x0051FA50, 104 bytes. Walks the ring whose link sits at +0x154 (node =
// link - 4, the end being the head itself; a null link gives a null node
// the original then reads through -- kept). Every node whose +0x2C equals
// the key gets +0x34 cleared and slot +0x10 when the flag byte is set,
// +0x34 set and slot +0x14 otherwise (thiscall, no words). thiscall, two
// stack words, `ret 0x8`.
using Toggle51fa50Fn = void NFS_THISCALL(void* node);

void NFS_THISCALL ShowMatching_51fa50(void* self, int key,
                                      unsigned char show) {
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x154;
    unsigned char* const first = At<unsigned char*>(head, 0x0);
    unsigned char* node = first != nullptr ? first - 4 : nullptr;
    unsigned char* const end = ::nfs::Opaque(head) - 4;
    while (node != end) {
        if (At<int>(node, 0x2c) == key) {
            if (show != 0) {
                At<unsigned char>(node, 0x34) = 0;
                Slot<Toggle51fa50Fn>(node, 0x10)(node);
            } else {
                At<unsigned char>(node, 0x34) = 1;
                Slot<Toggle51fa50Fn>(node, 0x14)(node);
            }
        }
        unsigned char* const next = At<unsigned char*>(node, 0x4);
        node = ::nfs::Opaque(next != nullptr ? next - 4 : nullptr);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051fa50, nfs::frontend::ShowMatching_51fa50);
NFS_DIAGNOSTIC_CODE(0x0051fa50, nfs::frontend::ShowMatching_51fa50);
