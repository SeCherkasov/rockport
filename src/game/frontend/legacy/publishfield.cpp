#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// PublishField, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using SinkFn = void NFS_THISCALL(void*, void*);

constexpr auto kSink = NFS_DATA_LOCATION(bss_0091DD08);

constexpr unsigned kChanged = 0x400000u;
constexpr unsigned kPending = 0x2u;

// The field is marked before the value goes in, and marked again after the
// sink has seen it. Both writes are the original's, in the original's order.
void Publish(void* field, unsigned value) {
    At<unsigned>(field, 0x1c) |= kChanged;
    At<unsigned>(field, 0x60) = value;

    void* const sink = *reinterpret_cast<void**>(NFS_LOCATION_ADDRESS(kSink));
    if (sink != nullptr) {
        void* const* const vtable = *reinterpret_cast<void* const* const*>(sink);
        reinterpret_cast<SinkFn*>(vtable[0])(sink, field);
    }
    At<unsigned>(field, 0x1c) =
        (At<unsigned>(field, 0x1c) & ~kPending) | kChanged;
}

}  // namespace


// 0x00515C00. Publish() standing on its own, as a free function taking the
// field and the value: the same three steps in the same order, and the same
// trailing correction of the flag word. Every one of this file's templates
// inlines this body twice; the game keeps the shared copy here as well, and
// its callers reach it by address.
//
// It is written through Publish() rather than transcribed a second time --
// there is one shape here, not two -- and at -O3 that call is folded away, so
// what the module runs is the same run of instructions the templates run.
//
// The refusal on a null field is the original's own, and it is not decoration:
// `test esi,esi; je 0x515c39` at 0x00515C05 sends a null argument straight to
// the epilogue, doing nothing. The templates above test their two fields before
// they call, because the original inlines the same test there; this body is the
// copy that callers reach by address, and it has to carry the test itself.
// 0x007A93E0 is one such caller: it loads the field with `mov ecx,[esi+0x64]`
// at 0x007A946F and pushes it without looking, so an object whose slot has
// never been filled arrives here as a null.
void PublishField_515c00(void* field, unsigned value) {
    if (field == nullptr) {
        return;
    }
    Publish(field, value);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515c00, nfs::frontend::PublishField_515c00);
NFS_DIAGNOSTIC_CODE(0x00515c00, nfs::frontend::PublishField_515c00);
