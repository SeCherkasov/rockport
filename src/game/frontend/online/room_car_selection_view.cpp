#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/online/room_car_selection_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib { bool BlendJunkmanTuning_67c570(void* handle, float* out); }

namespace nfs::frontend {
using namespace room_car_detail;
namespace {
using Configure = void NFS_THISCALL(void*, const char*, const char*, unsigned,
                                     unsigned, unsigned, unsigned, unsigned, unsigned);
void ConfigureStat(TwoStageSlider* slider, unsigned table, const char* package, const char* name) {
    auto* const target = *reinterpret_cast<Configure* volatile*>(table + 0x28);
    target(slider, package, name, 0, 0x3f800000u, 0, 0, 0, 0x43200000u);
}
struct TuningState {
    OnlineRoomCarSelection* screen;
    void* record;
    unsigned instance[5];
    bool active;
};
void ReleaseTuning(void* payload) {
    auto& state = *static_cast<TuningState*>(payload);
    if (state.active) {
        state.active = false;
        ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(state.instance));
    }
}

// The instance argument remains pending while RecordAt performs its lookup.
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
void ApplyCustomization(void* database, unsigned custom, void* instance) {
    asm volatile("" : : "r"(__builtin_frame_address(0)) : "memory");
    asm volatile(
        "push %[instance]\n\t"
        "mov %[database], %%ecx\n\t"
        "push %[custom]\n\t"
        "call %P[record]\n\t"
        "mov %%eax, %%ecx\n\t"
        "call " NFS_ASM_CODE(5698064) "\n\t"
        :
        : [instance] "m"(instance), [database] "m"(database), [custom] "m"(custom),
          [record] "i"(&RecordAt_56f100)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Reuse the pending Blend arguments as the three raw tuning words. The
// seven-word panel packet is retired together, as at 523A44..523A84.
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
void BlendAndPublish(OnlineRoomCarSelection* screen, void* instance, unsigned* tuning) {
    asm volatile("" : : "r"(__builtin_frame_address(0)) : "memory");
    asm volatile(
        "push %%edi\n\t"
        "push %%esi\n\t"
        "call %P[blend]\n\t"
        "mov 0(%%edi), %%edx\n\t"
        "mov 0x10(%%ebx), %%eax\n\t"
        "push %%ecx\n\t"
        "mov %%esp, %%ecx\n\t"
        "mov %%edx, 0(%%ecx)\n\t"
        "mov 4(%%edi), %%edx\n\t"
        "mov %%edx, 4(%%ecx)\n\t"
        "mov 8(%%edi), %%edx\n\t"
        "mov %%edx, 8(%%ecx)\n\t"
        "lea 0x18c(%%ebx), %%edx\n\t"
        "push %%edx\n\t"
        "lea 0x104(%%ebx), %%edx\n\t"
        "push %%edx\n\t"
        "lea 0x148(%%ebx), %%edx\n\t"
        "push %%edx\n\t"
        "push %%eax\n\t"
        "call " NFS_ASM_CODE(5322848) "\n\t"
        "add $28, %%esp\n\t"
        :
        : "b"(screen), "S"(instance), "D"(tuning),
          [blend] "i"(&attrib::BlendJunkmanTuning_67c570)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void PresentTuning(void* payload) {
    auto& state = *static_cast<TuningState*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(screen);
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(state.instance), At<unsigned>(state.record, 8));
    state.active = true;
    const unsigned custom = At<unsigned char>(state.record, 0x10);
    if (custom != 0xff) ApplyCustomization(fields->database, custom, state.instance);
    unsigned tuning[3] = {0, 0, 0};
    BlendAndPublish(screen, state.instance, tuning);
    ReleaseTuning(&state);
}
} // namespace

void OnlineRoomCarSelection::InitializeStatistics(const volatile StatisticsArguments& arguments) {
    TwoStageSlider* const second = arguments.second;
    const unsigned secondTable = static_cast<volatile TwoStageSlider*>(second)->control.table;
    const char* const package = arguments.package;
    ConfigureStat(second, secondTable, package, reinterpret_cast<const char*>(NFS_AT(rdata_0089B310)));
    TwoStageSlider* const first = arguments.first;
    const unsigned firstTable = static_cast<volatile TwoStageSlider*>(first)->control.table;
    ConfigureStat(first, firstTable, package, reinterpret_cast<const char*>(NFS_AT(rdata_0089B304)));
    TwoStageSlider* const third = arguments.third;
    const unsigned thirdTable = static_cast<volatile TwoStageSlider*>(third)->control.table;
    ConfigureStat(third, thirdTable, package, reinterpret_cast<const char*>(NFS_AT(rdata_0089B2F8)));
}

void OnlineRoomCarSelection::RefreshCarLabel() {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    void* const node = Back4(stl::RingNodeAt_45d380(&choices.rows, 1));
    void* const row = Counterpart_592410(&choices, node);
    void* const record = FindRecord_56ecc0(fields->database, fields->selectedPayload);
    if (NameHash_591160(record) != 0x9bb9ccc3u && HasString_56bc00(NameHash_591160(record))) {
        void* const slot = Back4(At<void*>(row, 0xc));
        str::Copy(static_cast<char*>(slot) + 0xc,
                  reinterpret_cast<const char*>(FindOrFallback(NameHash_591160(record))));
        return;
    }
    void* const slot = Back4(At<void*>(row, 0xc));
    str::Copy(static_cast<char*>(slot) + 0xc, reinterpret_cast<const char*>(Attribute_581bf0(record)));
}

void OnlineRoomCarSelection::RefreshStatistics() {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    FindRecord_56ecc0(fields->database, fields->selectedPayload);
    unsigned title = 0;
    switch (fields->categoryMask & 0xffffu) {
    case 1: title = 0xd9d6b954u; break;
    case 2: title = 0xee053562u; break;
    case 4: title = 0x2414de28u; break;
    case 8: title = 0xd8a058f7u; break;
    case 16: title = 0x0d8500c3u; break;
    case 32: title = 0x3ec63978u; break;
    }
    void* const node = Back4(stl::RingNodeAt_45d380(&choices.rows, 0));
    void* const row = Counterpart_592410(&choices, node);
    void* const datum = Back4(At<void*>(row, 0xc));
    str::Copy(static_cast<char*>(datum) + 0xc, reinterpret_cast<const char*>(FindOrFallback(title)));
    TuningState tuning{this, FindRecord_56ecc0(fields->database, fields->selectedPayload), {}, false};
    platform::RunWithRuntimeCleanup(PresentTuning, ReleaseTuning, &tuning);
}

void OnlineRoomCarSelection::RefreshPreview() {
    auto* const fields = static_cast<volatile OnlineRoomCarSelection*>(this);
    unsigned char ride[0x310];
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), ~0u, 0, 0, 0);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(fields->database), fields->selectedPayload,
        0, ride);
    ::nfs::frontend::CarViewer::SetRideInfo(ride, 1, 0);
    RefreshCarLabel();
    RefreshStatistics();
    choices.RefreshLayout(1);
}
} // namespace nfs::frontend
