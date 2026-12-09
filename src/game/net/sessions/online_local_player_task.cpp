#include "game/net/sessions/online_local_player.h"

#include "core/hook.h"
#include "game/frontend/online/onlineracer.h"

#include <cstring>

namespace nfs::sim {
bool NFS_THISCALL LocalPlayer_OnTask(void*, unsigned, float);
}

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Ask = bool NFS_THISCALL(void*);
using Vehicle = void* NFS_THISCALL(void*);
using SetInput = void NFS_THISCALL(void*, unsigned);
using Find = void* NFS_THISCALL(void*, const void*);
using Manager = void*();
using Screen = bool(unsigned);

template<class Fn> Fn* Slot(void* face, unsigned offset) {
    const unsigned table = *reinterpret_cast<const volatile Word*>(face);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
void* VehicleFace(OnlineLocalPlayer* player) {
    // Incoming task+24 is the constructor's whole+2C entity interface.
    void* const entity = player->player.Interface(0x2cu);
    return Slot<Vehicle>(entity, 0xcu)(entity);
}

// 6F24C2 forwards the captured task, then the late raw original S8 word.
// The accepted base entry owns its new two-word packet and any mutation.
__attribute__((naked, noipa)) bool ForwardBaseTask(void*, unsigned,
                                                const volatile unsigned*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t"
                 ".cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
                 "sub $8,%%esp\n\tmov 16(%%ebp),%%eax\n\t"
                 "push (%%eax)\n\tpush 12(%%ebp)\n\t"
                 "mov 8(%%ebp),%%ecx\n\tcall %P[base]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
                 ".cfi_def_cfa 4,4\n\tret"
                 :: [base] "i"(&sim::LocalPlayer_OnTask) : "memory");
}
} // namespace

unsigned long long OnlineLocalPlayer::OnTaskIncoming(OnlineLocalPlayer* self,
                                                    volatile unsigned* stack,
                                                    unsigned capturedTask,
                                                    unsigned savedEbx) {
    if (capturedTask != self->captureTask) {
        return ForwardBaseTask(&self->player.object.taskInterface,
                               capturedTask, stack + 2);
    }
    // Native pushes EBX only for the matching task. Entry reserved this true
    // E-8 home without initializing it before the task comparison.
    stack[-2] = savedEbx;

    // Retain the existing detached-recorder protection added with session
    // pruning. Native has no such early null guard.
    if (self->recorder == nullptr) {
        return (static_cast<unsigned long long>(stack[-2]) << 32u) | 0x101u;
    }

    CodeAt<Manager>(0x00516e10u)();
    const bool blocked = CodeAt<Screen>(0x00525b20u)(1u) ||
        CodeAt<Ask>(0x00734fe0u)(self->recorder);
    const unsigned char flag = blocked ? 1u : 0u;
    if (self->inputBlocked != flag) {
        void* const vehicle = VehicleFace(self);
        if (vehicle != nullptr) {
            void* const list = *reinterpret_cast<void* volatile*>(
                reinterpret_cast<unsigned>(vehicle) + 4u);
            void* const input = CodeAt<Find>(0x005d59f0u)(
                list, CodeAddress<const void*>(0x004040e0u));
            if (input != nullptr) {
                Slot<SetInput>(input, blocked ? 0x6cu : 0x70u)(input, 0x10u);
            }
        }
        self->inputBlocked = flag;
    }
    const bool capture = self->recorder != nullptr;
    // 6F249C/A2 samples the recorder condition; POP EBX at 6F24A4 consumes
    // E-8 before either final callback can mutate that published home.
    const unsigned restoredEbx = stack[-2];
    if (capture) {
        void* const vehicle = VehicleFace(self);
        // 6F24B0 rereads the recorder after the virtual vehicle callback.
        frontend::OnlineRacer::CaptureVehicle(self->recorder, vehicle);
    }
    // EDX carries the held restore word; bit8 is private restore credit.
    // Only AL belongs to the public task interface.
    return (static_cast<unsigned long long>(restoredEbx) << 32u) | 0x101u;
}

__attribute__((naked, noipa)) bool NFS_THISCALL OnlineLocalPlayer::OnTaskEntry(
    void*, unsigned, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "sub $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-16\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "and $-16,%%esp\n\tpush %%ebx\n\tpush %%eax\n\t"
                 "lea 12(%%ebp),%%edx\n\tpush %%edx\n\t"
                 "lea -8(%%ecx),%%edx\n\tpush %%edx\n\t"
                 "call %P[run]\n\ttest $0x100,%%eax\n\tjz 1f\n\t"
                 "mov %%edx,%%ebx\n\t1:\n\tmov 8(%%ebp),%%esi\n\t"
                 ".cfi_restore 6\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_restore 5\n\t.cfi_def_cfa 4,12\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: [run] "i"(&OnlineLocalPlayer::OnTaskIncoming) : "memory");
}

bool OnlineLocalPlayer::OnTask(unsigned task, float dt) {
    unsigned dtWord;
    std::memcpy(&dtWord, &dt, sizeof(dtWord));
    return OnTaskEntry(&player.object.taskInterface, task, dtWord);
}

} // namespace nfs::net

NFS_BIND_CODE(0x006f2420, nfs::net::OnlineLocalPlayer::OnTaskEntry);
NFS_DIAGNOSTIC_CODE(0x006f2420, nfs::net::OnlineLocalPlayer::OnTaskEntry);
