#include "game/message/events/arena_storage.h"
#include "game/lua/state/value_stack.h"
#include "game/message/events/event_scratch.h"
#include "core/original_data/location.h"
#include "game/message/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// RecordWholeValueAndGlobal, zMain.obj.

namespace nfs::shape36 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The head every recorder of the family shares. The cursor is advanced
// whatever it held, so the arithmetic is done on the integer rather than on
// the pointer: a null cursor plus a size is a value the original computes and
// stores, and pointer arithmetic from null is not something to hand the
// optimiser.
void* Reserve(unsigned size) {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + size;
    return reinterpret_cast<void*>(cursor);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0062C070 and its three copies.
// ---------------------------------------------------------------------------

template <auto Vtable>
int RecordWholeValueAndGlobal(void* message) {
    if (::nfs::lua::ValueStack::Count(
            static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = Reserve(0x10);
    if (entry == nullptr) {
        return 0;
    }
    const unsigned marker = EventScratch::Word(EventScratch::Slot::SourceKey);
    const long long whole =
        static_cast<long long>(static_cast<::nfs::lua::ValueStack*>(message)->Number(1));
    At<unsigned>(entry, 0xc) = marker;
    At<unsigned>(entry, 0x8) = static_cast<unsigned>(whole);
    At<unsigned>(entry, 0x4) = 0x10u;
    At<unsigned>(entry, 0x0) = Vtable.Address();
    return 0;
}

}  // namespace nfs::shape36

NFS_BIND_CODE(0x0062c070, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A6AC8, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x0062c070, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A6AC8, 0x18)>);
NFS_BIND_CODE(0x0062c1c0, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A6B00, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062c1c0, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A6B00, 0x10)>);
NFS_BIND_CODE(0x0062ce10, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A6C90, 0x1c)>);
NFS_DIAGNOSTIC_CODE(0x0062ce10, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A6C90, 0x1c)>);
NFS_BIND_CODE(0x0062e960, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A7030, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x0062e960, nfs::shape36::RecordWholeValueAndGlobal<NFS_COPY_LOCATION(rdata_008A7030, 0xc)>);
