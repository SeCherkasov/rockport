#include "game/net/legacy/documentparserprefix.h"
#include "game/thread/system_mutex.h"
#include "game/net/documents/document_parser_slot.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// ReleaseLocked, EA library unit 00.


namespace nfs::sweep04 {

namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x00794790 stood here and is gone: net/telemetry.cpp restored it first, as
// nfs::net::OnceObject_794790. Two NFS_BIND_CODE on one prologue is two jumps
// written over each other, and which one survives is the order the static
// objects happen to be constructed in.

// ---------------------------------------------------------------------------
// Lock-guarded bodies (0x00793170's neighbours: 0x0078FDD0 only -- 0x00793170
// itself dropped, see header comment).
// ---------------------------------------------------------------------------

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078FDD0. If self[0] holds a parser, asks 0x00835B40 for its stack token
// (or uses -1 when there was no parser), closes and disposes it through
// 0x00835CA0 and 0x00835A90, clears the field, and tears the object's lock
// down. The original ends with a tail `jmp` into DeleteLockAt4; that is an
// ordinary call followed by return here, since DeleteLockAt4 is already ours.
void NFS_THISCALL ReleaseLocked_78fdd0(void* self) {
    if (static_cast<::nfs::net::DocumentParserSlot*>(self)->field_00 == nullptr) {
        return;
    }
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(bss_009B4234)));
    auto* const held = static_cast<::nfs::net::DocumentParserSlot*>(self)->field_00;
    int result;
    if (held != nullptr) {
        result = static_cast<int>(::nfs::CodeAt<unsigned(const void*)>(0x00835b40u)(held));
    } else {
        result = -1;
    }
    ::nfs::net::DocumentParserRuntimePrefix::CloseElement(
        static_cast<::nfs::net::DocumentParserSlot*>(self)->field_00, result);
    ::nfs::net::DocumentParserRuntimePrefix::Destroy(
        static_cast<::nfs::net::DocumentParserSlot*>(self)->field_00);
    static_cast<::nfs::net::DocumentParserSlot*>(self)->field_00 = nullptr;
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(bss_009B4234)));
    ::nfs::thread::SystemMutex::Destroy(reinterpret_cast<void*>(NFS_AT(bss_009B4234)));
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x0078fdd0, nfs::sweep04::ReleaseLocked_78fdd0);
NFS_DIAGNOSTIC_CODE(0x0078fdd0, nfs::sweep04::ReleaseLocked_78fdd0);
