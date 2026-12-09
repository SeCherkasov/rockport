#if defined(__x86_64__)
#include "game/sim/scheduler.h"
#include "game/sim/system_publication.h"
#include "game/sim/clock.h"
#include "game/time/published_clock_ticks.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/runtime/frame.h"
#include <bit>
#include <cstdint>
#include <new>

namespace nfs::sim {
namespace {
template<class Real, class Integer>
Real ScaleCounter(Integer value, float factor, float binaryScale) {
    if constexpr (sizeof(Real) == sizeof(float)) {
        // Both factors have significand 0x83126f. FILD loads the entire
        // integer before x87 rounds its product to PC24. Round the exact
        // 56-bit integer product once, then apply the exact power of two.
        // A double product followed by float can round twice at midpoints.
        const std::int64_t product = std::int64_t(value) * 0x83126f;
        return static_cast<float>(product) * binaryScale;
    } else {
        return Real(value) * factor;
    }
}
}  // namespace
Scheduler* publishedScheduler = nullptr;
Scheduler* CurrentScheduler() { return ReadPublishedScheduler(); }
void SchedulerWorkerList::Append(NativeSchedulerWorker* worker) {
    auto* const node = new SchedulerWorkerNode{sentinel, sentinel->previous, worker};
    sentinel->previous->next = node;
    sentinel->previous = node;
    ++size;
}
void SchedulerWorkerList::Erase(SchedulerWorkerNode* node) {
    node->previous->next = node->next;
    node->next->previous = node->previous;
    delete node;
    --size;
}
Scheduler* Scheduler::Construct(void* storage, unsigned stepBits,
                                const NativeSchedulerServices& bindings) {
    auto* const self = ::new (storage) Scheduler{};
    self->services = &bindings;
    self->step = std::bit_cast<float>(stepBits);
    auto* const list = new SchedulerWorkerList{};
    SchedulerWorkerNode* head;
    try { head = new SchedulerWorkerNode; }
    catch (...) { delete list; throw; }
    head->next = head;
    head->previous = head;
    head->worker = nullptr;
    list->sentinel = head;
    self->taskList = list;
    // Completed siblings are deliberately not unwound if a later constructor
    // throws, matching the owner's legacy cleanup credits.
    self->workers[0] = self->services->createWorker(1, 0);
    self->workers[1] = self->services->createWorker(1, 1);
    self->taskList->Append(self->workers[1]);
    self->workers[2] = self->services->createWorker(2, 2);
    self->taskList->Append(self->workers[2]);
    self->workers[3] = self->services->createWorker(4, 3);
    self->taskList->Append(self->workers[3]);
    return self;
}
void Scheduler::Create(unsigned bits, const NativeSchedulerServices& bindings) {
    if (CurrentScheduler() != nullptr) return;
    void* const storage = ::operator new(sizeof(Scheduler));
    try { SchedulerPublication() = Construct(storage, bits, bindings); }
    catch (...) { ::operator delete(storage); throw; }
}
void Scheduler::Destroy() {
    auto* const state = static_cast<volatile Scheduler*>(this);
    NativeSchedulerWorker* const frame = state->workers[0];
    if (frame != nullptr) frame->destroy(frame, 1u);
    auto* node = state->taskList->sentinel->next;
    if (node != state->taskList->sentinel) {
        do {
            NativeSchedulerWorker* const worker = node->worker;
            node = node->next;
            if (worker != nullptr) worker->destroy(worker, 1u);
            if (node == state->taskList->sentinel) break;
        } while (true);
    }
    SchedulerWorkerList* const list = state->taskList;
    if (list != nullptr) {
        while (list->sentinel->next != list->sentinel) list->Erase(list->sentinel->next);
        delete list->sentinel;
        delete list;
    }
}
void Scheduler::Shutdown() {
    Scheduler* const self = CurrentScheduler();
    if (self != nullptr) {
        self->Destroy();
        ::operator delete(self);
    }
    SchedulerPublication() = nullptr;
}
unsigned Scheduler::ReadStamp() {
    if (services->onlineMode() != 5u) return std::bit_cast<unsigned>(copy::publishedWallClockTicks);
    const unsigned ticks = services->networkElapsed();
    return math::WithPrecision([&]<class Real> {
        const Real scaled = ScaleCounter<Real>(ticks, 0.001f,
            std::bit_cast<float>(0x2f000000u)) * 4000.0f + 0.5f;
        const int result = math::IntegerConversion::ToInt32(scaled);
        if (services->networkStateAllows() == 0u) {
            const Real now = Real(SimulationClock::ElapsedSeconds()) * 4000.0f + 0.5f;
            stamp = static_cast<unsigned>(math::IntegerConversion::ToInt32(now));
        }
        return static_cast<unsigned>(result);
    });
}
void Scheduler::ResetClock(unsigned source) {
    elapsed = 0.0f;
    tick = 0;
    stamp = source;
    carry = 0.0f;
}
void Scheduler::SetStep(float seconds) {
    math::WithPrecision([&]<class Real> {
        carry = static_cast<float>(Real(carry) * step / seconds);
    });
    step = seconds;
}
unsigned Scheduler::AccumulateFrame(float frameElapsed) {
    return math::WithPrecision([&]<class Real> {
        const float delta = frameElapsed > 0.0f ? frameElapsed : 0.0f;
        elapsed = static_cast<float>(Real(delta) + elapsed);
        const Real total = Real(delta) / step + carry;
        const unsigned count = static_cast<unsigned>(math::IntegerConversion::ToInt32(total));
        static_cast<volatile Scheduler*>(this)->carry = static_cast<float>(total - Real(count));
        return count;
    });
}
unsigned Scheduler::OfflineFrameSteps(float frameElapsed) {
    float animationSeconds;
    return OfflineFrameSteps(frameElapsed, animationSeconds);
}
unsigned Scheduler::OfflineFrameSteps(float frameElapsed, float& animationSeconds) {
    const unsigned requested = AccumulateFrame(frameElapsed);
    // 642F43 returns the requested span even when Run clamps the worker budget.
    animationSeconds = math::WithPrecision([&]<class Real> {
        return static_cast<float>(Real(requested) * step);
    });
    const unsigned limit = game::SimulationCatchUpLimit(step, 6u);
    return requested < limit ? requested : limit;
}
unsigned Scheduler::OfflineFrameStepsAt(unsigned now, float& animationSeconds) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const Real wide = ScaleCounter<Real>(std::bit_cast<int>(now - stamp),
            0.00025f, std::bit_cast<float>(0x2e000000u));
        volatile float slot = static_cast<float>(wide);
        stamp = now;
        if(wide < Real(0.0f)){animationSeconds=0.0f;return 0;}
        return OfflineFrameSteps(slot,animationSeconds);
    });
}
math::Calculation Scheduler::Advance(bool forceFourSteps) {
    const unsigned now = ReadStamp();
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real wide = ScaleCounter<Real>(std::bit_cast<int>(now - stamp),
            0.00025f, std::bit_cast<float>(0x2e000000u));
        volatile float slot = static_cast<float>(wide);
        if (wide < Real(0.0f)) { stamp = now; return 0.0f; }
        const float frameElapsed = slot;
        stamp = now;
        unsigned count = AccumulateFrame(frameElapsed);
        if (forceFourSteps) { count = 4u; carry = 0.0f; }
        Run(count);
        return math::WithPrecision([&]<class FinalReal>() -> math::Calculation {
            return FinalReal(count) * static_cast<volatile Scheduler*>(this)->step;
        });
    });
}
void Scheduler::RunWorkers(unsigned phase) {
    auto* const state = static_cast<volatile Scheduler*>(this);
    auto* const sentinel = state->taskList->sentinel;
    auto* node = sentinel->next;
    if (node == sentinel) return;
    do {
        NativeSchedulerWorker* const worker = static_cast<volatile SchedulerWorkerNode*>(node)->worker;
        const unsigned currentTick = state->tick;
        worker->runPhase(worker, currentTick, phase);
        auto* const list = state->taskList;
        node = static_cast<volatile SchedulerWorkerNode*>(node)->next;
        if (node == list->sentinel) return;
    } while (true);
}
unsigned Scheduler::LimitCatchUp(unsigned requested) {
    unsigned count = requested;
    if (singleStep != 0u && count != 0u) count = 1u;
    const unsigned cap = game::SimulationCatchUpLimit(step,
        services->reducedCatchUpBudget() == 0u ? 6u : 2u);
    if (services->onlineMode() != 5u && count > cap) count = cap;
    return count;
}
void Scheduler::RunFixedStep() {
    for (unsigned phase = 0; phase < 8; ++phase) RunWorkers(phase);
    services->drainEvents();
    auto* const state = static_cast<volatile Scheduler*>(this);
    state->tick = state->tick + 1u;
}
void Scheduler::FinishFrame() {
    if (services->onlineMode() == 5u) services->relayIfPending();
    for (unsigned phase = 0; phase < 8; ++phase) {
        NativeSchedulerWorker* const worker = static_cast<volatile Scheduler*>(this)->workers[0];
        worker->runPhase(worker, 0u, phase);
    }
    services->drainEvents();
}
void Scheduler::Run(unsigned steps) {
    for (unsigned remaining = LimitCatchUp(steps); remaining != 0u; --remaining) RunFixedStep();
    FinishFrame();
}
}  // namespace nfs::sim
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/containers/linked_list.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/sim/clock.h"
#include "game/sim/scheduler.h"
#include "game/sim/system_publication.h"
#include "game/sim/schedule.h"
#include "game/message/events/arena.h"
#include "core/x87.h"
#include "game/runtime/frame_time.h"
#include "game/runtime/frame.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include <new>
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::sim {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

constexpr unsigned kWorkerBytes = sizeof(Schedule);
constexpr unsigned kHeadBytes = sizeof(SchedulerWorkerList);

// One worker: the pool block, the base constructor, and the table that tells
// this one from its three siblings.
Schedule* MakeWorker(int count, unsigned table) {
    struct Creation {
        int count;
        unsigned table;
        Schedule* worker = nullptr;
        volatile bool cleanup = false;
    } creation{count, table};
    // EH states1..4 of6482d0 own only the current raw 0x2c allocation.
    // Once the worker constructor returns, no completed sibling is unwound.
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Creation*>(payload);
            state.worker = static_cast<Schedule*>(memory::FastMemAlloc(
                memory::kFastMem, kWorkerBytes, nullptr));
            state.cleanup = true;
            if (state.worker != nullptr) {
                Schedule::Construct(state.worker, state.count);
                static_cast<volatile Schedule*>(state.worker)->vtable = state.table;
            }
            state.cleanup = false;
        },
        [](void* payload) {
            auto& state = *static_cast<Creation*>(payload);
            if (state.cleanup && state.worker != nullptr) {
                state.cleanup = false;
                memory::FastMemFree(memory::kFastMem, state.worker,
                                    kWorkerBytes, nullptr);
            }
        }, &creation);
    return creation.worker;
}

}  // namespace

void Scheduler::AppendWorker(Schedule* worker) {
    auto* const list = static_cast<volatile Scheduler*>(this)->taskList;
    // These append calls retain native EH state=-1: no node rollback credit.
    list->Append(&worker);
}

Scheduler* Scheduler::Construct(void* self, unsigned stepBits) {
    auto* const scheduler = ::new (self) Scheduler;
    scheduler->workers[0] = nullptr;
    scheduler->workers[1] = nullptr;
    scheduler->workers[2] = nullptr;
    scheduler->workers[3] = nullptr;
    scheduler->stamp = 0u;
    scheduler->elapsed = 0u;
    scheduler->carry = 0u;
    __builtin_memcpy(&scheduler->step, &stepBits, sizeof(stepBits));
    scheduler->singleStep = 0u;
    scheduler->unk_25 = 0u;
    scheduler->tick = 0u;

    struct ListCreation {
        SchedulerWorkerList* volatile list = nullptr;
        volatile bool cleanup = false;
    } creation;
    // State0->funclet879f00 frees the raw head only if sentinel creation
    // fails. It is disarmed before publishing taskList or building workers.
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<ListCreation*>(payload);
            state.list = static_cast<SchedulerWorkerList*>(memory::FastMemAlloc(
                memory::kFastMem, kHeadBytes, nullptr));
            state.cleanup = true;
            if (state.list != nullptr) {
                state.list->Initialize();
            }
            state.cleanup = false;
        },
        [](void* payload) {
            auto& state = *static_cast<ListCreation*>(payload);
            if (state.cleanup && state.list != nullptr) {
                state.cleanup = false;
                memory::FastMemFree(memory::kFastMem, state.list,
                                    kHeadBytes, nullptr);
            }
        }, &creation);
    scheduler->taskList = creation.list;

    scheduler->workers[0] = MakeWorker(1, NFS_AT(rdata_008A7F30, 0x20));

    Schedule* const second = MakeWorker(1, NFS_AT(rdata_008A7F30, 0x8));
    scheduler->workers[1] = second;
    scheduler->AppendWorker(second);

    Schedule* const third = MakeWorker(2, NFS_AT(rdata_008A7F30, 0x10));
    scheduler->workers[2] = third;
    scheduler->AppendWorker(third);

    Schedule* const fourth = MakeWorker(4, NFS_AT(rdata_008A7F30, 0x18));
    scheduler->workers[3] = fourth;
    scheduler->AppendWorker(fourth);

    return scheduler;
}

}  // namespace nfs::sim


namespace nfs::race { unsigned NFS_THISCALL Elapsed_735840(void*); void NFS_THISCALL RelayIfPending_7356a0(void*); }
namespace nfs::world { unsigned char NFS_THISCALL StateAllows_734fe0(void*); }
namespace nfs::sim {
namespace {
// Each worker borrows destruction and phase callbacks from its two-slot table.
// The scheduler owns the worker ring; dispatch does not retain a table or callback
// across phases, since a callback may replace either one.
using WorkerDelete = void* NFS_THISCALL(Schedule*, unsigned);
using WorkerPhase = void NFS_THISCALL(Schedule*, unsigned, unsigned);
struct __attribute__((may_alias)) WorkerCallbacks {
    WorkerDelete* deleteStorage;
    WorkerPhase* runPhase;
};
static_assert(sizeof(WorkerCallbacks) == 8);
static_assert(offsetof(WorkerCallbacks, deleteStorage) == 0);
static_assert(offsetof(WorkerCallbacks, runPhase) == 4);

void DestroyWorker(Schedule* worker) {
    const unsigned address = static_cast<volatile Schedule*>(worker)->vtable;
    auto* const table = reinterpret_cast<volatile WorkerCallbacks*>(address);
    WorkerDelete* const deleteStorage = table->deleteStorage;
    deleteStorage(worker, 1u);
}

void DispatchWorkerPhase(Schedule* worker, unsigned tick, unsigned phase) {
    const unsigned address = static_cast<volatile Schedule*>(worker)->vtable;
    auto* const table = reinterpret_cast<volatile WorkerCallbacks*>(address);
    WorkerPhase* const runPhase = table->runPhase;
    runPhase(worker, tick, phase);
}
}
Scheduler* CurrentScheduler() { return SchedulerPublication(); }
void Scheduler::Create(unsigned stepBits) {
    if (CurrentScheduler() != nullptr) return;
    struct Creation { unsigned stepBits; Scheduler* storage = nullptr; volatile bool cleanup = false; } operation{stepBits};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Creation*>(payload);
            operation.storage = static_cast<Scheduler*>(memory::runtime::Allocate(sizeof(Scheduler)));
            if (operation.storage != nullptr) {
                operation.cleanup = true;
                auto* const scheduler = Construct(operation.storage, operation.stepBits);
                SchedulerPublication() = scheduler;
                operation.cleanup = false;
            } else {
                SchedulerPublication() = nullptr;
            }
        },
        [](void* payload) {
            auto& operation = *static_cast<Creation*>(payload);
            if (operation.cleanup) { operation.cleanup = false; memory::runtime::Release(operation.storage); }
        }, &operation);
}
void Scheduler::Destroy() {
    auto* const state = static_cast<volatile Scheduler*>(this);
    Schedule* const frameWorker = state->workers[0];
    if (frameWorker != nullptr) DestroyWorker(frameWorker);

    auto* const initialList = state->taskList;
    auto* const sentinel =
        static_cast<volatile SchedulerWorkerList*>(initialList)->sentinel;
    auto* node = static_cast<volatile SchedulerWorkerNode*>(sentinel)->next;
    if (node != sentinel) {
        do {
            Schedule* const worker =
                static_cast<volatile SchedulerWorkerNode*>(node)->worker;
            // 646967 captures next before destruction; only the sentinel is
            // read again afterwards. Do not replace this with RunWorkers.
            node = static_cast<volatile SchedulerWorkerNode*>(node)->next;
            if (worker != nullptr) DestroyWorker(worker);
            auto* const currentList = state->taskList;
            auto* const currentSentinel =
                static_cast<volatile SchedulerWorkerList*>(currentList)->sentinel;
            if (node == currentSentinel) break;
        } while (true);
    }

    SchedulerWorkerList* const list = state->taskList;
    if (list != nullptr) {
        reinterpret_cast<containers::NodeList*>(list)->DestroyValueStorage();
        memory::FastMemFree(memory::kFastMem, list,
                            sizeof(SchedulerWorkerList), nullptr);
    }
}

void Scheduler::Shutdown() {
    // Keep the original singleton snapshot until both operations complete.
    // A callback may publish a different singleton; shutdown still clears it.
    Scheduler* const scheduler = CurrentScheduler();
    if (scheduler != nullptr) {
        scheduler->Destroy();
        memory::runtime::Release(scheduler);
    }
    SchedulerPublication() = nullptr;
}

unsigned Scheduler::ReadStamp() {
    if (static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_00)) != 5) {
        return Global<unsigned>(NFS_AT(publishedWallClockTicks));
    }
    const unsigned ticks = race::Elapsed_735840(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
    const long double scaled = static_cast<long double>(ticks) *
                                   NFS_OBJ(earlySharedFloat0p001) *
                                   NFS_OBJ(sharedFloat4000) +
                               NFS_OBJ(sharedGeneralHalf);
    const int result = ::nfs::math::IntegerConversion::ToInt32(scaled);
    if (world::StateAllows_734fe0(
            NFS_OBJ(onlineManagerStorage, .field_04)) == 0) {
        const long double now =
            ::nfs::sim::SimulationClock::ElapsedSeconds() *
                NFS_OBJ(sharedFloat4000) +
            NFS_OBJ(sharedGeneralHalf);
        stamp = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(now));
    }
    return static_cast<unsigned>(result);
}
void Scheduler::ResetClock(unsigned source) {
    elapsed = 0.0f;
    tick = 0;
    stamp = source;
    carry = 0.0f;
}
void Scheduler::SetStep(float seconds) {
    // carry counts fractional steps. Preserve its elapsed seconds, including
    // the signed rounding residual, without resetting worker phases or clocks.
    carry = static_cast<float>(static_cast<long double>(carry) * step / seconds);
    step = seconds;
}
unsigned Scheduler::AccumulateFrame(float frameElapsed) {
    const float delta = frameElapsed > NFS_OBJ(sharedFloatZero)
                           ? frameElapsed
                           : NFS_OBJ(sharedFloatZero);
    elapsed = static_cast<float>(static_cast<long double>(delta) + elapsed);
    // Keep the division and the residual in x87 precision. Only the two owner
    // fields below are rounded to float; the integer conversion consumes total.
    const long double total = static_cast<long double>(delta) / step + carry;
    const unsigned count = static_cast<unsigned>(
        ::nfs::math::IntegerConversion::ToInt32(total));
    // 642f28 rounds and publishes the residual even when Advance immediately
    // replaces it with zero in forced-four mode. Keep that x87 operation live.
    static_cast<volatile Scheduler*>(this)->carry =
        static_cast<float>(total - static_cast<long double>(count));
    return count;
}

long double Scheduler::Advance(bool forceFourSteps) {
    const unsigned now = ReadStamp();
    const long double wide =
        static_cast<long double>(static_cast<int>(now - stamp)) *
        NFS_OBJ(sharedQuarterMillisecond);
    volatile float slot = static_cast<float>(wide);
    // 642e88 stores the float before comparing the still-wide value.
    if (wide < NFS_OBJ(sharedFloatZero)) {
        stamp = now;
        return NFS_OBJ(sharedFloatZero);
    }
    const float frameElapsed = slot;
    // ZPatchMW 0x00642EAF: omit only the pre-tick sleep; retain full-speed semantics.
    stamp = now;
    unsigned requestedSteps = AccumulateFrame(frameElapsed);
    if (forceFourSteps) {
        requestedSteps = 4u;
        carry = 0.0f;
    }
    Run(requestedSteps);
    // Run can clamp its own budget and callbacks can change step. The return
    // uses the admitted count and the owner's fresh step, as at 642f43..642f55.
    return static_cast<long double>(requestedSteps) *
           static_cast<volatile Scheduler*>(this)->step;
}
void Scheduler::RunWorkers(unsigned phase) {
    auto* const initialList = static_cast<volatile Scheduler*>(this)->taskList;
    auto* const sentinel =
        static_cast<volatile SchedulerWorkerList*>(initialList)->sentinel;
    auto* node = static_cast<volatile SchedulerWorkerNode*>(sentinel)->next;
    if (node == sentinel) return;
    do {
        auto* const worker =
            static_cast<volatile SchedulerWorkerNode*>(node)->worker;
        const unsigned currentTick = static_cast<volatile Scheduler*>(this)->tick;
        DispatchWorkerPhase(worker, currentTick, phase);
        auto* const list = static_cast<volatile Scheduler*>(this)->taskList;
        node = static_cast<volatile SchedulerWorkerNode*>(node)->next;
        auto* const currentSentinel =
            static_cast<volatile SchedulerWorkerList*>(list)->sentinel;
        if (node == currentSentinel) return;
    } while (true);
}
unsigned Scheduler::LimitCatchUp(unsigned requestedSteps) {
    unsigned count = requestedSteps;
    if (singleStep != 0u && count != 0u) {
        count = 1u;
    }
    const unsigned cap = ::nfs::game::SimulationCatchUpLimit(
        step,
        Global<unsigned char>(NFS_AT(bss_009203AC)) == 0u ? 6u : 2u);
    if (NFS_OBJ(onlineManagerStorage, .field_00) != 5u && count > cap) {
        count = cap;
    }
    return count;
}

void Scheduler::RunFixedStep() {
    for (unsigned phase = 0; phase < kPhaseCount; ++phase) {
        RunWorkers(phase);
    }
    message::EventArena::Drain();
    auto* const state = static_cast<volatile Scheduler*>(this);
    state->tick = state->tick + 1u;
}

void Scheduler::FinishFrame() {
    if (NFS_OBJ(onlineManagerStorage, .field_00) == 5u) {
        race::RelayIfPending_7356a0(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
    }
    for (unsigned phase = 0; phase < kPhaseCount; ++phase) {
        auto* const owner = static_cast<volatile Scheduler*>(this)->workers[0];
        DispatchWorkerPhase(owner, 0u, phase);
    }
    message::EventArena::Drain();
}

void Scheduler::Run(unsigned steps) {
    // The budget belongs to this invocation. Worker callbacks may mutate the
    // scheduler, but do not re-admit or rebalance the remaining fixed steps.
    for (unsigned remaining = LimitCatchUp(steps); remaining != 0u; --remaining) {
        RunFixedStep();
    }
    FinishFrame();
}
}
namespace nfs::dead {
void* NFS_THISCALL Construct_6482d0(void* self, void* step) {
    return sim::Scheduler::Construct(self, reinterpret_cast<unsigned>(step));
}
void Create_6484e0(unsigned step) { sim::Scheduler::Create(step); }
void NFS_THISCALL Run_642db0(void* self, unsigned steps) { static_cast<sim::Scheduler*>(self)->Run(steps); }
}
namespace nfs::init {
void NFS_THISCALL Destroy_646940(void* self) {
    static_cast<sim::Scheduler*>(self)->Destroy();
}
unsigned* NFS_THISCALL Stamp_6277d0(void* self, unsigned* out) { *out = static_cast<sim::Scheduler*>(self)->ReadStamp(); return out; }
long double NFS_THISCALL Advance_642e60(void* self, bool once) { return static_cast<sim::Scheduler*>(self)->Advance(once); }
}
namespace nfs::world {
unsigned NFS_THISCALL Reset14_627860(void* self, void* source) { static_cast<sim::Scheduler*>(self)->ResetClock(reinterpret_cast<unsigned>(source)); return 0; }
}
NFS_BIND_CODE(0x006482d0, nfs::dead::Construct_6482d0);
NFS_DIAGNOSTIC_CODE(0x006482d0, nfs::dead::Construct_6482d0);
NFS_BIND_CODE(0x006484e0, nfs::dead::Create_6484e0);
NFS_DIAGNOSTIC_CODE(0x006484e0, nfs::dead::Create_6484e0);
NFS_BIND_CODE(0x00642db0, nfs::dead::Run_642db0);
NFS_DIAGNOSTIC_CODE(0x00642db0, nfs::dead::Run_642db0);
NFS_BIND_CODE(0x006277d0, nfs::init::Stamp_6277d0);
NFS_DIAGNOSTIC_CODE(0x006277d0, nfs::init::Stamp_6277d0);
NFS_BIND_CODE(0x00642e60, nfs::init::Advance_642e60);
NFS_DIAGNOSTIC_CODE(0x00642e60, nfs::init::Advance_642e60);
NFS_BIND_CODE(0x00627860, nfs::world::Reset14_627860);
NFS_DIAGNOSTIC_CODE(0x00627860, nfs::world::Reset14_627860);

NFS_BIND_CODE(0x00646940, nfs::init::Destroy_646940);
NFS_DIAGNOSTIC_CODE(0x00646940, nfs::init::Destroy_646940);
NFS_BIND_CODE(0x00647420, nfs::sim::Scheduler::Shutdown);
NFS_DIAGNOSTIC_CODE(0x00647420, nfs::sim::Scheduler::Shutdown);
#endif
