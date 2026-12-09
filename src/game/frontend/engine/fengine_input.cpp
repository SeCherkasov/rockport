#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/input/joy_pad.h"
#include "core/fill.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using ConstructPad = void NFS_THISCALL(void*);

struct PadCreation {
    FEngine* engine;
    unsigned char count;
    void* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedPads(void* payload) {
    auto& creation = *static_cast<PadCreation*>(payload);
    if (creation.armed) {
        creation.armed = false;
        ::nfs::memory::runtime::Release(creation.block);
    }
}

void ReplacePads(void* payload) {
    auto& creation = *static_cast<PadCreation*>(payload);
    auto* const fields = static_cast<volatile FEngine*>(creation.engine);
    ::nfs::memory::runtime::Release(fields->field_4);
    if (creation.count != 0) {
        void* pads = memory::runtime::Allocate(creation.count * 0x88u);
        creation.block = pads;
        creation.armed = true;
        if (pads != nullptr) {
            ::nfs::array::ForEachStridedElement(
                pads, 0x88, creation.count,
                CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005b54c0u));
        }
        fields->field_4 = pads;
    }
    // Zero pads retains the freed pointer, matching the existing contract.
    fields->field_d0 = creation.count;
    FillWords(&creation.engine->field_34, 0, 0x13);
    creation.armed = false;
}

struct InputReset {
    FEngine* engine;
    unsigned visitor = NFS_AT(rdata_008A2C68, 0x18);
    volatile bool armed = true;
};

void ReleaseResetVisitor(void* payload) {
    auto& reset = *static_cast<InputReset*>(payload);
    if (reset.armed) {
        reset.armed = false;
        *static_cast<volatile unsigned*>(&reset.visitor) = NFS_AT(rdata_0089B05C, 8);
    }
}

void ResetEngineInput(void* payload) {
    auto& reset = *static_cast<InputReset*>(payload);
    auto* const fields = static_cast<volatile FEngine*>(reset.engine);
    auto* package = fields->activePackages.head;
    while (package != nullptr) {
        if (package->VisitObjects(&reset.visitor) == 0) {
            break;
        }
        package = static_cast<volatile FEPackage*>(package)->next;
    }
    if (fields->field_d0 != 0) {
        unsigned char index = 0;
        do {
            auto* const pad = static_cast<unsigned char*>(fields->field_4) +
                              static_cast<unsigned>(index) * 0x88u;
            reinterpret_cast<FEJoyPad*>(pad)->Reset();
            ++index;
        } while (static_cast<unsigned>(index) < fields->field_d0);
    }
    if (fields->field_1 != 0) {
        fields->field_10 = 0;
        fields->field_c = 0;
        fields->field_8 = 0;
        fields->field_16 = 0;
        fields->field_14 = 0;
        fields->field_20 = 0;
        fields->field_1c = 0;
        fields->field_18 = 0;
        fields->field_24 = 0;
        fields->field_25 = 0;
    }
    reset.armed = false;
}
}  // namespace

void FEngine::SetJoyPadCount(unsigned char count) {
    PadCreation creation{this, count};
    platform::RunWithRuntimeCleanup(ReplacePads, ReleaseFailedPads, &creation);
}

void FEngine::ResetInput() {
    InputReset reset{this};
    platform::RunWithRuntimeCleanup(ResetEngineInput, ReleaseResetVisitor, &reset);
}

void FEngine::SetInputEnabled(unsigned char enabled) {
    auto* const fields = static_cast<volatile FEngine*>(this);
    fields->field_0 = enabled;
    auto* package = fields->activePackages.head;
    while (package != nullptr) {
        auto* const current = static_cast<volatile FEPackage*>(package);
        current->field_14 = fields->field_0;
        package = current->next;
    }
}
}  // namespace nfs::frontend
