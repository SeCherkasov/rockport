#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// PublishPair, zFe.obj.

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using SinkFn = void NFS_THISCALL(void*, void*);

constexpr auto kSink = NFS_DATA_LOCATION(bss_0091DD08);
constexpr auto kSettings = NFS_DATA_LOCATION(bss_0091CA20);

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

template <unsigned First, unsigned Offset, unsigned Mask, unsigned Addend>
void NFS_THISCALL PublishPair(void* self) {
    void* const first = At<void*>(self, 0x2c);
    if (first != nullptr) {
        Publish(first, First);
    }

    void* const settings = *reinterpret_cast<void**>(NFS_LOCATION_ADDRESS(kSettings));
    const unsigned choice = At<unsigned>(*reinterpret_cast<void**>(settings),
                                         Offset);
    void* const second = At<void*>(self, 0x30);
    if (second != nullptr) {
        Publish(second, (choice != 0 ? Mask : 0u) + Addend);
    }
}

// The retired stock VSync row must neither read nor publish its old setting.
void NFS_THISCALL RetiredVSyncDisplay_51bd30(void*) {}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051ba00,
            nfs::frontend::PublishPair<0xbde7dacf, 0x0c, 0xd776e88e, 0xf6bbc9ab>);
NFS_DIAGNOSTIC_CODE(0x0051ba00,
            nfs::frontend::PublishPair<0xbde7dacf, 0x0c, 0xd776e88e, 0xf6bbc9ab>);
NFS_BIND_CODE(0x0051baf0,
            nfs::frontend::PublishPair<0x5f560d76, 0x48, 0xd776e88e, 0xf6bbc9ab>);
NFS_DIAGNOSTIC_CODE(0x0051baf0,
            nfs::frontend::PublishPair<0x5f560d76, 0x48, 0xd776e88e, 0xf6bbc9ab>);
NFS_BIND_CODE(0x0051bca0,
            nfs::frontend::PublishPair<0x70a7555e, 0x4c, 0x20421a02, 0xf6bbd534>);
NFS_DIAGNOSTIC_CODE(0x0051bca0,
            nfs::frontend::PublishPair<0x70a7555e, 0x4c, 0x20421a02, 0xf6bbd534>);
NFS_BIND_CODE(0x0051bd30, nfs::frontend::RetiredVSyncDisplay_51bd30);
NFS_DIAGNOSTIC_CODE(0x0051bd30, nfs::frontend::RetiredVSyncDisplay_51bd30);
NFS_BIND_CODE(0x0051bf10,
            nfs::frontend::PublishPair<0xd41a8b13, 0x60, 0x20421a02, 0xf6bbd534>);
NFS_DIAGNOSTIC_CODE(0x0051bf10,
            nfs::frontend::PublishPair<0xd41a8b13, 0x60, 0x20421a02, 0xf6bbd534>);
NFS_BIND_CODE(0x0051c030,
            nfs::frontend::PublishPair<0x1de776aa, 0x78, 0xd776e88e, 0xf6bbc9ab>);
NFS_DIAGNOSTIC_CODE(0x0051c030,
            nfs::frontend::PublishPair<0x1de776aa, 0x78, 0xd776e88e, 0xf6bbc9ab>);
