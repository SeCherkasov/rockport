#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/vehicle_sound_state.h"

#include <bit>
#include "core/original.h"
#include "game/attrib/database/database.h"
#include "game/attrib/instances/default_value.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
using attrib::CollectionHandle;
using CountEntries = unsigned NFS_THISCALL(CollectionHandle*);
using Notify = void NFS_THISCALL(void*);
using RawWord = unsigned __attribute__((may_alias));
using HandlePointer __attribute__((may_alias)) = CollectionHandle*;

template <class T>
T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(static_cast<const unsigned char*>(base) + offset);
}

CollectionHandle& OwnerHandle(EaxCar& car) {
    return static_cast<const volatile EaxCar&>(car).record->owner;
}

void* ValueOrDefault(CollectionHandle& handle, unsigned key, int index, unsigned width) {
    void* value = handle.ValuePointer(key, index);
    if (value == nullptr) {
        value = attrib::DefaultValuePtr(width);
    }
    return value;
}

// The count provider retains its key-specific cursor and native EH scope.
// Each query reloads record: value/default/count callbacks may replace it.
template <unsigned CountAddress>
int PickEntryByBudget(EaxCar& car, unsigned key, int budget) {
    int chosen = 0;
    unsigned index = 0;
    int count = std::bit_cast<int>(CodeAt<CountEntries>(CountAddress)(&OwnerHandle(car)));
    while (std::bit_cast<int>(index) < count) {
        void* const entry = ValueOrDefault(OwnerHandle(car), key,
                                          std::bit_cast<int>(index), 0x10);
        if (static_cast<int>(Read<unsigned char>(entry, 0x0c)) > budget) {
            break;
        }
        chosen = std::bit_cast<int>(index);
        ++index;
        count = std::bit_cast<int>(CodeAt<CountEntries>(CountAddress)(&OwnerHandle(car)));
    }
    return chosen;
}

void BindReference(CollectionHandle& handle, void* source) {
    auto* const reference = static_cast<attrib::CollectionRef*>(source);
    handle.SetCollection(reference->ResolveOrDefault());
}

HandlePointer volatile& CachedFirst() {
    return *reinterpret_cast<HandlePointer volatile*>(NFS_AT_INT(bss_009142A0));
}
HandlePointer volatile& CachedSecond() {
    return *reinterpret_cast<HandlePointer volatile*>(NFS_AT_INT(bss_009142A4));
}

void NotifySlot(void* object, unsigned offset) {
    auto* const table = *static_cast<unsigned char**>(object);
    (*reinterpret_cast<Notify**>(table + offset))(object);
}
}  // namespace

void EaxCar::Attach(VehicleSoundState* source) {
    void* const head = static_cast<const volatile EaxCar*>(this)->controls;
    static_cast<volatile EaxCar*>(this)->record = source;
    unsigned selectedKind = 0;
    for (void* link = head; link != nullptr; link = Read<void*>(link, 4)) {
        if ((Read<unsigned>(link, 0x20) & 0x7f0u) == 0x20u) {
            selectedKind = 2;
            break;
        }
    }
    if (selectedKind == 0) {
        for (void* link = head; link != nullptr; link = Read<void*>(link, 4)) {
            if ((Read<unsigned>(link, 0x20) & 0x7f0u) == 0x10u) {
                selectedKind = 1;
                break;
            }
        }
    }
    static_cast<volatile EaxCar*>(this)->controlKind = selectedKind;
    const unsigned collectionKey = source->audio.Key();
    engineAudio.SetCollection(attrib::Database::FindCollectionOrDefault(0x50eab0e6u, collectionKey));
    if (engineAudio.collection != nullptr) {
        BindReference(engineReference, reinterpret_cast<void*>(engineAudio.base + 0x30u));
    }

    // 4e5074 captures the owner base; 4e509e reloads record after the scalar read.
    const void* const firstOwner = reinterpret_cast<void*>(OwnerHandle(*this).base);
    const void* const firstValue = ValueOrDefault(OwnerHandle(*this), 0x170d5554u, 0, 4);
    const unsigned firstScalar = Read<RawWord>(firstValue, 0);
    const unsigned firstOwnerValue = Read<RawWord>(firstOwner, 0x2c);
    const int firstBudget = std::bit_cast<int>(firstScalar - firstOwnerValue + 4u);
    const int firstIndex = PickEntryByBudget<0x004d22b0u>(*this, 0x8ae8bee0u, firstBudget);
    BindReference(sampleSelection,
                  ValueOrDefault(OwnerHandle(*this), 0x8ae8bee0u, firstIndex, 0x10));
    if (CachedFirst() == nullptr) {
        CachedFirst() = &sampleSelection;
    }

    CollectionHandle* const cached = CachedSecond();
    if (cached != nullptr) {
        const unsigned turboKey = cached->Key();
        turboAudio.SetCollection(attrib::Database::FindCollectionOrDefault(0x55624a85u, turboKey));
    } else {
        const void* const secondOwner = reinterpret_cast<void*>(OwnerHandle(*this).base);
        const void* const secondValue = ValueOrDefault(OwnerHandle(*this), 0x7f440672u, 0, 4);
        // The second arm reads owner+44 before the scalar payload (4e5175/78).
        const unsigned secondOwnerValue = Read<RawWord>(secondOwner, 0x44);
        const unsigned secondScalar = Read<RawWord>(secondValue, 0);
        const int secondBudget = std::bit_cast<int>(secondScalar - secondOwnerValue + 4u);
        const int secondIndex = PickEntryByBudget<0x004d2370u>(*this, 0x0e9bfb66u, secondBudget);
        BindReference(turboAudio,
                      ValueOrDefault(OwnerHandle(*this), 0x0e9bfb66u, secondIndex, 0x10));
        if (CachedSecond() == nullptr) {
            CachedSecond() = &turboAudio;
        }
    }

    void* link = static_cast<const volatile EaxCar*>(this)->links;
    static_cast<volatile EaxCar*>(this)->activeRecord = source;
    static_cast<volatile EaxCar*>(this)->attached = 1;
    for (; link != nullptr; link = Read<void*>(link, 4)) {
        NotifySlot(link, 0x1c);
    }
    NotifySlot(this, 0x10);
}
}  // namespace nfs::audio
