#include "game/anim/controllers/character_controller.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/controllers/world_controller.h"
#include "game/anim/channels/channel_interfaces.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using Word = unsigned __attribute__((may_alias));
using CreateNamed = void* NFS_THISCALL(void*, void*);
using Attach = void NFS_THISCALL(void*, void*);
struct __attribute__((may_alias)) ChannelOperations {
    unsigned unknown00[4];
    Attach* volatile attach;
};
struct __attribute__((may_alias)) Channel {
    ChannelOperations* volatile operations;
};
struct __attribute__((may_alias)) ManagerOperations {
    unsigned unknown00[9];
    CreateNamed* volatile createNamed;
};
struct __attribute__((may_alias)) ChannelManager {
    ManagerOperations* volatile operations;
};
static_assert(offsetof(ChannelOperations, attach) == 0x10);
static_assert(offsetof(ManagerOperations, createNamed) == 0x24);
volatile Word& Cell(volatile unsigned* words, int index) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(words) + static_cast<unsigned>(index) * 4u);
}
void* AcquireNamed(volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
    void* const name = reinterpret_cast<void*>(words[0]);
    // Actual native S-4 and S-8 homes, in their original observable order.
    Cell(words, -2) = savedEsi;
    auto* const manager = static_cast<ChannelManager*>(::nfs::anim::ReadCurrentAnimationChannelManagerVolatile());
    ManagerOperations* const operations = manager->operations;
    Cell(words, -3) = savedEdi;
    auto* const create = operations->createNamed;
    return create(manager, name);
}
void* AcquireIndexed(volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
    const unsigned index = words[1];
    Cell(words, -2) = savedEsi;
    Cell(words, -3) = savedEdi;
    auto* const bank = reinterpret_cast<AnimationChannelBank*>(words[0]);
    return bank->GetInterface(index);
}
void AttachTo(Channel* channel, void* destination) {
    ChannelOperations* const operations = channel->operations;
    auto* const attach = operations->attach;
    attach(channel, destination);
}
}  // namespace

int CAnimCtrl::AttachChannel(void* object, unsigned slot, volatile unsigned* savedEdi, unsigned* restoredEdi) {
    auto* const cell = reinterpret_cast<void* volatile*>(
        reinterpret_cast<unsigned>(this) + 0x48u + slot * 4u);
    *cell = object;
    AttachTo(static_cast<Channel*>(object), reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(this) + 0x64u));
    const bool present = *cell != nullptr;
    // Native restores EDI before the ready store; ESI remains a late restore.
    if (restoredEdi != nullptr) *restoredEdi = *savedEdi;
    if (!present) return 0;
    channelReady = 1;
    return 1;
}
int CAnimCtrl::AcquireNamedChannel(void* name, unsigned slot) {
    // Public value calls own these argument and scratch words.
    volatile unsigned frame[5] = {0, 0, 0, reinterpret_cast<unsigned>(name), slot};
    return static_cast<int>(AcquireNamedChannelArguments(frame + 3, 0, 0));
}
int CAnimCtrl::AcquireBankChannel(AnimationChannelBank& bank, unsigned index, unsigned slot) {
    volatile unsigned frame[6] = {0, 0, 0, reinterpret_cast<unsigned>(&bank), index, slot};
    return static_cast<int>(AcquireBankChannelArguments(frame + 3, 0, 0));
}
unsigned long long CAnimCtrl::AcquireNamedChannelArguments(volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
    void* const channel = AcquireNamed(words, savedEsi, savedEdi);
    const unsigned slot = words[1];
    unsigned restoredEdi;
    const unsigned result = AttachChannel(channel, slot, &Cell(words, -3), &restoredEdi);
    return (static_cast<unsigned long long>(restoredEdi) << 32) | result;
}
unsigned long long CAnimCtrl::AcquireBankChannelArguments(volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
    void* const channel = AcquireIndexed(words, savedEsi, savedEdi);
    const unsigned slot = words[2];
    unsigned restoredEdi;
    const unsigned result = AttachChannel(channel, slot, &Cell(words, -3), &restoredEdi);
    return (static_cast<unsigned long long>(restoredEdi) << 32) | result;
}
int CWorldAnimCtrl::AttachChannel(void* object, unsigned slot, volatile unsigned* savedEdi, unsigned* restoredEdi) {
    auto* const cell = reinterpret_cast<void* volatile*>(
        reinterpret_cast<unsigned>(this) + 0x44u + slot * 4u);
    *cell = object;
    AttachTo(static_cast<Channel*>(object), reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(this) + 0x60u));
    const bool present = *cell != nullptr;
    // Native restores EDI before the ready store; ESI remains a late restore.
    if (restoredEdi != nullptr) *restoredEdi = *savedEdi;
    if (!present) return 0;
    channelReady = 1;
    return 1;
}
int CWorldAnimCtrl::AcquireNamedChannel(void* name, unsigned slot) {
    // Public value calls own these argument and scratch words.
    volatile unsigned frame[5] = {0, 0, 0, reinterpret_cast<unsigned>(name), slot};
    return static_cast<int>(AcquireNamedChannelArguments(frame + 3, 0, 0));
}
int CWorldAnimCtrl::AcquireBankChannel(AnimationChannelBank& bank, unsigned index, unsigned slot) {
    volatile unsigned frame[6] = {0, 0, 0, reinterpret_cast<unsigned>(&bank), index, slot};
    return static_cast<int>(AcquireBankChannelArguments(frame + 3, 0, 0));
}
unsigned long long CWorldAnimCtrl::AcquireNamedChannelArguments(volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
    void* const channel = AcquireNamed(words, savedEsi, savedEdi);
    const unsigned slot = words[1];
    unsigned restoredEdi;
    const unsigned result = AttachChannel(channel, slot, &Cell(words, -3), &restoredEdi);
    return (static_cast<unsigned long long>(restoredEdi) << 32) | result;
}
unsigned long long CWorldAnimCtrl::AcquireBankChannelArguments(volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
    void* const channel = AcquireIndexed(words, savedEsi, savedEdi);
    const unsigned slot = words[2];
    unsigned restoredEdi;
    const unsigned result = AttachChannel(channel, slot, &Cell(words, -3), &restoredEdi);
    return (static_cast<unsigned long long>(restoredEdi) << 32) | result;
}

struct ControllerChannelEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned long long CharacterName(CAnimCtrl* self, volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
        return self->AcquireNamedChannelArguments(words, savedEsi, savedEdi);
    }
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned long long CharacterBank(CAnimCtrl* self, volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
        return self->AcquireBankChannelArguments(words, savedEsi, savedEdi);
    }
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned long long WorldName(CWorldAnimCtrl* self, volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
        return self->AcquireNamedChannelArguments(words, savedEsi, savedEdi);
    }
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned long long WorldBank(CWorldAnimCtrl* self, volatile unsigned* words, unsigned savedEsi, unsigned savedEdi) {
        return self->AcquireBankChannelArguments(words, savedEsi, savedEdi);
    }
};
// Reserve the native ESI/EDI homes without writing them early. C++ writes
// each at its original point; the helper packet sits below both homes.
// EDX transports the EDI home captured before the ready write; EAX stays intact.
#define CONTROLLER_CHANNEL_ENTRY(name, arguments, helper, cleanup) \
    __attribute__((naked, noipa)) int NFS_THISCALL name arguments { \
        asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t" \
            "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "lea 20(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
            "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t" \
            ".cfi_offset 6,-8\n\t" \
            "mov %%edx,%%edi\n\t.cfi_restore 7\n\t" \
            "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t" \
            "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $" #cleanup \
            :: "i"(&ControllerChannelEntries::helper) : "memory"); \
    }
CONTROLLER_CHANNEL_ENTRY(AcquireNamedChannel_445d00, (void*, void*, unsigned), CharacterName, 8)
CONTROLLER_CHANNEL_ENTRY(AcquireBankChannel_445d50, (void*, void*, unsigned, unsigned), CharacterBank, 12)
CONTROLLER_CHANNEL_ENTRY(AcquireNamedChannel_447e50, (void*, void*, unsigned), WorldName, 8)
CONTROLLER_CHANNEL_ENTRY(AcquireBankChannel_447ea0, (void*, void*, unsigned, unsigned), WorldBank, 12)
#undef CONTROLLER_CHANNEL_ENTRY
}  // namespace nfs::anim

NFS_BIND_CODE(0x00445d00, nfs::anim::AcquireNamedChannel_445d00);
NFS_DIAGNOSTIC_CODE(0x00445d00, nfs::anim::AcquireNamedChannel_445d00);

NFS_BIND_CODE(0x00445d50, nfs::anim::AcquireBankChannel_445d50);
NFS_DIAGNOSTIC_CODE(0x00445d50, nfs::anim::AcquireBankChannel_445d50);

NFS_BIND_CODE(0x00447e50, nfs::anim::AcquireNamedChannel_447e50);
NFS_DIAGNOSTIC_CODE(0x00447e50, nfs::anim::AcquireNamedChannel_447e50);

NFS_BIND_CODE(0x00447ea0, nfs::anim::AcquireBankChannel_447ea0);
NFS_DIAGNOSTIC_CODE(0x00447ea0, nfs::anim::AcquireBankChannel_447ea0);
