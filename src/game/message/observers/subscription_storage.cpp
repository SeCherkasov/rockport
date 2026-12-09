#include "game/message/observers/subscription_storage.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include <cstdint>

namespace nfs::message {
namespace {
Subscription* Advance(Subscription* cursor, int count = 1) {
    return reinterpret_cast<Subscription*>(
        reinterpret_cast<std::uintptr_t>(cursor) +
        static_cast<unsigned>(count) * sizeof(Subscription));
}

void Construct(Subscription* destination, const Subscription* value) {
    if (destination == nullptr) return;
    // Clearing before the forward copy is observable for overlapping input.
    destination->eventId = 0;
    CopyWords(destination, value, 9);
}

void Assign(Subscription* destination, const Subscription* value) {
    CopyWords(destination, value, 8);
    destination->matchAnyKind = value->matchAnyKind;
}
}  // namespace

Subscription* ConstructSubscriptions(Subscription* destination, unsigned count,
                                     const Subscription* value) {
    if (count == 0) return nullptr;
    do {
        Construct(destination, value);
        destination = Advance(destination);
    } while (--count != 0);
    return destination;
}

Subscription* CopySubscriptions(const Subscription* first,
                                const Subscription* last,
                                Subscription* destination) {
    while (first != last) {
        Construct(destination, first);
        ++first;
        destination = Advance(destination);
    }
    return destination;
}

Subscription* AssignSubscriptions(const Subscription* first,
                                  const Subscription* last,
                                  Subscription* destination) {
    while (first != last) {
        Assign(destination, first++);
        ++destination;
    }
    return destination;
}

Subscription* AssignSubscriptionsBackward(const Subscription* first,
                                          const Subscription* last,
                                          Subscription* destinationEnd) {
    while (first != last) Assign(--destinationEnd, --last);
    return destinationEnd;
}

Subscription* FillSubscriptions(Subscription* first, const Subscription* last,
                                const Subscription* value) {
    while (first != last) Assign(first++, value);
    return first;
}
}  // namespace nfs::message

// ABI entries retained only for consumers outside the typed observer module.
namespace nfs::stl {
void* CopyRecordRun_657be0(const void* first, const void* last, void* destination) {
    return message::CopySubscriptions(static_cast<const message::Subscription*>(first),
        static_cast<const message::Subscription*>(last),
        static_cast<message::Subscription*>(destination));
}
}  // namespace nfs::stl

namespace nfs::sweep01 {
void* CopyRecords_657ad0(const void* first, const void* last, void* destination) {
    return message::AssignSubscriptions(static_cast<const message::Subscription*>(first),
        static_cast<const message::Subscription*>(last),
        static_cast<message::Subscription*>(destination));
}
void* CopyRecordsBackward_657b30(const void* first, const void* last, void* end) {
    return message::AssignSubscriptionsBackward(static_cast<const message::Subscription*>(first),
        static_cast<const message::Subscription*>(last),
        static_cast<message::Subscription*>(end));
}
void* FillRecords_65d280(void* first, const void* last, const void* value) {
    return message::FillSubscriptions(static_cast<message::Subscription*>(first),
        static_cast<const message::Subscription*>(last),
        static_cast<const message::Subscription*>(value));
}
}  // namespace nfs::sweep01

NFS_BIND_CODE(0x0065d300, nfs::message::ConstructSubscriptions);
NFS_DIAGNOSTIC_CODE(0x0065d300, nfs::message::ConstructSubscriptions);
NFS_BIND_CODE(0x00657be0, nfs::stl::CopyRecordRun_657be0);
NFS_DIAGNOSTIC_CODE(0x00657be0, nfs::stl::CopyRecordRun_657be0);
NFS_BIND_CODE(0x0065d370, nfs::stl::CopyRecordRun_657be0);
NFS_DIAGNOSTIC_CODE(0x0065d370, nfs::stl::CopyRecordRun_657be0);
NFS_BIND_CODE(0x00657ad0, nfs::sweep01::CopyRecords_657ad0);
NFS_DIAGNOSTIC_CODE(0x00657ad0, nfs::sweep01::CopyRecords_657ad0);
NFS_BIND_CODE(0x00657b30, nfs::sweep01::CopyRecordsBackward_657b30);
NFS_DIAGNOSTIC_CODE(0x00657b30, nfs::sweep01::CopyRecordsBackward_657b30);
NFS_BIND_CODE(0x0065d280, nfs::sweep01::FillRecords_65d280);
NFS_DIAGNOSTIC_CODE(0x0065d280, nfs::sweep01::FillRecords_65d280);

namespace nfs::stl {
void* NFS_STDCALL Ufill_65ee90(void* destination, unsigned count, const void* value) {
    message::ConstructSubscriptions(static_cast<message::Subscription*>(destination),
        count, static_cast<const message::Subscription*>(value));
    return reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(destination) + count * 36u);
}
}  // namespace nfs::stl
NFS_BIND_CODE(0x0065ee90, nfs::stl::Ufill_65ee90);
NFS_DIAGNOSTIC_CODE(0x0065ee90, nfs::stl::Ufill_65ee90);
