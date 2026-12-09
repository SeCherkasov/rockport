#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/nis/nisactivity.h"
#include "game/anim/legacy/canimscene.h"

#include <cstring>
#include "core/original.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void** Table(void* object) { return *reinterpret_cast<void** volatile*>(object); }
template<class Fn> Fn* Entry(void** table, unsigned offset) { return reinterpret_cast<Fn*>(reinterpret_cast<void* volatile*>(table)[offset / 4]); }
using Query = void* NFS_THISCALL(void*);
using QueryByte = unsigned char NFS_THISCALL(void*);
using QueryPort = unsigned NFS_THISCALL(void*);
using ControllerAttributes = unsigned NFS_THISCALL(void*, unsigned, unsigned char);
using Call = void NFS_THISCALL(void*);
using GetAction = void NFS_THISCALL(void*, volatile unsigned*);
}  // namespace

void NISActivity::OnMovieComplete() {
    const unsigned state = sceneState;
    if (state == 4) {
        sceneState = 1;
        UpdatePreloading();
    } else if (state == 6) {
        LeavePlayback();
    }
}
void NISActivity::HandleInput(void* player) {
    unsigned word = reinterpret_cast<unsigned>(player);
    HandleInputArgument(word);
}
void NISActivity::HandleInputArgument(volatile unsigned& playerWord) {
    void* const player = reinterpret_cast<void*>(playerWord);
    unsigned char wheel = 0;
    if (Entry<Query>(Table(player), 0x3c)(player) != nullptr) {
        void* const controller = Entry<Query>(Table(player), 0x3c)(player);
        wheel = Entry<QueryByte>(Table(controller), 0xc)(controller) != 0 ? 1 : 0;
    }
    *reinterpret_cast<volatile unsigned char*>(&playerWord) = wheel;
    const unsigned port = Entry<QueryPort>(Table(player), 0x34)(player);
    actions.SetPort(static_cast<int>(port));
    const unsigned capturedWheel = playerWord;
    void* const settings = Entry<Query>(Table(player), 0x14)(player);
    const unsigned config = CodeAt<ControllerAttributes>(0x0056d4b0u)(settings, 0u,
        static_cast<unsigned char>(capturedWheel));
    actions.SetConfig(config, reinterpret_cast<const char*>(NFS_AT(rdata_008A0EC4)));
    while (!actions.IsEmpty()) {
        // The physical GetAction publishes through the original player word.
        CodeAt<GetAction>(0x00633dc0u)(&actions, &playerWord);
        auto* const action = reinterpret_cast<const volatile message::ActionQueue::Slot*>(playerWord);
        if (action != nullptr && action->kind == 0x32u &&
            CodeAt<QueryByte>(0x00735620u)(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))) == 0) {
            void* const target = Global<void*>(::nfs::sim::CinematicDirectorAddress());
            if (target != nullptr) Entry<Call>(Table(target), 0x2c)(target);
        }
        actions.Advance();
    }
}
bool NISActivity::OnTask(void* task, float dt) {
    unsigned word;
    std::memcpy(&word, &dt, sizeof(word));
    return OnTaskArguments(task, word);
}
bool NISActivity::OnTaskArguments(void* incomingTask, const volatile unsigned& dtWord) {
    if (incomingTask != task) return false;
    void* player = nullptr;
    if (Global<volatile unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        void* const list = Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        player = *reinterpret_cast<void** volatile*>(list);
    }
    HandleInput(player);
    switch (sceneState) {
    case 3:
        if (ready != 0 && suppressPlayback == 0 && static_cast<int>(loadingFrames) > 30) {
            Begin();
            return true;
        }
        loadingFrames = loadingFrames + 1u;
        if (void* const scene = animation) static_cast<anim::CAnimScene*>(scene)->UpdateTime(0u);
        break;
    case 5: {
        unsigned step = dtWord;
        UpdatePlayingArgument(step);
        break;
    }
    case 7: {
        Global<volatile unsigned char>(NFS_AT(bss_00925854)) = 0;
        void* const face = &activity.activityInterface;
        Entry<Call>(Table(face), 4)(face);
        break;
    }
    }
    return true;
}
}  // namespace nfs::nis
