#include "game/render/resources/render_resource_fixups.h"
#include "game/init/game_frame_pump.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/render/scene/frame_renderer.h"
#include "game/time/clock.h"
#include "game/runtime/frame_timing_numeric.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void FixUpTables_4facb0();
void UpdateLightTextures_505350();
}

namespace nfs::init {
namespace {
template<class T> volatile T& State(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}


#define FRAME_X87 "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
}  // namespace

unsigned GameFramePump::Present() {
    const int holdoff = State<int>(NFS_AT(bss_00925850));
    if (holdoff > 0) {
        const unsigned remaining = static_cast<unsigned>(holdoff) - 1u;
        State<unsigned>(NFS_AT(bss_00925850)) = remaining;
        return remaining;
    }

    State<unsigned>(NFS_AT(bss_00925830)) =
        State<unsigned>(NFS_AT(bss_00925834));
    State<unsigned>(NFS_AT(bss_00925834)) = time::ReadTicker();
    State<unsigned>(NFS_AT(bss_00925828)) = time::ReadTicker();
    render::FrameRenderer::RenderFrame();
    return CommitFrame(time::ReadTicker());
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned GameFramePump::CommitFrame(unsigned finishedAt) {
    return game::CommitPresentedFrame(State<unsigned>(NFS_AT(bss_0092582C)),
                                      State<float>(NFS_AT(bss_009B0988)), finishedAt);
}

__attribute__((naked, noipa))
unsigned GameFramePump::PollIdle() {
    // No native stack arguments. Borrow the incoming full EAX privately so
    // the native paused branch can replace AL without clearing its high bits.
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[service]\n\tlea 4(%%esp), %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        : : [service] "i"(&GameFramePump::ServiceIdle) : "memory");
}

__attribute__((noipa))
unsigned GameFramePump::ServiceIdle(unsigned incomingEax) {
    const volatile auto& maintenanceGate = world::TrackLoadingMaintenanceGate();
    const unsigned paused = maintenanceGate;
    if (paused != 0) return (incomingEax & 0xffffff00u) | paused;

    // Keep the ticker call even though this branch discards both words.
    time::bGetTicker();
    if (static_cast<volatile unsigned&>(::nfs::render::RenderResourceFixups::TextureBindingsDirty()) != 0)
        render::UpdateLightTextures_505350();
    return FixupIdle();
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned GameFramePump::FixupIdle() {
    const volatile unsigned anchor = 0;
    unsigned rawResult;
    // Existing void API does not describe EAX. Capture the actual tail result
    // at this immediate boundary instead of inventing a mismatched signature.
    asm volatile("lea %[anchor], %%eax\n\tcall %P[fixup]"
        : "=a"(rawResult)
        : [anchor] "m"(anchor), [fixup] "i"(&render::FixUpTables_4facb0)
        : "ecx", "edx", "cc", "memory", FRAME_X87);
    return rawResult;
}
}  // namespace nfs::init

NFS_BIND_CODE(0x0064A7C0, nfs::init::GameFramePump::Present);
NFS_DIAGNOSTIC_CODE(0x0064A7C0, nfs::init::GameFramePump::Present);
NFS_BIND_CODE(0x0064AB60, nfs::init::GameFramePump::PollIdle);
NFS_DIAGNOSTIC_CODE(0x0064AB60, nfs::init::GameFramePump::PollIdle);
