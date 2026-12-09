#include "game/audio/vehicle/tuner_car.h"

#include <bit>

#include "core/original.h"
#include "core/opaque.h"
#include "game/memory/heap/general_heap.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
using RawWord __attribute__((may_alias)) = unsigned;
using RawHalfword __attribute__((may_alias)) = short;
using PlainFn = void NFS_THISCALL(void* self);
using ResetFn = int NFS_THISCALL(void* self);
using AnswerFn = void* NFS_THISCALL(void* self);

unsigned ReadWord(const void* address) {
    return *static_cast<const volatile RawWord*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    auto* const table = reinterpret_cast<unsigned char*>(ReadWord(object));
    return reinterpret_cast<Fn*>(ReadWord(table + offset));
}

void* AllocateTuner(unsigned tag) {
    using memory::GeneralHeap;
    const unsigned pool = ReadWord(reinterpret_cast<void*>(NFS_AT_INT(data_008EE558)));
    if (std::bit_cast<int>(GeneralHeap::LargestFreeBlock(pool)) >= 0x140) {
        const unsigned freshPool =
            ReadWord(reinterpret_cast<void*>(NFS_AT_INT(data_008EE558)));
        return GeneralHeap::Allocate(0x140, (freshPool & 0xfu) + tag);
    }
    const unsigned freshPool =
        ReadWord(reinterpret_cast<void*>(NFS_AT_INT(data_008EE558)));
    GeneralHeap::DumpPool(std::bit_cast<int>(freshPool), 0, 0x7fffffff);
    return GeneralHeap::Allocate(0x140, tag);
}

struct Creation {
    TunerCar* car;
    volatile bool armed;
};

void InitializeAllocation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    auto* const car = creation.car;
    car->base.Initialize();
    auto* const stores = static_cast<volatile TunerCar*>(car);
    // Native 4b9f57..4b9f76 inlines a different order than 4afb90.
    stores->base.vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_00896A60));
    stores->unk_139 = 1;
    stores->unk_128 = 0;
    stores->unk_130 = 0;
    stores->unk_134 = 0;
    stores->unk_138 = 0;
    creation.armed = false;
}

void ReleaseFailedAllocation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.armed) {
        creation.armed = false;
        // Both native actions 86b830/86b843 call 4b8770. It reads only the
        // block, tests null, and calls HeapFree; neither extra word is read.
        if (creation.car != nullptr) {
            memory::GeneralHeap::Free(creation.car);
        }
    }
}
}  // namespace

TunerCar* TunerCar::Initialize() {
    base.Initialize();
    auto* const stores = static_cast<volatile TunerCar*>(this);
    stores->unk_128 = 0;
    stores->unk_130 = 0;
    stores->unk_134 = 0;
    stores->unk_138 = 0;
    stores->base.vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_00896A60));
    stores->unk_139 = 1;
    return this;
}

void TunerCar::Destroy() {
    static_cast<volatile TunerCar*>(this)->base.vtable =
        reinterpret_cast<void*>(NFS_AT_INT(rdata_00896A60));
    base.Destroy();
}

TunerCar* TunerCar::Delete(TunerCar* sound, const volatile unsigned char& flags) {
    sound->Destroy();
    if ((flags & 1u) != 0 && Opaque(sound) != nullptr) {
        memory::GeneralHeap::Free(sound);
    }
    return sound;
}

TunerCar* TunerCar::Create(int variant) {
    auto* const car = static_cast<TunerCar*>(AllocateTuner(variant == 0 ? 0x1000u : 0x1040u));
    if (car == nullptr) {
        return nullptr;
    }
    Creation creation{car, true};
    platform::RunWithRuntimeCleanup(InitializeAllocation, ReleaseFailedAllocation, &creation);
    return car;
}

int TunerCar::HandleMessage(unsigned message, unsigned value, unsigned extra) {
    if (message == 1) {
        return 0;
    }
    auto* const stores = static_cast<volatile TunerCar*>(this);
    if (message == 5) {
        stores->unk_128 = 1;
        stores->unk_12c = value >> 8;
    } else if (message == 6) {
        stores->unk_134 = value;
        stores->unk_130 = 1;
    }
    return EaxCar::HandleMessage(std::bit_cast<int>(message), value, extra);
}

void TunerCar::Update(unsigned stepWord) {
    base.Update(reinterpret_cast<void*>(stepWord));
    auto* const stores = static_cast<volatile TunerCar*>(this);
    if (stores->base.record == nullptr) {
        return;
    }
    if (stores->unk_139 != 0) {
        stores->unk_139 = 0;
    }
    Slot<PlainFn>(this, 0x48)(this);
    Slot<ResetFn>(this, 0x4c)(this);
}

void TunerCar::ReadAnchoredPair() {
    const unsigned anchor = NFS_AT_INT(bss_00919650, 0x44);
    const unsigned stored = ReadWord(reinterpret_cast<void*>(anchor));
    auto* const stores = static_cast<volatile TunerCar*>(this);
    if (stored == anchor || stored == 0 || stored - 4u == 0) {
        stores->base.unk_c8 = 0;
        return;
    }
    auto* const node = reinterpret_cast<unsigned char*>(stored - 4u);
    void* const answer = Slot<AnswerFn>(node, 0x10)(node);
    stores->base.unk_c8 = ReadWord(node + 0x0c) == 1 ? 1 : 0;
    if (answer == nullptr) {
        stores->base.unk_c4 = 7;
        return;
    }
    const int value = *reinterpret_cast<const volatile RawHalfword*>(
        static_cast<unsigned char*>(answer) + 0xc8);
    stores->base.unk_c4 = std::bit_cast<unsigned>(value);
}

int TunerCar::ResetUnkCC() {
    static_cast<volatile TunerCar*>(this)->base.unk_cc = 0;
    return 0;
}

}  // namespace nfs::audio
