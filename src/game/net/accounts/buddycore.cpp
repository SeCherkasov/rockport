#include "game/frontend/language/language_services.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* FieldOfNamed_591e90(const char* name);
}  // namespace nfs::frontend
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
}  // namespace nfs::str



// BuddyCore, unassigned_00.obj.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0078CDE0, 91 bytes (BuddyCore::DisplayVOIPChatEnded). Unless the field
// named by *0x008F32B0 is set (0x00591E90, cdecl, one word) it formats the
// localized string 0x0266BA2C (0x0056BC10) into a 0x80-byte buffer
// (0x00515E20, cdecl, variadic) and shows it in a one-button dialog
// (0x00598970, cdecl, seven words here: 0x00890978 twice, 4, 0x417B2601,
// -1, -1, the text). Cdecl, `ret`.
using Field78cde0Fn = void*(const char* name);
using Format78cde0Fn = int(char* destination, int size,
                           const char* format, ...);
using Show78cde0Fn = void(const void* screen, const void* name, unsigned a,
                          unsigned b, int c, int d, const char* text);

void ShowChatEnded_78cde0() {
    char text[0x80];
    if (::nfs::Named<Field78cde0Fn>(&::nfs::frontend::FieldOfNamed_591e90)(
            Global<const char*>(NFS_AT(data_008F32B0))) != nullptr) {
        return;
    }
    const char* const format =
        ::nfs::frontend::language::LookupText(0x0266ba2cu);
    ::nfs::Named<Format78cde0Fn>(&::nfs::str::FormatIgnoringSize)(text, 0x80, format);
    const void* const empty = reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel));
    ::nfs::CodeAt<Show78cde0Fn>(0x00598970u)(empty, empty, 4u, 0x417b2601u, -1,
                                      -1, text);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078cde0, nfs::net::ShowChatEnded_78cde0);
NFS_DIAGNOSTIC_CODE(0x0078cde0, nfs::net::ShowChatEnded_78cde0);
