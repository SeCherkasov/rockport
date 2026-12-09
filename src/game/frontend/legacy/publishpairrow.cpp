#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/goautosave.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// PublishPairRow, zFe.obj.

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using SinkFn = void NFS_THISCALL(void*, void*);

constexpr auto kSink = NFS_DATA_LOCATION(bss_0091DD08);
constexpr auto kTable = NFS_DATA_LOCATION(bss_0091CF90);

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

// And over a third source: the same table the indexed form reaches, but the
// record is the one the table itself holds at +0x10 rather than one picked by
// an index. Six copies.
template <unsigned First, unsigned Byte, unsigned Mask, unsigned Addend>
void NFS_THISCALL PublishPairRow(void* self) {
    auto* const goauto_save = static_cast<::nfs::frontend::GOAutoSave*>(self);
    void* const first = goauto_save->field_2c;
    if (first != nullptr) {
        Publish(first, First);
    }

    void* const row = At<void*>(*reinterpret_cast<void**>(NFS_LOCATION_ADDRESS(kTable)), 0x10);
    const unsigned char choice = At<unsigned char>(row, Byte);
    void* const second = goauto_save->field_30;
    if (second != nullptr) {
        Publish(second, (choice != 0 ? Mask : 0u) + Addend);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051c180,
            nfs::frontend::PublishPairRow<0x1582adff, 0x3a, 0xd09b4042, 0x70dfe5c2>);
NFS_DIAGNOSTIC_CODE(0x0051c180,
            nfs::frontend::PublishPairRow<0x1582adff, 0x3a, 0xd09b4042, 0x70dfe5c2>);
NFS_BIND_CODE(0x0051c210,
            nfs::frontend::PublishPairRow<0xd1056c88, 0x38, 0xd09b4042, 0x70dfe5c2>);
NFS_DIAGNOSTIC_CODE(0x0051c210,
            nfs::frontend::PublishPairRow<0xd1056c88, 0x38, 0xd09b4042, 0x70dfe5c2>);
NFS_BIND_CODE(0x0051c2a0,
            nfs::frontend::PublishPairRow<0xf26a5cbf, 0x47, 0xd09b4042, 0x70dfe5c2>);
NFS_DIAGNOSTIC_CODE(0x0051c2a0,
            nfs::frontend::PublishPairRow<0xf26a5cbf, 0x47, 0xd09b4042, 0x70dfe5c2>);
NFS_BIND_CODE(0x0051c330,
            nfs::frontend::PublishPairRow<0x85a6ce05, 0x39, 0xd09b4042, 0x70dfe5c2>);
NFS_DIAGNOSTIC_CODE(0x0051c330,
            nfs::frontend::PublishPairRow<0x85a6ce05, 0x39, 0xd09b4042, 0x70dfe5c2>);
NFS_BIND_CODE(0x0051c3c0,
            nfs::frontend::PublishPairRow<0x01e19173, 0x3b, 0xb3999771, 0xfbd74fc5>);
NFS_DIAGNOSTIC_CODE(0x0051c3c0,
            nfs::frontend::PublishPairRow<0x01e19173, 0x3b, 0xb3999771, 0xfbd74fc5>);
