#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/world.h"
#include "game/init/game_flow_control.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/string/string.h"
#include "game/time/clock.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);
}

namespace nfs::init {
namespace {
// Only the two bytes read by 64B020 are established here. The intervening
// bytes and the enclosing allocation remain owned by the existing scene.
struct SceneAdmissionPrefix {
    unsigned char kind;
    unsigned char unk_001[0x12b];
    unsigned char selectionFlags;
};
static_assert(__builtin_offsetof(SceneAdmissionPrefix, selectionFlags) == 0x12c);

template <class T>
volatile T& State(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

unsigned SessionBlockedReply() {
    return race::Pending_735620(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
}
}  // namespace

SimulationMode GameFlowControl::CalculateSimulationMode() {
    if (State<unsigned>(NFS_AT(bss_00926064)) != 0) {
        return State<unsigned>(NFS_AT(bss_0092607C)) != 0
                   ? SimulationMode::SceneSelected : SimulationMode::Default;
    }
    // Native tests AL, rather than the full reply word used by the old body.
    if (static_cast<unsigned char>(SessionBlockedReply()) != 0) {
        return SimulationMode::SessionBlocked;
    }
    const auto* scene = State<SceneAdmissionPrefix*>(NFS_AT(bss_0091CF90));
    const auto* observed = static_cast<const volatile SceneAdmissionPrefix*>(scene);
    if ((observed->selectionFlags & 4) == 0) return SimulationMode::Default;
    return observed->kind == 2 ? SimulationMode::SceneSelected : SimulationMode::Default;
}

unsigned GameFlowControl::ReadyReply() {
    const unsigned blocked = SessionBlockedReply();
    if (static_cast<unsigned char>(blocked) != 0) return blocked & 0xffffff00u;
    return ::nfs::sim::SimulationWorld::CurrentState() == 4 ? 1u : 0u;
}

__attribute__((naked, noipa))
int GameFlowControl::RequestSolid(const char*) {
    asm volatile("mov 4(%%esp), %%eax\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[acquire]\n\t"
        "add $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : [acquire] "i"(&file::StreamPackLifetime::AcquireSolid) : "memory");
}

__attribute__((naked, noipa))
unsigned GameFlowControl::RequestTextures(const unsigned*, unsigned) {
    asm volatile("mov 8(%%esp), %%eax\n\tmov 4(%%esp), %%ecx\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[load]\n\t"
        "add $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
        : : [load] "i"(&file::StreamEntryRequests::LoadTextures) : "memory");
}

__attribute__((naked, noipa))
unsigned GameFlowControl::RequestTexture(unsigned) {
    asm volatile("push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 16(%%esp), %%eax\n\tpush $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[load]\n\t"
        "add $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
        : : [load] "i"(&file::StreamEntryRequests::LoadTextures) : "memory");
}

__attribute__((naked, noipa))
void GameFlowControl::DiscardElapsed(const char*, const unsigned*, const unsigned*) {
    // The native terminator can address below its 32-byte private frame.
    // Preserve that unchecked stack-relative operation and original late cells;
    // a bounded C++ array or clamping its length would change this contract.
    asm volatile("sub $32, %%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "mov 36(%%esp), %%ecx\n\tmov $0x20202020, %%eax\n\t"
        "mov %%eax, (%%esp)\n\tmov %%eax, 4(%%esp)\n\t"
        "mov %%eax, 8(%%esp)\n\tmov %%eax, 12(%%esp)\n\t"
        "mov %%eax, 16(%%esp)\n\tmov %%eax, 20(%%esp)\n\t"
        "mov %%eax, 24(%%esp)\n\tmov %%ax, 28(%%esp)\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tmov %%al, 34(%%esp)\n\t"
        "call %P[length]\n\tmov 44(%%esp), %%ecx\n\t"
        "lea 34(%%esp), %%edx\n\tsub %%eax, %%edx\n\tmov 48(%%esp), %%eax\n\t"
        "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "test %%eax, %%eax\n\tmovb $0, (%%edx)\n\tjnz 1f\n\tlea -4(%%ecx), %%eax\n\t"
        "1: mov (%%ecx), %%ecx\n\tmov (%%eax), %%edx\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[elapsed]\n\t"
        "fstp %%st(0)\n\tadd $40, %%esp\n\t.cfi_adjust_cfa_offset -40\n\tret"
        : : [length] "i"(&str::Length), [elapsed] "i"(&time::TickerDifference_45ce70)
        : "memory");
}
}  // namespace nfs::init

NFS_BIND_CODE(0x00649ab0, nfs::init::GameFlowControl::RequestSolid);
NFS_DIAGNOSTIC_CODE(0x00649ab0, nfs::init::GameFlowControl::RequestSolid);
NFS_BIND_CODE(0x0064a590, nfs::init::GameFlowControl::DiscardElapsed);
NFS_DIAGNOSTIC_CODE(0x0064a590, nfs::init::GameFlowControl::DiscardElapsed);
NFS_BIND_CODE(0x0064ae80, nfs::init::GameFlowControl::RequestTextures);
NFS_DIAGNOSTIC_CODE(0x0064ae80, nfs::init::GameFlowControl::RequestTextures);
NFS_BIND_CODE(0x0064aea0, nfs::init::GameFlowControl::RequestTexture);
NFS_DIAGNOSTIC_CODE(0x0064aea0, nfs::init::GameFlowControl::RequestTexture);
NFS_BIND_CODE(0x0064b020, nfs::init::GameFlowControl::CalculateSimulationMode);
NFS_DIAGNOSTIC_CODE(0x0064b020, nfs::init::GameFlowControl::CalculateSimulationMode);
NFS_BIND_CODE(0x0064b680, nfs::init::GameFlowControl::ReadyReply);
NFS_DIAGNOSTIC_CODE(0x0064b680, nfs::init::GameFlowControl::ReadyReply);
