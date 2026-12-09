#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/career_event_result_screen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x0058E490, 107 bytes. Menu screen constructor: the base (0x586290)
// with the argument, clear +0x30, byte +0x34 and +0x3C, the table
// 0x8A0F0C, -1 at +0x38 and the image 0x14564FB9 of the package +0x10
// (0x5251a0) at +0x2C. Answers self. Thiscall, one stack word, `ret 0x4`.
struct CareerEventResultScreen::Initialization {
    CareerEventResultScreen* self;
    volatile bool armed;

    static void Populate(void* payload) {
        auto& state = *static_cast<Initialization*>(payload);
        auto* const obj = static_cast<volatile CareerEventResultScreen*>(state.self);
        At<unsigned>(state.self, 0x30) = 0;
        obj->field_34 = 0;
        obj->field_3c = 0;
        const char* const package = obj->base.packageName;
        obj->base.table = NFS_AT(rdata_008A0EFC, 0x10);
        obj->field_38 = -1;
        obj->field_2c = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(package), 0x14564fb9u, FEObjectKind::Image);
        state.armed = false;
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Initialization*>(payload);
        if (state.armed) {
            state.armed = false;
            state.self->base.Destroy();
        }
    }
};

CareerEventResultScreen* NFS_THISCALL CareerEventResultScreen::Construct(
    CareerEventResultScreen* self, void* argument) {
    using BaseFn = void NFS_THISCALL(void*, void*);
    CodeAt<BaseFn>(0x00586290u)(self, argument);
    // State0 starts only after the base constructor returns (8725B0).
    Initialization state{self, true};
    platform::RunWithRuntimeCleanup(Initialization::Populate, Initialization::Unwind, &state);
    return self;
}

struct CareerEventResultScreen::Creation {
    void* const volatile* setup;
    CareerEventResultScreen* volatile allocation;
    volatile bool armed;
    CareerEventResultScreen* result;

    static void AllocateAndConstruct(void* payload) {
        auto& creation = *static_cast<Creation*>(payload);
        auto* const storage = static_cast<CareerEventResultScreen*>(
            memory::runtime::Allocate(0x40));
        creation.allocation = storage;
        creation.armed = true;
        if (storage != nullptr) {
            void* const setup = *creation.setup;
            creation.result = CareerEventResultScreen::Construct(storage, setup);
        }
        creation.armed = false;
    }

    static void ReleaseUnfinished(void* payload) {
        auto& creation = *static_cast<Creation*>(payload);
        if (creation.armed) {
            creation.armed = false;
            memory::runtime::Release(creation.allocation);
        }
    }
};

CareerEventResultScreen* CareerEventResultScreen::CreateBorrowed(void* const volatile* setup) {
    Creation creation{setup, nullptr, false, nullptr};
    platform::RunWithRuntimeCleanup(
        Creation::AllocateAndConstruct, Creation::ReleaseUnfinished, &creation);
    return creation.result;
}

// Native cdecl1/full pointer; verify the actual incoming S4 address in the build.
CareerEventResultScreen* CareerEventResultScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058e490, nfs::frontend::CareerEventResultScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0058e490, nfs::frontend::CareerEventResultScreen::Construct);

NFS_BIND_CODE(0x00591cd0, nfs::frontend::CareerEventResultScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00591cd0, nfs::frontend::CareerEventResultScreen::Create);
