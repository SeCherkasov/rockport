#pragma once

#include <cstddef>
#include "core/original_data/shared/objects.h"
#include "game/init/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/field.h"
#include "core/original.h"

namespace nfs::message {

// Borrowed queued-event storage: table at +0, queue charge at +4, opaque
// payload words at +8/+C. The charge is not the allocation's physical extent.
enum class QueuedEventHeader : unsigned {
    AutoSave = 0x008a6820u,
    BecomeAiCar = 0x008a685cu,
    BecomePlayerCar = 0x008a6874u,
    CommitAudioAssets = 0x008a6988u,
    CommitRenderAssets = 0x008a69a4u,
    GPSFinished = 0x008a6cc4u,
    GPSLost = 0x008a6cdcu,
    RaceSheetOff = 0x008a7250u,
    ReloadHud = 0x008a72dcu,
    ResetProps = 0x008a7364u,
    WorldMapOff = 0x008a7718u,
};

struct EventRecordStorage {
    using HeaderInitializer = void* NFS_THISCALL(void* storage);

    template <QueuedEventHeader Header>
    __attribute__((noipa))
    static void* NFS_THISCALL InitializeHeader(void* storage) {
        auto* const words = static_cast<HeaderWords*>(storage);
        words->queueCharge = 0x10u;
        words->table = []() -> unsigned {
            if constexpr (Header == QueuedEventHeader::AutoSave) {
                return NFS_AT(rdata_008A6810, 0x10);
            } else if constexpr (Header == QueuedEventHeader::CommitAudioAssets) {
                return NFS_AT(rdata_008A697C, 0xc);
            } else if constexpr (Header == QueuedEventHeader::ResetProps) {
                return NFS_AT(rdata_008A7354, 0x10);
            } else if constexpr (Header == QueuedEventHeader::CommitRenderAssets) {
                return NFS_AT(rdata_008A6990, 0x14);
            } else if constexpr (Header == QueuedEventHeader::BecomeAiCar) {
                return NFS_AT(rdata_008A684C, 0x10);
            } else if constexpr (Header == QueuedEventHeader::BecomePlayerCar) {
                return NFS_AT(rdata_008A6864, 0x10);
            } else if constexpr (Header == QueuedEventHeader::GPSFinished) {
                return NFS_AT(rdata_008A6CB4, 0x10);
            } else if constexpr (Header == QueuedEventHeader::GPSLost) {
                return NFS_AT(rdata_008A6CCC, 0x10);
            } else if constexpr (Header == QueuedEventHeader::RaceSheetOff) {
                return NFS_AT(rdata_008A7244, 0xc);
            } else if constexpr (Header == QueuedEventHeader::ReloadHud) {
                return NFS_AT(rdata_008A72D0, 0xc);
            } else {
                static_assert(Header == QueuedEventHeader::WorldMapOff);
                return NFS_AT(rdata_008A770C, 0xc);
            }
        }();
        return storage;
    }

    static void* InitializeOne(void* storage, unsigned table, const void* value) {
        // Capture the native payload before publishing any destination word.
        asm volatile("" : "+r"(value) : : "memory");
        StoreWord(storage, 4, 0x10u);
        StoreWord(storage, 0, table);
        StoreWord(storage, 8, value);
        return storage;
    }

    static void* InitializeTwo(void* storage, unsigned table,
                               const void* first, const void* second) {
        // Both incoming words must be held before the first destination store.
        asm volatile("" : "+r"(first), "+r"(second) : : "memory");
        StoreWord(storage, 4, 0x10u);
        StoreWord(storage, 0, table);
        StoreWord(storage, 8, first);
        StoreWord(storage, 0xc, second);
        return storage;
    }
private:
    struct __attribute__((may_alias)) HeaderWords {
        volatile unsigned table;
        volatile unsigned queueCharge;
    };
    static_assert(offsetof(HeaderWords, table) == 0);
    static_assert(offsetof(HeaderWords, queueCharge) == 4);
};

}  // namespace nfs::message
