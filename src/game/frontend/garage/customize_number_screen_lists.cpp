#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/customize_number_screen.h"
#include "game/frontend/garage/carcustomizemanager.h"

#include <initializer_list>
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::frontend {
namespace {
using Choose = int NFS_THISCALL(void*, void*);
using Attribute = unsigned NFS_THISCALL(void*, unsigned, int);
using DeleteEntry = void NFS_THISCALL(void*, int);
using Navigate = void* NFS_THISCALL(void*, void*);
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
NumberPartRecord* Behind(void* link) {
    return link ? reinterpret_cast<NumberPartRecord*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
void Discard(NumberPartRecord* node) {
    auto* const fields = static_cast<volatile NumberPartRecord*>(node);
    void* const next = fields->next;
    void* const previous = fields->previous;
    *static_cast<void* volatile*>(previous) = next;
    reinterpret_cast<void* volatile*>(next)[1] = previous;
    if (node != nullptr) {
        auto* const table = reinterpret_cast<DeleteEntry* const volatile*>(fields->table);
        table[0](node, 1);
    }
}
void Sweep(NumberPartRing& ring, NumberPartRecord* volatile& selected,
           volatile short& digit, int key, const char* name,
           unsigned counter, int reset) {
    const unsigned wantedBits = reinterpret_cast<unsigned>(
        CarCustomizeManager::InstalledPart(static_cast<unsigned>(key)));
    const int wanted = __builtin_bit_cast(int, wantedBits);
    auto* const head = static_cast<volatile NumberPartRing*>(&ring);
    auto* const end = Behind(&ring);
    bool served = false;
    unsigned place = 0;
    NumberPartRecord* node = Behind(head->next);
    while (node != end) {
        auto* const row = static_cast<volatile NumberPartRecord*>(node);
        const unsigned carried = CodeAt<Attribute>(0x00747ae0u)(row->part, 0xebb03e66u, 0);
        if (carried != Named<unsigned(const char*)>(&str::Hash)(name)) {
            NumberPartRecord* const next = Behind(row->next);
            Discard(node);
            node = next;
            continue;
        }
        if (!served) {
            if (Global<unsigned char>(NFS_AT(bss_009B9EB1)) == 1 &&
                Global<unsigned>(counter) == place) {
                selected = node;
                if (CodeAt<Choose>(0x007aeca0u)(Garage(), node) != 0) row->flags = row->flags | 0x20u;
                digit = static_cast<short>(place);
                Global<int>(counter) = reset;
                served = true;
            } else if (reinterpret_cast<int>(row->part) == wanted) {
                selected = node;
                if (CodeAt<Choose>(0x007aeca0u)(Garage(), node) != 0) row->flags = row->flags | 0x20u;
                digit = static_cast<short>(place);
            }
        }
        node = Behind(row->next);
        ++place;
    }
    if (selected == nullptr) {
        void* const first = head->next;
        digit = -1;
        selected = Behind(first);
    }
}
}  // namespace
void CustomizeNumberScreen::BuildNumberLists() {
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(this);
    fields->details.labelHash = 0x6857e5acu;
    const unsigned leftKind = 0x71u;
    auto* const leftList = reinterpret_cast<SelectablePartList*>(&leftParts);
    const unsigned leftWanted = 0u;
    static_cast<CarCustomizeManager*>(Garage())->CollectSelectableParts(
        leftKind, leftList, leftWanted);
    const unsigned rightKind = 0x72u;
    auto* const rightList = reinterpret_cast<SelectablePartList*>(&rightParts);
    const unsigned rightWanted = 0u;
    static_cast<CarCustomizeManager*>(Garage())->CollectSelectableParts(
        rightKind, rightList, rightWanted);
    Sweep(leftParts, fields->selectedLeft, fields->leftDigit, 0x71,
          reinterpret_cast<const char*>(NFS_AT(rdata_008B7DB0)), NFS_AT(bss_009B9E84), 0);
    Sweep(rightParts, fields->selectedRight, fields->rightDigit, 0x72,
          reinterpret_cast<const char*>(NFS_AT(rdata_008B7DA0)), NFS_AT(data_00905E38), -1);
    Refresh();
}
void CustomizeNumberScreen::Step(int direction) { StepArgument(direction); }
void CustomizeNumberScreen::StepArgument(const int& direction) {
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(this);
    const unsigned short first = fields->leftDigit;
    const unsigned short second = first != 0xffffu ? fields->rightDigit : 0;
    if (first == 0xffffu || second == 0xffffu) {
        void* const head = fields->leftParts.next;
        fields->leftDigit = 0;
        fields->rightDigit = 0;
        fields->selectedLeft = Behind(head);
        fields->selectedRight = Behind(fields->rightParts.next);
        Refresh();
        return;
    }
    const bool onLeft = fields->leftActive != 0;
    NumberPartRecord* const cursor = onLeft ? fields->selectedLeft : fields->selectedRight;
    void* answer = cursor;
    const int step = static_cast<const volatile int&>(direction);
    if (step == -1 || step == 1) {
        void* const ring = onLeft ? static_cast<void*>(&leftParts) : &rightParts;
        void* const link = cursor ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(cursor) + 4u) : nullptr;
        const unsigned short counter = onLeft ? first : second;
        volatile short& digit = onLeft ? fields->leftDigit : fields->rightDigit;
        if (step == -1) {
            answer = CodeAt<Navigate>(0x007a7c30u)(ring, link);
            const short next = static_cast<short>(static_cast<unsigned short>(counter - 1u));
            digit = next;
            if (next < 0) digit = 9;
        } else {
            answer = CodeAt<Navigate>(0x007a7c10u)(ring, link);
            const short next = static_cast<short>(static_cast<unsigned short>(counter + 1u));
            digit = next;
            if (next > 9) digit = 0;
        }
    }
    const bool stillLeft = fields->leftActive != 0;
    NumberPartRecord* const current = stillLeft ? fields->selectedLeft : fields->selectedRight;
    if (answer == current) return;
    if (stillLeft) fields->selectedLeft = static_cast<NumberPartRecord*>(answer);
    else fields->selectedRight = static_cast<NumberPartRecord*>(answer);
    Refresh();
}
void CustomizeNumberScreen::ClearMarkedSelections() {
    for (auto* ring : {&leftParts, &rightParts}) {
        auto* const end = Behind(ring);
        NumberPartRecord* node = Behind(static_cast<volatile NumberPartRing*>(ring)->next);
        while (node != end) {
            auto* const row = static_cast<volatile NumberPartRecord*>(node);
            if ((row->flags & 0xf0u) == 0x20u) {
                row->flags = row->flags & 0xffffffdfu;
                break;
            }
            node = Behind(row->next);
        }
    }
}
}  // namespace nfs::frontend
