#include "game/input/bindings/action_binding_storage.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

void RestoreBinding(volatile Binding& destination, const volatile Binding& source) {
    destination.kind = source.kind;
    // The last two words are both held before either destination write.
    const unsigned deviceIndex = source.deviceIndex;
    const unsigned object = source.object;
    destination.deviceIndex = deviceIndex;
    destination.object = object;
}

unsigned __attribute__((noipa, force_align_arg_pointer)) HashNameIncoming(
    volatile unsigned* incoming) {
    const unsigned index = incoming[0];
    ActionBinding& action = ActionBindingTable::Global().Record(index);
    const char* const name = static_cast<const volatile ActionBinding*>(&action)->name;
    // The native tail call replaces the caller's actual index word with name.
    incoming[0] = reinterpret_cast<unsigned>(name);
    return ::nfs::str::Hash(name);
}

}  // namespace

ActionBinding& ActionBindingTable::Record(unsigned index) {
    // Retain the native low32 index product, without a bounds policy.
    return *reinterpret_cast<ActionBinding*>(
        reinterpret_cast<unsigned>(this) + index * sizeof(ActionBinding));
}

unsigned ActionBindingTable::RestoreKeyboardDefaults() {
    auto* const destination = OpaqueAt<ActionBinding>(reinterpret_cast<unsigned>(&Global()));
    const auto* const defaults = OpaqueAt<const ActionBinding>(
        DefaultActionBindingsAddress());
    unsigned step = 0;
    do {
        auto* const action = reinterpret_cast<volatile ActionBinding*>(
            reinterpret_cast<unsigned>(destination) + step);
        const auto* const source = reinterpret_cast<const volatile ActionBinding*>(
            reinterpret_cast<unsigned>(defaults) + step);
        RestoreBinding(action->keyboard[0], source->keyboard[0]);
        RestoreBinding(action->keyboard[1], source->keyboard[1]);
        step += sizeof(ActionBinding);
    } while (static_cast<int>(step) < 0x3dc);
    // The native loop leaves its final byte offset in EAX.
    return step;
}

unsigned __attribute__((naked, noipa)) ActionBindingTable::NameHash(
    [[maybe_unused]] unsigned index) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&HashNameIncoming) : "memory");
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006284d0, nfs::input::ActionBindingTable::RestoreKeyboardDefaults);
NFS_DIAGNOSTIC_CODE(0x006284d0, nfs::input::ActionBindingTable::RestoreKeyboardDefaults);
NFS_BIND_CODE(0x00627bb0, nfs::input::ActionBindingTable::NameHash);
NFS_DIAGNOSTIC_CODE(0x00627bb0, nfs::input::ActionBindingTable::NameHash);
