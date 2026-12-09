#include "game/sim/interface_list_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::shape35 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x005D51F0 -- the search over a sorted run of eight-byte pairs: the first
// pair, one past the last, and the key. Answers the pair or null. Cdecl, and
// it reads nothing but the stack.
using FindPairFn = void*(void* first, void* last, void* key);

// One slot of the found object's vtable, called with the object in ecx and
// nothing on the stack.
using NotifyFn = void NFS_THISCALL(void* self);

// The base class's vtable, stamped in on the way out of all three
// destructors.
constexpr auto kBaseVtable = NFS_DATA_LOCATION(rdata_008A66F8);
constexpr unsigned kFirstVtableAt = 0x0u;

// Where the destructors keep the key, and where a found pair keeps its object.
constexpr unsigned kKeyAt = 0x8u;
constexpr unsigned kPairValueAt = 0x4u;

// One pair of the table is eight bytes: the key and the object.
constexpr unsigned kPairSize = 0x8u;

}  // namespace

// Stamp this class's vtable in, tell whoever the key is registered with, and
// leave the base class's vtable behind.
template <auto OwnVtable, auto CountGlobal, auto FirstGlobal, unsigned Slot>
void NFS_THISCALL DetachRegistered(void* self) {
    At<unsigned>(self, kFirstVtableAt) = OwnVtable.Address();

    void* const key = At<void*>(self, kKeyAt);
    if (key != nullptr) {
        // The count is read before the first pair, the way the original reads
        // them, and the end of the run is the one past the last pair.
        const unsigned count = *reinterpret_cast<const unsigned*>(CountGlobal.Address());
        unsigned char* const first =
            *reinterpret_cast<unsigned char* const*>(FirstGlobal.Address());
        void* const pair = ::nfs::CodeAt<FindPairFn>(0x005d51f0u)(
            first, first + count * kPairSize, key);
        if (pair != nullptr) {
            void* const target = At<void*>(pair, kPairValueAt);
            if (target != nullptr) {
                unsigned char* const vtable =
                    *static_cast<unsigned char**>(target);
                NotifyFn* const notify =
                    *reinterpret_cast<NotifyFn* const*>(vtable + Slot);
                notify(target);
            }
        }
    }

    At<unsigned>(self, kFirstVtableAt) = NFS_LOCATION_ADDRESS(kBaseVtable);
}

}  // namespace nfs::shape35

NFS_BIND_CODE(0x00638a50,
            nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6CF0, 0x14), NFS_COPY_LOCATION(carModelIdRegistry, 0xc),
                                           NFS_COPY_LOCATION(carModelIdRegistry, 0x4), 0x28u>);
NFS_DIAGNOSTIC_CODE(0x00638a50,
            nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6CF0, 0x14), NFS_COPY_LOCATION(carModelIdRegistry, 0xc),
                                           NFS_COPY_LOCATION(carModelIdRegistry, 0x4), 0x28u>);
NFS_BIND_CODE(0x00638d20,
            nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6DAC, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0xc),
                                           NFS_COPY_LOCATION(bss_0092FEB0, 0x4), 0x8u>);
NFS_DIAGNOSTIC_CODE(0x00638d20,
            nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6DAC, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0xc),
                                           NFS_COPY_LOCATION(bss_0092FEB0, 0x4), 0x8u>);
NFS_BIND_CODE(0x0063ba70,
            nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A75F0, 0x14), NFS_COPY_LOCATION(carModelIdRegistry, 0xc),
                                           NFS_COPY_LOCATION(carModelIdRegistry, 0x4), 0x7cu>);
NFS_DIAGNOSTIC_CODE(0x0063ba70,
            nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A75F0, 0x14), NFS_COPY_LOCATION(carModelIdRegistry, 0xc),
                                           NFS_COPY_LOCATION(carModelIdRegistry, 0x4), 0x7cu>);
