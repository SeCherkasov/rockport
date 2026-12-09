#include "game/frontend/screens/owned_dialog_session.h"
#include "game/string/string.h"
#include <cstdarg>
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL feDialogConfig_feDialogConfig(void* self);;
using feDialogConfig_feDialogConfigFn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

}  // namespace nfs::frontend



// PostFormattedRecord, PostLocalisedRecord, zFe2.obj.

namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
}  // namespace nfs::str

namespace nfs::frontend {

unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// --- 0x00598AE0 ------------------------------------------------------------

// 0x0056C5E0 -- thiscall, no stack arguments, `ret`.
using OpenRecordFn = void* NFS_THISCALL (void* record);

// 0x004643D0 bVSPrintf -- cdecl, three arguments, `ret`.
using VFormatFn = int(char* out, const char* format, void* arguments);

// 0x005983C0 -- cdecl, one argument, `ret`.
// The dispatcher answers with the word at 0x008F5360, and the answer travels
// out through both bodies below: three callers of 0x00598C00 keep it.
using SubmitRecordFn = void*(void* record);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00598AE0 -- format one record and hand it to the sink.
//
// cdecl, twelve stack arguments, `ret`. The record is five hundred and
// seventy-six bytes of the caller's own stack -- the block the original opens
// with `sub esp,0x240` -- opened by 0x0056C5E0, filled in, and passed on by
// address; nothing survives the call.
//
// The text goes at the front of it, straight from bVSPrintf, and the rest of
// the arguments land in a band of fields from +0x200 upward. Which argument
// goes where is not in the order they arrive, because MSVC interleaved the
// loads with the stores; the mapping read off the disassembler is
//
//     +0x200 <- third      +0x204 <- fourth    +0x208 <- sixth
//     +0x20C <- fifth      +0x210 <- seventh   +0x21C <- eighth
//     +0x220 <- tenth      +0x224 <- first     +0x228 <- second
//     +0x22C <- 2          +0x230 <- ninth, one byte of it
//
// and the three fields at the end are stored after the record's address has
// already been pushed, which moves esp under them and is the easiest place in
// the function to misread. The ninth argument is read as a byte and only a
// byte lands.
// Kept out of line on purpose. The original at 0x00598C00 reaches this body
// through a `call`, and at -O3 GCC is happy to fold the whole of it into
// that caller -- which answers the same and calls five different addresses
// on the way. That difference is exactly what `make calls` counts.
__attribute__((noinline))
void* PostFormattedRecord_598ae0(void* first, void* second, void* third,
                                 void* fourth, void* fifth, void* sixth,
                                 void* seventh, void* eighth,
                                 unsigned char ninth, void* tenth,
                                 const char* format, void* arguments) {
    alignas(16) unsigned char record[0x240];

    ::nfs::Named<::nfs::frontend::feDialogConfig_feDialogConfigFn>(&::nfs::frontend::feDialogConfig_feDialogConfig)(record);
    ::nfs::Named<VFormatFn>(&::nfs::str::VSPrintf)(reinterpret_cast<char*>(record),
                                         format, arguments);

    At<void*>(record, 0x200) = third;
    At<void*>(record, 0x204) = fourth;
    At<void*>(record, 0x208) = sixth;
    At<void*>(record, 0x20c) = fifth;
    At<void*>(record, 0x210) = seventh;
    At<void*>(record, 0x21c) = eighth;
    At<void*>(record, 0x220) = tenth;
    At<void*>(record, 0x224) = first;
    At<void*>(record, 0x228) = second;
    At<int>(record, 0x22c) = 2;
    At<unsigned char>(record, 0x230) = ninth;

    return ::nfs::frontend::OwnedDialogSession::ShowAs<SubmitRecordFn>(record);
}

// ---------------------------------------------------------------------------
// 0x00598C00. The same record, but with the text taken from the localisation
// table instead of being handed in. Twenty-five callers reach it, and every
// one of them passes a name hash where the body above wants a format string.
//
// The lookup is the pair the game uses everywhere: ask the table for the hash,
// and when it answers nothing ask it again for 0x9BB9CCC3, the placeholder
// string. `nfs::frontend::FindOrFallback` (0x0056BC10) is that pair written
// once, but the original does not call it -- MSVC inlined the two lookups
// here, and calling it would be a helper the original does not have.
//
// The copy into a 0x200-byte frame buffer is what makes the text a format
// string with a lifetime: the table's own storage is not stable across the
// formatting below. Nothing checks the second lookup, and nothing here does
// either.
//
// The variable part starts one word past the hash, which is exactly what
// `va_start` gives on i386, and it goes through untouched: this body neither
// reads nor counts it.
void* PostLocalisedRecord_598c00(void* first, void* second, void* third,
                                 void* fourth, void* fifth, void* sixth,
                                 void* seventh, void* eighth, void* tenth,
                                 unsigned hash, ...) {
    char text[0x200];

    unsigned found = ::nfs::frontend::FindByHash(0, hash);
    if (found == 0) {
        found = ::nfs::frontend::FindByHash(0, 0x9bb9ccc3u);
    }
    ::nfs::str::CopyN(text, reinterpret_cast<const char*>(found), 0x200);

    va_list arguments;
    va_start(arguments, hash);
    void* const answer =
        PostFormattedRecord_598ae0(first, second, third, fourth, fifth, sixth,
                                   seventh, eighth, 1, tenth, text, arguments);
    va_end(arguments);
    return answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00598ae0, nfs::frontend::PostFormattedRecord_598ae0);
NFS_DIAGNOSTIC_CODE(0x00598ae0, nfs::frontend::PostFormattedRecord_598ae0);
NFS_BIND_CODE(0x00598c00, nfs::frontend::PostLocalisedRecord_598c00);
NFS_DIAGNOSTIC_CODE(0x00598c00, nfs::frontend::PostLocalisedRecord_598c00);
