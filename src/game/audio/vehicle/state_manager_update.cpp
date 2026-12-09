#include "game/audio/legacy/cstatemgr_base.h"
#include "core/hook.h"

namespace nfs::audio {
unsigned char g_EAXIsPaused();

void CSTATEMGR_Base::UpdateParamsIncoming(
    CSTATEMGR_Base* self, const volatile unsigned* actualStep) {
    auto* const fields = static_cast<volatile CSTATEMGR_Base*>(self);
    if (fields->field_18 == 0)
        return;

    if (g_EAXIsPaused() == 0) {
        // Keep both late reads of S4, the raw copy, and the sole F32 rounding.
        asm volatile(
            "flds %[step]\n\t"
            "movl %[step],%%eax\n\t"
            "fadds %[elapsed]\n\t"
            "movl %%eax,%[saved]\n\t"
            "fstps %[elapsed]"
            : [elapsed] "+m"(fields->field_4), [saved] "=m"(fields->field_8)
            : [step] "m"(*actualStep)
            : "eax", "memory", "st");
    } else {
        fields->field_8 = 0;
    }

    void* state = fields->field_10;
    if (state == nullptr)
        return;
    // Native captures the callback word once, after publishing manager fields.
    const unsigned step = *actualStep;
    do {
        using Update = void NFS_THISCALL(void*, unsigned);
        void* const table = *reinterpret_cast<void* const volatile*>(state);
        auto* const update = *reinterpret_cast<Update* const volatile*>(
            static_cast<unsigned char*>(table) + 0x14);
        update(state, step);
        // Callbacks may unlink the current node or replace its successor.
        state = *reinterpret_cast<void* const volatile*>(
            static_cast<unsigned char*>(state) + 4);
    } while (state != nullptr);
}

void CSTATEMGR_Base::UpdateParams(CSTATEMGR_Base* self, unsigned step) {
    const volatile unsigned actualStep = step;
    UpdateParamsIncoming(self, &actualStep);
}

void NFS_THISCALL CSTATEMGR_Base::UpdateParamsEntry(CSTATEMGR_Base*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret $4"
        : : [body] "i"(&CSTATEMGR_Base::UpdateParamsIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004d9600, nfs::audio::CSTATEMGR_Base::UpdateParamsEntry);
NFS_DIAGNOSTIC_CODE(0x004d9600, nfs::audio::CSTATEMGR_Base::UpdateParamsEntry);
