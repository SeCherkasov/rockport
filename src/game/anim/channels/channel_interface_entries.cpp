#include "game/anim/original_data/channel_tables.h"
#include "game/anim/channels/channel_interfaces.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::anim {

// Native base prefix initialized by 48D390, shared by the derived channels.
struct AnimationChannelBase {
    volatile unsigned table;
    volatile unsigned unknown04;

    static AnimationChannelBase* NFS_THISCALL Initialize(AnimationChannelBase* channel) {
        channel->table = ::nfs::anim::channel_tables::kChannelBase.Address();
        channel->unknown04 = 0;
        return channel;
    }

    // Table +4. Preserve the incoming high half of EAX.
    __attribute__((naked, noipa)) static void NFS_THISCALL
    DefaultWord(const AnimationChannelBase*) {
        asm volatile("xor %%ax, %%ax\n\tret" ::: "eax", "cc");
    }

    // These no-argument slots return a full zero word in EAX.
    template <unsigned Slot>
    __attribute__((naked, noipa)) static unsigned NFS_THISCALL DefaultFullWord(const AnimationChannelBase*) {
        asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
    }

    // Base table slots 5 through 13 reject the operation in AL. Each
    // slot retains its own entry even when the incoming stack sizes agree.
    template <unsigned Slot>
    __attribute__((naked, noipa)) static bool NFS_THISCALL Reject2Words(AnimationChannelBase*, unsigned, unsigned) {
        asm volatile("xorb %%al, %%al\n\tret $8" ::: "eax", "cc");
    }

    template <unsigned Slot>
    __attribute__((naked, noipa)) static bool NFS_THISCALL Reject3Words(AnimationChannelBase*, unsigned, unsigned, unsigned) {
        asm volatile("xorb %%al, %%al\n\tret $12" ::: "eax", "cc");
    }

    template <unsigned Slot>
    __attribute__((naked, noipa)) static bool NFS_THISCALL Reject4Words(AnimationChannelBase*, unsigned, unsigned, unsigned, unsigned) {
        asm volatile("xorb %%al, %%al\n\tret $16" ::: "eax", "cc");
    }
};
static_assert(offsetof(AnimationChannelBase, unknown04) == 4);

struct ChannelInterfaceEntries {
    static void* GetRecordInterface(AnimationChannelRecord* record) {
        return record->GetInterface();
    }
    static void* GetBankInterface(AnimationChannelBank* bank, const volatile unsigned* index, unsigned* capturedIndex) {
        return bank->GetInterfaceArgument(index[0], *capturedIndex);
    }
};

// The physical entry also returns the kind in CX, retaining ECX's upper half.
__attribute__((naked, noipa))
void* NFS_THISCALL AnimationChannelRecord::CopyKindFromStack(AnimationChannelRecord*, void*) {
    asm volatile("movw (%%ecx),%%cx; movl 4(%%esp),%%eax; movw %%cx,(%%eax); ret $4" ::: "memory");
}
}  // namespace nfs::anim

namespace nfs::audio {
__attribute__((naked)) void* InterfaceOfRecord_4a07e0(void*) {
    asm volatile("push %%ecx; pushl 8(%%esp); call %P0; add $4,%%esp; pop %%ecx; ret"
                 :: "i"(&anim::ChannelInterfaceEntries::GetRecordInterface));
}
__attribute__((naked)) void* NFS_THISCALL Interface_4a8710(void*, unsigned) {
    // The native child preserves ECX after the bank puts the captured index there.
    asm volatile("sub $4,%%esp; lea 8(%%esp),%%eax; mov %%esp,%%edx; "
                 "push %%edx; push %%eax; push %%ecx; call %P0; add $12,%%esp; pop %%ecx; ret $4"
                 :: "i"(&anim::ChannelInterfaceEntries::GetBankInterface));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0048d390, nfs::anim::AnimationChannelBase::Initialize);
NFS_DIAGNOSTIC_CODE(0x0048d390, nfs::anim::AnimationChannelBase::Initialize);
NFS_BIND_CODE(0x0048d3c0, nfs::anim::AnimationChannelBase::DefaultWord);
NFS_DIAGNOSTIC_CODE(0x0048d3c0, nfs::anim::AnimationChannelBase::DefaultWord);
NFS_BIND_CODE(0x004a07e0, nfs::audio::InterfaceOfRecord_4a07e0);
NFS_DIAGNOSTIC_CODE(0x004a07e0, nfs::audio::InterfaceOfRecord_4a07e0);
NFS_BIND_CODE(0x004a8710, nfs::audio::Interface_4a8710);
NFS_DIAGNOSTIC_CODE(0x004a8710, nfs::audio::Interface_4a8710);
NFS_BIND_CODE(0x0048d4d0, nfs::anim::AnimationChannelRecord::CopyKindFromStack);
NFS_DIAGNOSTIC_CODE(0x0048d4d0, nfs::anim::AnimationChannelRecord::CopyKindFromStack);

NFS_BIND_CODE(0x0048d400, nfs::anim::AnimationChannelBase::Reject2Words<5>);
NFS_DIAGNOSTIC_CODE(0x0048d400, nfs::anim::AnimationChannelBase::Reject2Words<5>);

NFS_BIND_CODE(0x0048d410, nfs::anim::AnimationChannelBase::Reject3Words<6>);
NFS_DIAGNOSTIC_CODE(0x0048d410, nfs::anim::AnimationChannelBase::Reject3Words<6>);

NFS_BIND_CODE(0x0048d420, nfs::anim::AnimationChannelBase::Reject2Words<7>);
NFS_DIAGNOSTIC_CODE(0x0048d420, nfs::anim::AnimationChannelBase::Reject2Words<7>);

NFS_BIND_CODE(0x0048d430, nfs::anim::AnimationChannelBase::Reject2Words<8>);
NFS_DIAGNOSTIC_CODE(0x0048d430, nfs::anim::AnimationChannelBase::Reject2Words<8>);

NFS_BIND_CODE(0x0048d440, nfs::anim::AnimationChannelBase::Reject4Words<9>);
NFS_DIAGNOSTIC_CODE(0x0048d440, nfs::anim::AnimationChannelBase::Reject4Words<9>);

NFS_BIND_CODE(0x0048d450, nfs::anim::AnimationChannelBase::Reject2Words<10>);
NFS_DIAGNOSTIC_CODE(0x0048d450, nfs::anim::AnimationChannelBase::Reject2Words<10>);

NFS_BIND_CODE(0x0048d460, nfs::anim::AnimationChannelBase::Reject2Words<11>);
NFS_DIAGNOSTIC_CODE(0x0048d460, nfs::anim::AnimationChannelBase::Reject2Words<11>);

NFS_BIND_CODE(0x0048d470, nfs::anim::AnimationChannelBase::Reject3Words<12>);
NFS_DIAGNOSTIC_CODE(0x0048d470, nfs::anim::AnimationChannelBase::Reject3Words<12>);

NFS_BIND_CODE(0x0048d480, nfs::anim::AnimationChannelBase::Reject3Words<13>);
NFS_DIAGNOSTIC_CODE(0x0048d480, nfs::anim::AnimationChannelBase::Reject3Words<13>);

NFS_BIND_CODE(0x0048d490, nfs::anim::AnimationChannelBase::DefaultFullWord<14>);
NFS_DIAGNOSTIC_CODE(0x0048d490, nfs::anim::AnimationChannelBase::DefaultFullWord<14>);

NFS_BIND_CODE(0x004946b0, nfs::anim::AnimationChannelBase::DefaultFullWord<15>);
NFS_DIAGNOSTIC_CODE(0x004946b0, nfs::anim::AnimationChannelBase::DefaultFullWord<15>);
