#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/customizemainoption.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// CustomizeMainOption, unassigned_03.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007AA020, 36 bytes. Vtable 0x008B7518 slot 17. The raw entry preserves
// EAX on a nonmatching message and returns the package-switch full EAX reply
// on 0x0C407210. Native thiscall, five stack words, `ret 0x14`.
using Switch7aa020Fn = unsigned NFS_THISCALL(void* fe, unsigned name,
                                            unsigned arg, unsigned zero1,
                                            unsigned zero2);

unsigned CustomizeMainOption::React(const volatile unsigned* actualArguments,
                                    unsigned entryEax) {
    if (actualArguments[1] != 0x0c407210u) return entryEax;
    const unsigned payload = field_50;
    const unsigned name = field_4c;
    return ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch7aa020Fn>(
        NFS_OBJ(publishedFrontendController), name, payload, 0u, 0u);
}

__attribute__((noipa, force_align_arg_pointer))
static unsigned ReactIncoming(CustomizeMainOption* option,
                              const volatile unsigned* actualArguments,
                              unsigned entryEax) {
    return option->React(actualArguments, entryEax);
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL CustomizeMainOption::ReactEntry(
    CustomizeMainOption*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "movl %%eax,%%edx\n\t"
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[react]\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "ret $0x14"
        : : [react] "i"(&ReactIncoming)
        : "eax", "ecx", "edx", "cc", "memory");
}

// Non-stock option table reply.
__attribute__((naked, noipa)) bool NFS_THISCALL IsCustomizeMainOptionStock(const CustomizeMainOption*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa020, nfs::frontend::CustomizeMainOption::ReactEntry);
NFS_DIAGNOSTIC_CODE(0x007aa020, nfs::frontend::CustomizeMainOption::ReactEntry);

NFS_BIND_CODE(0x007aa050, nfs::frontend::IsCustomizeMainOptionStock);
NFS_DIAGNOSTIC_CODE(0x007aa050, nfs::frontend::IsCustomizeMainOptionStock);
