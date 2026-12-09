#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/text/fewidestring.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL LiftFileToFront_585820(void* self, const char* path);
}  // namespace nfs::frontend



// SetAlertLine, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00599050, 170 bytes. Sets a line of the alert dialog: with the dialog
// shown ([0x8f5360]) and its package data found by name [0x8f5350]
// (0x585820 on [0x91d21c]) with an object +0x1C, the string whose hash is
// picked by the first argument from 0xF9363F30, 0xFB8B67D1, 0xFDE09072 is
// looked up in [object+0x10] (0x5251e0). When found it takes the second
// argument -- through 0x5bcc10 when the third is set, else as the text of
// +0x64 (0x57e8c0) with bit 0x400000 set in +0x1C -- and 1 is answered;
// otherwise 0. The index is not range checked, as in the original.
// Cdecl, three stack words, bare ret.
bool SetAlertLine_599050(int index, unsigned value, unsigned char direct) {
    using DataFn = void* NFS_THISCALL(void*, const char*);
    const auto& dialog = OwnedDialogSession::Published();
    if (dialog.ownerToken == 0) {
        return false;
    }
    void* const data = ::nfs::Named<DataFn>(&::nfs::frontend::LiftFileToFront_585820)(
        NFS_OBJ(bss_0091D21C), dialog.packageName);
    if (data == nullptr) {
        return false;
    }
    void* const object = At<void*>(data, 0x1c);
    if (object == nullptr) {
        return false;
    }
    unsigned hashes[3];
    hashes[0] = 0xf9363f30u;
    hashes[1] = 0xfb8b67d1u;
    hashes[2] = 0xfde09072u;
    void* const line = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(object, 0x10)), hashes[index], FEObjectKind::Text);
    if (line == nullptr) {
        return false;
    }
    if (direct != 0) {
        static_cast<FEString*>(line)->SetConvertedText(
            reinterpret_cast<const char*>(value));
        return true;
    }
    reinterpret_cast<FEWideString*>(static_cast<unsigned char*>(line) + 0x64)
        ->AssignNarrow(reinterpret_cast<const char*>(value));
    At<unsigned>(line, 0x1c) |= 0x400000u;
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00599050, nfs::frontend::SetAlertLine_599050);
NFS_DIAGNOSTIC_CODE(0x00599050, nfs::frontend::SetAlertLine_599050);
