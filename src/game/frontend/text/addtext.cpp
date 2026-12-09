#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
}  // namespace nfs::str



// AddText, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0051DCF0, 137 bytes. Appends a 0x90-byte text entry (operator new
// relay 0x00652AD0, cdecl): vtable 0x0089C2A4, the text formatted into
// +0xC with room 0x80 (0x00515E20, cdecl, three words), +0x8C cleared.
// Its link at +0x4 (null when the allocation failed) goes last into the
// ring headed at +0xC of self, in the original's store order. The second
// stack word is not read. FuncInfo 0x008D08B4, no try blocks. Thiscall,
// `ret 0x8`, eax = the link.
using Add51dcf0FormatFn = int(char* destination, int size,
                              const char* format, ...);

void* NFS_THISCALL AddText_51dcf0(void* self, const char* text,
                                  unsigned /*unused*/) {
    unsigned char* link;
    unsigned char* const entry =
        static_cast<unsigned char*>(memory::runtime::Allocate(0x90u));
    if (entry != nullptr) {
        At<unsigned>(entry, 0x0) = NFS_AT(rdata_0089C294, 0x10);
        ::nfs::Named<Add51dcf0FormatFn>(&::nfs::str::FormatIgnoringSize)(
            reinterpret_cast<char*>(entry + 0xc), 0x80, text);
        At<unsigned>(entry, 0x8c) = 0;
        link = entry + 0x4;
    } else {
        link = nullptr;
    }
    unsigned char* const head = static_cast<unsigned char*>(self) + 0xc;
    unsigned char* const last = At<unsigned char*>(self, 0x10);
    At<unsigned char*>(last, 0x0) = link;
    At<unsigned char*>(head, 0x4) = link;
    At<unsigned char*>(link, 0x0) = head;
    At<unsigned char*>(link, 0x4) = last;
    return link;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051dcf0, nfs::frontend::AddText_51dcf0);
NFS_DIAGNOSTIC_CODE(0x0051dcf0, nfs::frontend::AddText_51dcf0);
