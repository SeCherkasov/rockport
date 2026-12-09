#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);

CarCustomizeManager* CarCustomizeManager::Instance() {
    return reinterpret_cast<CarCustomizeManager*>(NFS_AT(carCustomizationStorage));
}

SelectedPartNode* CarCustomizeManager::FindPartBySlot(const SelectablePartRecord* probe) {
    if (probe == nullptr) return nullptr;
    auto* fields = static_cast<volatile CarCustomizeManager*>(this);
    auto* input = static_cast<const volatile SelectablePartRecord*>(probe);
    auto* head = reinterpret_cast<SelectablePartLink*>(reinterpret_cast<unsigned>(this) + 0x1B4u);
    SelectedPartNode* node = SelectedPartNode::FromLink(
        static_cast<SelectablePartLink*>(fields->field_1b4));
    SelectedPartNode* sentinel = SelectedPartNode::FromLink(head);
    while (node != sentinel) {
        const unsigned char wide = input->disabled;
        auto* record = static_cast<const volatile SelectablePartRecord*>(
            static_cast<volatile SelectedPartNode*>(node)->record);
        if (wide != 0) {
            const unsigned value = record->category;
            if (value == input->category) return node;
        } else {
            const unsigned value = record->code;
            if (value == input->code) return node;
        }
        node = SelectedPartNode::FromLink(static_cast<volatile SelectedPartNode*>(node)->link.next);
    }
    return nullptr;
}

SelectedPartNode* CarCustomizeManager::FindMatchingPart(const SelectablePartRecord* probe) {
    auto* fields = static_cast<volatile CarCustomizeManager*>(this);
    auto* input = static_cast<const volatile SelectablePartRecord*>(probe);
    auto* head = reinterpret_cast<SelectablePartLink*>(reinterpret_cast<unsigned>(this) + 0x1B4u);
    SelectedPartNode* node = SelectedPartNode::FromLink(
        static_cast<SelectablePartLink*>(fields->field_1b4));
    SelectedPartNode* sentinel = SelectedPartNode::FromLink(head);
    while (node != sentinel) {
        // Native 0x007AECCF reads the selector for every visited node.
        const unsigned char wide = input->disabled;
        auto* record = static_cast<const volatile SelectablePartRecord*>(
            static_cast<volatile SelectedPartNode*>(node)->record);
        if (wide != 0) {
            const unsigned category = record->category;
            if (category == input->category) {
                const unsigned tier = record->kind;
                if (tier == input->kind) return node;
            }
        } else {
            void* part = record->record;
            if (part == input->record) {
                const unsigned code = record->code;
                if (code == input->code) return node;
            }
        }
        node = SelectedPartNode::FromLink(static_cast<volatile SelectedPartNode*>(node)->link.next);
    }
    return nullptr;
}

SelectedPartNode* CarCustomizeManager::FindPartSlot(unsigned code) {
    SelectablePartRecord probe;
    probe.InitializeSlotProbe(code);
    return FindPartBySlot(&probe);
}

void* NFS_STDCALL CarCustomizeManager::InstalledPart(unsigned code) {
    CarCustomizeManager* manager = Instance();
    SelectedPartNode* found = manager->FindPartSlot(code);
    if (found != nullptr) {
        auto* record = static_cast<volatile SelectedPartNode*>(found)->record;
        return static_cast<volatile SelectablePartRecord*>(record)->record;
    }
    auto* fields = static_cast<volatile CarCustomizeManager*>(manager);
    void* ride = fields->field_4;
    void* world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    void* table = *reinterpret_cast<void* volatile*>(reinterpret_cast<unsigned>(world) + 0x10u);
    const unsigned char which = *reinterpret_cast<volatile unsigned char*>(
        reinterpret_cast<unsigned>(ride) + 0x10u);
    void* bucket = RecordAt_56f100(reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(table) + 0x414u), which);
    // RecordAt may change the singleton ride. Native 0x007AED5F reloads it.
    void* currentRide = fields->field_4;
    const unsigned rank = FindCarRenderRecordIndex(currentRide);
    return ElementForIndex_56f250(bucket, rank, code);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aed20, nfs::frontend::CarCustomizeManager::InstalledPart);
NFS_DIAGNOSTIC_CODE(0x007aed20, nfs::frontend::CarCustomizeManager::InstalledPart);
