#include "game/message/events/arena_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/init/events/reload_game_event.h"
#include "game/sim/world.h"
#include "game/race/parameters/race_parameters.h"
#include "game/audio/speech/speech_manager.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::init {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned PlayersBegin() {
    return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}
unsigned PlayerCount() {
    return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset));
}
void* RaceStatus() { return Global<void*>(::nfs::race::PublishedRaceStatus::Address()); }
const race::RaceParameters* Parameters(void* status) {
    return *reinterpret_cast<const race::RaceParameters* volatile*>(
        static_cast<unsigned char*>(status) + 0x1968);
}
int RaceType(const race::RaceParameters* parameters) {
    return parameters == nullptr ? -1 : static_cast<int>(parameters->RaceType());
}
void TellPlayer(void* player, int how) {
    using Tell = void NFS_THISCALL(void*, int);
    void* table = *reinterpret_cast<void* volatile*>(player);
    auto* tell = *reinterpret_cast<Tell**>(static_cast<unsigned char*>(table) + 0x24);
    tell(player, how);
}
void PlayEndSound(unsigned text, int variant) {
    const unsigned hash = ::nfs::str::Hash(reinterpret_cast<const char*>(text));
    audio::SpeechManager::PlayEvent(hash, variant);
}
unsigned OwnTable() {
    return NFS_AT(rdata_008A72D0, offsetof(::nfs::copy::Rdata_008A72D0, field_0C));
}
unsigned BaseTable() { return NFS_AT(rdata_008A66F8); }
}

// Native E=entry ESP: saved self E−16, typeEight E−17, credit E−4.
struct ReloadGameEvent::DestructionFrame {
    unsigned savedEdi;
    unsigned savedEbp;
    unsigned char unk_08[3];
    volatile unsigned char typeEight;
    ReloadGameEvent* volatile savedSelf;
    unsigned retiredFs;
    unsigned retiredHandler;
    volatile int credit;
};
struct ReloadGameEvent::Destruction {
    ReloadGameEvent* self;
    DestructionFrame* frame;
    bool completed;
};

void ReloadGameEvent::RunDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    auto* const frame = work.frame;
    auto* const self = work.self;
    frame->savedSelf = self;
    self->field_0 = OwnTable();
    unsigned cursor = PlayersBegin();
    const unsigned count = PlayerCount();
    unsigned initialEnd = cursor + count * 4u;
    asm volatile("" : "+r"(initialEnd) : : "memory");
    const bool empty = cursor == initialEnd;
    frame->credit = 0;
    if (!empty) {
        for (;;) {
            void* const player = *reinterpret_cast<void* volatile*>(cursor);
            const unsigned mode = sim::SimulationWorld::UserMode();
            void* status = RaceStatus();
            if (mode == 1) {
                bool typeTwo = false;
                frame->typeEight = 0;
                if (status != nullptr) {
                    const auto* parameters = Parameters(status);
                    if (parameters != nullptr) {
                        typeTwo = RaceType(parameters) == 2;
                        status = RaceStatus(); // Only this call path rereads it.
                    }
                    if (status != nullptr) {
                        parameters = Parameters(status);
                        frame->typeEight = RaceType(parameters) == 8;
                    }
                }
                void* first = nullptr;
                if (PlayerCount() != 0) {
                    first = *reinterpret_cast<void* volatile*>(PlayersBegin());
                }
                const int how = player == first ? (typeTwo ? 5 : 3) : (typeTwo ? 6 : 4);
                TellPlayer(player, how);
                // This actual BYTE remains callback-visible through TellPlayer.
                if (frame->typeEight == 0) PlayEndSound(NFS_AT(rdata_00898A54), 0);
            } else if (status == nullptr) {
                TellPlayer(player, 1);
            } else {
                const bool typeEight = RaceType(Parameters(status)) == 8;
                // Native deliberately dereferences the fresh status without a
                // second null guard, including after a RaceType callback.
                const int type = RaceType(Parameters(RaceStatus()));
                TellPlayer(player, type == 2 ? 2 : 1);
                if (!typeEight) {
                    const auto* parameters = Parameters(RaceStatus());
                    if (parameters != nullptr && RaceType(parameters) != -1) {
                        PlayEndSound(NFS_AT(rdata_008A7DA8), -1);
                    }
                }
            }
            // Both global reads precede the native cursor increment.
            const unsigned begin = PlayersBegin();
            const unsigned countNow = PlayerCount();
            const unsigned end = begin + countNow * 4u;
            cursor += 4u;
            if (cursor == end) break;
        }
    }
    self->field_0 = BaseTable();
    asm volatile("" : : : "memory");
    // Native normal completion leaves actual credit0. The runtime cleanup also
    // runs on normal return, so use a private completion guard, not a new state.
    work.completed = true;
}

void ReloadGameEvent::ReleaseBase(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (!work.completed && work.frame->credit == 0) {
        work.frame->credit = -1;
        ReloadGameEvent* const lateSelf = work.frame->savedSelf;
        lateSelf->field_0 = BaseTable(); // Own action879870 → base61FEF0.
    }
}
void ReloadGameEvent::DestroyIncoming(ReloadGameEvent* self, DestructionFrame* frame) {
    static_assert(sizeof(DestructionFrame) == 0x1c);
    static_assert(offsetof(DestructionFrame, typeEight) == 0xb);
    static_assert(offsetof(DestructionFrame, savedSelf) == 0xc);
    static_assert(offsetof(DestructionFrame, credit) == 0x18);
    Destruction work{self, frame, false};
    platform::RunWithRuntimeCleanup(&RunDestruction, &ReleaseBase, &work);
}
void ReloadGameEvent::Destroy() {
    DestructionFrame frame;
    frame.credit = -1;
    DestroyIncoming(this, &frame);
}
ReloadGameEvent* ReloadGameEvent::DeleteIncoming(
        ReloadGameEvent* self, const volatile unsigned* flags) {
    DestroyEntry(self);
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0) {
        const unsigned counter = Global<unsigned>(::nfs::message::EventArenaRetirementAddress());
        const unsigned charge = self->queueCharge;
        Global<unsigned>(::nfs::message::EventArenaRetirementAddress()) = counter + charge;
    }
    return self;
}
ReloadGameEvent* ReloadGameEvent::Delete(const volatile unsigned& flags) {
    return DeleteIncoming(this, &flags);
}

void NFS_THISCALL ReloadGameEvent::DestroyEntry(ReloadGameEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-28\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-32\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-36\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-40\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 12(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[destroy]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,40\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret\n\t"
        : : [destroy] "i"(&ReloadGameEvent::DestroyIncoming));
}
ReloadGameEvent* NFS_THISCALL ReloadGameEvent::DeleteEntry(ReloadGameEvent*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 12(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[destroy]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,8\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4\n\t"
        : : [destroy] "i"(&ReloadGameEvent::DeleteIncoming));
}
}
NFS_BIND_CODE(0x00641840, nfs::init::ReloadGameEvent::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00641840, nfs::init::ReloadGameEvent::DestroyEntry);
NFS_BIND_CODE(0x00643dd0, nfs::init::ReloadGameEvent::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00643dd0, nfs::init::ReloadGameEvent::DeleteEntry);
