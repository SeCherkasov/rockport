#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customizepaint.h"

#include <bit>
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void NFS_THISCALL HandleShowcaseBase_7b7080(void*, unsigned, void*, void*, void*);
void* NFS_THISCALL CopyInto_7a9e60(void*, const void*);
namespace {
using Word __attribute__((may_alias)) = unsigned;
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using Handler = void NFS_THISCALL(void*, unsigned, void*, void*, void*);
using Release = void NFS_THISCALL(void*, int);
using Plain = void NFS_THISCALL(void*);
using Ask = void* NFS_THISCALL(void*);
using Position = unsigned NFS_THISCALL(void*, const void*);
using Push = void NFS_THISCALL(void*, const char*, unsigned, int, int);
using IsCurrent = int NFS_THISCALL(void*, void*);

void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
PaintLayerEntry* volatile& LayerAt(CustomizePaint* self, unsigned index) {
    return At<PaintLayerEntry*>(self, 0x2d4u + index * 4u);
}
void Notify(void* self) {
    void* const table = At<void*>(self, 0);
    At<Plain*>(table, 0xc)(self);
}
void* AskAt(void* self, unsigned slot) {
    void* const table = At<void*>(self, 0);
    return At<Ask*>(table, slot)(self);
}
void ReleaseSlot(void* item) {
    void* const table = At<void*>(item, 0);
    At<Release*>(table, 0)(item, 1);
}
void PushScreen(const char* name, unsigned code) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(NFS_OBJ(publishedFrontendController), name, code, 0, 0);
}
unsigned PackedCode(CustomizePaint* self) {
    auto* const fields = static_cast<volatile CustomizePaint*>(self);
    const unsigned subcategory = fields->subcategory;
    const unsigned category = fields->category;
    return (subcategory << 16) | category;
}
void ReopenPrimary(CustomizePaint* self) {
    self->ReleaseLayerEntries();
    const unsigned code = PackedCode(self);
    const char* const name = Global<const char*>(NFS_AT(data_00905EB0));
    PushScreen(name, code);
}

struct MessageAllocation {
    CustomizePaint* screen;
    void*& actualThird;
    volatile bool armed = false;
};
void ReleaseMessageEntry(void* payload) {
    auto& state = *static_cast<MessageAllocation*>(payload);
    if (state.armed) {
        state.armed = false;
        void* const block = static_cast<void* const volatile&>(state.actualThird);
        ::nfs::memory::runtime::Release(block);
    }
}
void ConstructMessageEntry(void* payload) {
    auto& state = *static_cast<MessageAllocation*>(payload);
    void* const block = ::nfs::memory::runtime::Allocate(0x2c);
    static_cast<void* volatile&>(state.actualThird) = block;
    state.armed = true;
    void* record = nullptr;
    if (block != nullptr) {
        void* const selected = AskAt(state.screen, 0x14);
        record = CopyInto_7a9e60(block, selected);
    }
    const unsigned index = static_cast<volatile CustomizePaint*>(state.screen)->brandOrLayerWord;
    LayerAt(state.screen, index) = static_cast<PaintLayerEntry*>(record);
    state.armed = false;
}
}  // namespace

void CustomizePaint::HandleMessage(unsigned message, void* second, void* third, void* fourth) {
    HandleMessageArguments(message, second, third, fourth);
}

void CustomizePaint::HandleMessageArguments(const unsigned& messageArgument,
                                            void*& secondArgument, void*& thirdArgument,
                                            void* const& fourthArgument) {
    auto* const fields = static_cast<volatile CustomizePaint*>(this);
    void* const fourth = static_cast<void* const volatile&>(fourthArgument);
    const unsigned message = static_cast<const volatile unsigned&>(messageArgument);
    bool forward = true;
    if (message == 0x406415e3u) {
        if (static_cast<int>(CodeAt<Position>(0x0045d3a0u)(&palette.data, nullptr)) <= 0) {
            return;
        }
        const unsigned category = fields->category;
        forward = category == 0x301u || category == 0x303u;
    } else if (message == 0x9120409eu || message == 0xb5971bf1u) {
        forward = false;
    }
    if (forward) {
        void* const third = static_cast<void* const volatile&>(thirdArgument);
        void* const second = static_cast<void* const volatile&>(secondArgument);
        HandleShowcaseBase_7b7080(this, message, second, third, fourth);
    }
    {
        void* const third = static_cast<void* const volatile&>(thirdArgument);
        void* const second = static_cast<void* const volatile&>(secondArgument);
        void* const table = At<void*>(&palette, 0);
        At<Handler*>(table, 4)(&palette, message, second, third, fourth);
    }

    if (message > 0x911c0a4bu) {
        if (message > 0xc519bfbfu) {
            if (message == 0xcf91aacdu) {
                for (unsigned index = 0; index < 3u; ++index) {
                    void* const item = fields->layerEntries[index];
                    if (item != nullptr) ReleaseSlot(item);
                    fields->layerEntries[index] = nullptr;
                }
            } else if (message == 0xd9feec59u) {
                StepLayer(1);
            }
            return;
        }
        if (message == 0xc519bfbfu) {
            Global<Word>(NFS_AT(data_00905E38)) = fields->brandOrLayerWord;
            void* const held = fields->palette.selected;
            const void* const node = held != nullptr
                ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(held) + 4u) : nullptr;
            Global<Word>(NFS_AT(bss_009B9E84)) =
                CodeAt<Position>(0x0045d3a0u)(&palette.data, node);
            Global<void*>(NFS_AT(bss_009B9E3C)) = fields->layerEntries[0];
            Global<void*>(NFS_AT(bss_009B9E3C) + 4u) = fields->layerEntries[1];
            Global<void*>(NFS_AT(bss_009B9E3C) + 8u) = fields->layerEntries[2];
            return;
        }
        if (message == 0x9120409eu || message == 0xb5971bf1u) Notify(this);
        return;
    }
    if (message == 0x911c0a4bu) {
        Notify(this);
        return;
    }
    if (message > 0x5a928018u) {
        if (message == 0x72619778u) {
            Notify(this);
            return;
        }
        if (message != 0x911ab364u) return;
        const unsigned category = fields->category;
        if (category == 0x301u || category == 0x303u) {
            const unsigned code = (category << 16) | fields->subcategory;
            const char* const name = Global<const char*>(NFS_AT(data_00905EA8));
            PushScreen(name, code);
            return;
        }
        for (unsigned index = 0; index < 3u; ++index) {
            void* const item = fields->layerEntries[index];
            if (item != nullptr) ReleaseSlot(item);
            fields->layerEntries[index] = nullptr;
            Global<void*>(NFS_AT(bss_009B9E3C) + index * 4u) = nullptr;
        }
        static_cast<CarCustomizeManager*>(Garage())->RefreshGarage();
        const unsigned code = PackedCode(this);
        const char* const name = Global<const char*>(NFS_AT(data_00905EB0));
        PushScreen(name, code);
        return;
    }
    if (message == 0x5a928018u) {
        void* const entry = AskAt(this, 0x18);
        if (entry != nullptr && CodeAt<IsCurrent>(0x007aeca0u)(Garage(), entry) == 0) {
            At<Word>(entry, 0x20) &= 0xfu;
            Notify(this);
        }
        Notify(this);
        return;
    }
    if (message == 0x5073ef13u) {
        StepLayer(-1);
        return;
    }
    if (message != 0x406415e3u) return;
    const unsigned category = fields->category;
    if (category == 0x301u || category == 0x303u) return;
    void* const previous = LayerAt(this, fields->brandOrLayerWord);
    if (previous != nullptr) ReleaseSlot(previous);
    MessageAllocation state{this, thirdArgument};
    platform::RunWithRuntimeCleanup(ConstructMessageEntry, ReleaseMessageEntry, &state);
    void* const wanted = CarCustomizeManager::InstalledPart(0x4d);
    if (wanted != At<void*>(NFS_OBJ(carCustomizationStorage, .manager.field_1c0), 0xc)) {
        ReopenPrimary(this);
        return;
    }
    int count = fields->layerCount;
    if (count <= 0) return;
    int index = 0;
    do {
        void* const wanted = CarCustomizeManager::InstalledPart(0x4fu + static_cast<unsigned>(index));
        PaintLayerEntry* const item = LayerAt(this, static_cast<unsigned>(index));
        if (item != nullptr && wanted != static_cast<volatile PaintLayerEntry*>(item)->record) {
            ReopenPrimary(this);
            return;
        }
        count = fields->layerCount;
        index = std::bit_cast<int>(static_cast<unsigned>(index) + 1u);
    } while (index < count);
}
}  // namespace nfs::frontend
