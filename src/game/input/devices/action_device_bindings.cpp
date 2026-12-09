#include "game/input/bindings/action_binding_runtime.h"
#include "game/input/devices/action_device.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

using AliasWord __attribute__((may_alias)) = unsigned;

unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile AliasWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}

void WriteWord(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile AliasWord*>(
        reinterpret_cast<unsigned>(base) + offset) = value;
}

void* BindingAt(unsigned record, unsigned index) {
    return reinterpret_cast<void*>(record + offsetof(ActionBinding, keyboard) +
                                   index * sizeof(Binding));
}

bool SameBinding(const void* left, const void* right) {
    for (unsigned offset = 0; offset < 12u; offset += 4u) {
        const unsigned first = ReadWord(left, offset);
        const unsigned second = ReadWord(right, offset);
        if (first != second) {
            return false;
        }
    }
    return true;
}

void CopyBinding(void* destination, const void* source) {
    for (unsigned offset = 0; offset < 12u; offset += 4u) {
        const unsigned word = ReadWord(source, offset);
        WriteWord(destination, offset, word);
    }
}

void ClearBinding(void* binding) {
    WriteWord(binding, 0u, 0u);
    WriteWord(binding, 4u, 0u);
    WriteWord(binding, 8u, 0u);
}

}  // namespace

void ActionDevice::AssignBinding(const void* context, const Binding& value) {
    auto* const fields = static_cast<volatile ActionDevice*>(this);
    const unsigned own = reinterpret_cast<unsigned>(
        &ActionBindingTable::Global().Record(fields->selectedAction));
    const unsigned inner = ReadWord(context, 4u);
    const unsigned mode = ReadWord(reinterpret_cast<const void*>(inner), 8u);
    const unsigned selected = fields->selectedSlot;
    const unsigned lower = mode == 3u ? 2u : 0u;
    const unsigned upper = mode == 3u ? 3u : 1u;

    bool settled = false;
    if (selected == upper) {
        void* const low = BindingAt(own, lower);
        if (ReadWord(low, 0u) == 0u) {
            CopyBinding(low, &value);
            settled = true;
        } else if (SameBinding(low, &value)) {
            ClearBinding(BindingAt(own, upper));
            settled = true;
        }
    }
    if (!settled && fields->selectedSlot == lower) {
        void* const high = BindingAt(own, upper);
        if (SameBinding(high, &value)) {
            CopyBinding(BindingAt(own, lower), &value);
            ClearBinding(high);
            settled = true;
        }
    }
    if (!settled) {
        const unsigned slot = fields->selectedSlot;
        CopyBinding(BindingAt(own, slot), &value);
    }

    // The native duplicate sweep covers nineteen rows, independently of
    // the seventy-six rows rebuilt by ResetActions.
    unsigned record = reinterpret_cast<unsigned>(&ActionBindingTable::Global().Record(0u));
    unsigned position = 0u;
    do {
        if (position != fields->selectedAction) {
            void* const low = BindingAt(record, lower);
            if (SameBinding(low, &value)) {
                void* const high = BindingAt(record, upper);
                CopyBinding(low, high);
                ClearBinding(high);
            } else {
                void* const high = BindingAt(record, upper);
                if (SameBinding(high, &value)) {
                    ClearBinding(high);
                }
            }
        }
        ++position;
        record += 0x34u;
    } while (static_cast<int>(record) < static_cast<int>(NFS_AT(bss_0091F430, 0x3c4)));
}

bool ActionDevice::AssignButton(void* request) {
    const unsigned index = ReadWord(request, 0x10u);
    const Binding value{1u, index, 0u};
    AssignBinding(request, value);
    return true;
}

}  // namespace nfs::input
