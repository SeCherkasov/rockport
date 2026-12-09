#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/flow/manager.h"
#include "game/sim/cinematic_storage.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/sim/world.h"
#include "game/frontend/garage/garage_car_preview.h"
#include "game/input/feedback/force_feedback_channels.h"
#include "game/frontend/packages/fepackagelist.h"
#include "game/frontend/packages/package_manager.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/input/joy_input.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::frontend {
unsigned BitOfIndex_573020(unsigned index);
void NFS_THISCALL FinishMovieState_542c50(void*);
void NFS_THISCALL UpdateMenuGate_563d10(void*, unsigned token);
void* AcquireSharedRecord_634370();
void SummonChyron_595ed0(unsigned, unsigned, unsigned);
}
namespace nfs::sweep48 { void NFS_THISCALL PushModal_542530(void*, void*, void*, void*); }

namespace nfs::frontend {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* VtableSlot(void* object, unsigned index) { return (*static_cast<void***>(object))[index]; }
using EntryFn = void NFS_THISCALL(void*);
const char* const kUnpluggedScreen = reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089CBF0));
}

void FEManager::Update() {
    ServiceInput();
    CheckControllerConnections();
    if (AdvanceScreens()) return;
    FinishFrame();
}

void FEManager::ServiceInput() {
    void* const gate = NFS_OBJ(bss_0091CB20, .field_00);
    if (gate != nullptr) {
        const int ticks = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(NFS_OBJ(bss_009259BC)) *
            NFS_OBJ(sharedMillisecondsPerSecond));
        UpdateMenuGate_563d10(gate, static_cast<unsigned>(ticks));
    }

    bool reset = false;
    if (::nfs::sim::SimulationWorld::Exists() == 0u) {
        reset = true;
    } else {
        bool ask_global = false;
        if (::nfs::sim::SimulationWorld::Exists() == 0u) {
            ask_global = true;
        } else if (::nfs::sim::SimulationWorld::CurrentState() != 3u) {
            reset = true;
        } else {
            ask_global = true;
        }
        if (ask_global && Global<unsigned>(::nfs::sim::CinematicDirectorAddress()) != 0u) {
            reset = true;
        }
    }
    if (reset) {
        input::ForceFeedbackChannels::StopAllForces();
    }

    JoyInput* const pad = JoyInput::Current();
    if (pad != nullptr) {
        pad->PublishEvents();
    }

}

void FEManager::CheckControllerConnections() {
    int index = 0;
    bool proceed = false;
    while (index < 8) {
        if (unpluggedControllers[index] != 0u) {
            proceed = true;
            break;
        }
        ++index;
    }

    if (proceed &&
        (Global<unsigned>(::nfs::sim::CinematicDirectorAddress()) != 0u ||
         Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player)) != nullptr) &&
        allowControllerPromptsDuringSimulation == 0u) {
        proceed = false;
    }
    if (proceed && controllerPromptsBlocked != 0u) {
        proceed = false;
    }

    if (proceed) {
        const int entries = At<int>(AcquireSharedRecord_634370(), 0x4);
        if (entries > 0) {
            unsigned offset = 0x8u;
            int remaining = entries;
            do {
                void* const record = AcquireSharedRecord_634370();
                void* const entry = At<void*>(record, offset);
                if (entry != nullptr) {
                    reinterpret_cast<EntryFn*>(VtableSlot(entry, 0x1c / 4))(
                        entry);
                }
                offset += 0x4u;
                --remaining;
            } while (remaining != 0);
        }

        void* found;
        if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
            found = FEPackageManager::Current()->FindPackage(kUnpluggedScreen);
        } else {
            found = reinterpret_cast<FEPackageList*>(
                static_cast<unsigned char*>(
                    At<void*>(NFS_OBJ(publishedFrontendController), 0x0)) + 0xd8)->FindByName(
                        kUnpluggedScreen);
        }

        if (found == nullptr) {
            void* const registry = NFS_OBJ(publishedFrontendController);
            const unsigned bit = BitOfIndex_573020(
                static_cast<unsigned>(index));
            sweep48::PushModal_542530(
                registry, const_cast<char*>(kUnpluggedScreen),
                reinterpret_cast<void*>(static_cast<unsigned>(index)),
                reinterpret_cast<void*>(bit));
        }
    }

}

bool FEManager::AdvanceScreens() {
    unsigned flag = 0u;
    if (NFS_OBJ(publishedGameFlow, .state) == 6u &&
        NFS_OBJ(bss_00925970) > NFS_OBJ(sharedFloatZero)) {
        flag = 1u;
    }

    const int step = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(NFS_OBJ(bss_009259BC)) *
        NFS_OBJ(sharedFloat1200));
    FEngine::AdvanceFrame(
        static_cast<FEngine*>(At<void*>(NFS_OBJ(publishedFrontendController), 0x0)), step, flag);

    void* const shell = At<void*>(NFS_OBJ(publishedFrontendController), 0x0);
    if (shell != nullptr && At<unsigned char>(shell, 0x524c) != 0u) {
        FEPackageManager::Current()->NotifyListeners(0xd0678849u);
        return true;
    }
    FEPackageManager::Current()->Tick();

    return false;
}

void FEManager::FinishFrame() {
    if (NFS_OBJ(publishedGameFlow, .state) == 3u) {
        GarageCarPreviewSession::Global().CommitIfReady();
    }

    if (NFS_OBJ(bss_00926140) != 0u && NFS_OBJ(iceManagerStorage, .field_28) <= 0) {
        const unsigned root = reinterpret_cast<unsigned>(
                                  At<void*>(NFS_OBJ(publishedFrontendController), 0x0)) +
                              0xd8u;
        if (root != 0u) {
            void* node = At<void*>(reinterpret_cast<void*>(root), 0xc);
            while (node != nullptr && At<unsigned>(node, 0x20) == 0u) {
                node = At<void*>(node, 0x8);
            }
            static_cast<void>(node);
        }
    }

    void* const movie = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (movie != nullptr) {
        FinishMovieState_542c50(movie);
    }

    if (Global<void*>(NFS_AT(bss_0091CB08)) != nullptr) {
        SummonChyron_595ed0(0u, 0u, 0u);
        NFS_OBJ(bss_0091CB08) = 0u;
        return;
    }

    int countdown = chyronCountdown;
    if (countdown >= 0) {
        --countdown;
        chyronCountdown = countdown;
        if (countdown == 0) {
            SummonChyron_595ed0(0u, 0u, 0u);
        }
    }
}


void NFS_THISCALL StepFrontEnd_5642c0(void* self) { static_cast<FEManager*>(self)->Update(); }
}
NFS_BIND_CODE(0x005642c0, nfs::frontend::StepFrontEnd_5642c0);
NFS_DIAGNOSTIC_CODE(0x005642c0, nfs::frontend::StepFrontEnd_5642c0);
