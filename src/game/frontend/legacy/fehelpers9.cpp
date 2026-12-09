#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"



// AddEntry, Construct, Refill, zFe.obj.

namespace nfs::str {int Format(char* destination, const char* format, ...);
}  // namespace nfs::str

namespace nfs::frontend {
void* NFS_THISCALL PushEntry_5868e0(void* self, void* node);
}  // namespace nfs::frontend

namespace nfs::frontend {void NFS_THISCALL MarkPeer_592710(void* self, void* item);
}  // namespace nfs::frontend

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The original makes no call in either place, so a fill or a copy written as a
// loop -- folded at -O3 into a call to memset/memcpy -- would put one
// against. These are the two string operations the originals actually use.
inline void ZeroWords(void* destination, unsigned words) {
    __asm__ __volatile__("rep stosl"
                         : "+D"(destination), "+c"(words)
                         : "a"(0)
                         : "memory");
}
using OperatorNewFn = void*(unsigned size);

// The five-byte relays 0x00652AD0 and 0x00652B00 are ours and are written so
// that GCC emits a bare jump; naming them would hand the argument over in ecx.
// Their far ends are called instead, which is exactly what the relay does.
inline void* New(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x0054E490 -- build one list row for `entry` and append it to the list at
// +0x2C. The row is 0x1C bytes with vtable 0x0089E3A4 and an empty circular
// list at +0x0C (both links point at the node itself); +0x14 is the visible
// flag and +0x18 keeps the entry the row was made from. Two columns are
// appended: the text at entry+8 and the decimal of the dword at entry+0x20.
// The 12-byte text buffer is zeroed whole by the original -- 1+4+4+2+1 bytes
// of stores covering exactly [esp+0x10]..[esp+0x1B].
// ---------------------------------------------------------------------
void NFS_THISCALL AddEntry_54e490(void* self, void* entry) {
    using AppendFn = void NFS_THISCALL(void* self, const void* text,
                                       int flag);  // ret 8

    void* row = New(0x1c);
    if (row != nullptr) {
        void** links = reinterpret_cast<void**>(Bytes(row, 0x0c));
        links[0] = links;
        links[1] = links;
        At<unsigned char>(row, 0x14) = 1;
        At<unsigned>(row, 0x00) = NFS_AT(rdata_0089E398, 0xc);  // vtable
    }

    At<void*>(row, 0x18) = entry;
    ::nfs::CodeAt<AppendFn>(0x0051dcf0u)(row, Bytes(entry, 8), 0);

    char text[12];
    ZeroWords(text, 3);
    ::nfs::str::Format(text, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
                       At<unsigned>(entry, 0x20));  // "%d"
    ::nfs::CodeAt<AppendFn>(0x0051dcf0u)(row, text, 0);

    void* list = Bytes(self, 0x2c);
    ::nfs::frontend::PushEntry_5868e0(list, row);
    ::nfs::frontend::MarkPeer_592710(list, row);
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x0054e490, nfs::sweep48::AddEntry_54e490);
NFS_DIAGNOSTIC_CODE(0x0054e490, nfs::sweep48::AddEntry_54e490);
