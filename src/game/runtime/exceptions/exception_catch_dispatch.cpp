#include "game/runtime/exceptions/exception_catch_dispatch.h"
#include "game/runtime/exceptions/exception_catch_object.h"
#include "platform/native_catch_frame.h"
#include "platform/native_frame_unwind.h"

#include <bit>
#include <cstdint>

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) TryBlockStates {
    int firstState;
    unsigned lastState;
};
struct __attribute__((may_alias)) RegistrationState {
    unsigned unk_00[2];
    unsigned state;
};
struct __attribute__((may_alias)) CatchClauseHandler {
    unsigned unk_00[3];
    void* handler;
};
// 0x007CFF7A's handler takes its initial state from the protected frame
// and keeps these four working words in its own native frame.
struct __attribute__((may_alias)) RethrowUnwindStep {
    int parentState;
    void* action;
};
struct __attribute__((may_alias)) RethrowTryBlock {
    int firstState;
    int lastState;
    int lastCatchState;
    unsigned clauseCount;
    void* clauses;
};
struct __attribute__((may_alias)) RethrowFrameMetadata {
    unsigned unk_00[2];
    const RethrowUnwindStep* unwindMap;
    unsigned tryBlockCount;
    const RethrowTryBlock* tryBlocks;
};
struct __attribute__((may_alias)) RethrowSelectionScratch {
    const RethrowUnwindStep* unwindMap;
    int state;
    const RethrowTryBlock* tryBlocks;
    unsigned index;
};
static_assert(sizeof(RethrowUnwindStep) == 8);
static_assert(sizeof(RethrowTryBlock) == 0x14);
static_assert(offsetof(RethrowTryBlock, lastState) == 0x4);
static_assert(offsetof(RethrowTryBlock, lastCatchState) == 0x8);
static_assert(offsetof(RethrowFrameMetadata, unwindMap) == 0x8);
static_assert(offsetof(RethrowFrameMetadata, tryBlockCount) == 0xc);
static_assert(offsetof(RethrowFrameMetadata, tryBlocks) == 0x10);
static_assert(sizeof(RethrowSelectionScratch) == 0x10);
static_assert(offsetof(RethrowSelectionScratch, state) == 0x4);
static_assert(offsetof(RethrowSelectionScratch, tryBlocks) == 0x8);
static_assert(offsetof(RethrowSelectionScratch, index) == 0xc);

static_assert(offsetof(TryBlockStates, lastState) == 4);
static_assert(offsetof(RegistrationState, state) == 8);
static_assert(offsetof(CatchClauseHandler, handler) == 12);

template<class T> volatile T& View(void* storage) {
    return *static_cast<volatile T*>(storage);
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
void ExceptionCatchDispatch::SelectRethrowState(const void* info, const void* registration,
                                                void* scratchWords) {
    const auto& metadata = *static_cast<const volatile RethrowFrameMetadata*>(info);
    const auto& frame = *static_cast<const volatile RegistrationState*>(registration);
    auto& scratch = *static_cast<volatile RethrowSelectionScratch*>(scratchWords);
    scratch.unwindMap = metadata.unwindMap;
    scratch.state = std::bit_cast<int>(static_cast<unsigned>(frame.state));
    scratch.tryBlocks = metadata.tryBlocks;
    scratch.index = 0;

    const auto readEntry = [&scratch] {
        const unsigned index = scratch.index;
        const auto base = reinterpret_cast<std::uintptr_t>(scratch.tryBlocks);
        return reinterpret_cast<const volatile RethrowTryBlock*>(
            base + index * sizeof(RethrowTryBlock));
    };
    for (;;) {
        const unsigned index = scratch.index;
        if (index >= metadata.tryBlockCount) {
            return;
        }
        const auto* first = readEntry();
        const int state = scratch.state;
        if (state > first->lastState) {
            const auto* last = readEntry();
            const int current = scratch.state;
            if (current <= last->lastCatchState) {
                // The native ADD and scaled map addressing both wrap at 32 bits.
                const unsigned next = static_cast<unsigned>(readEntry()->lastState) + 1u;
                scratch.state = std::bit_cast<int>(next);
                const unsigned mapIndex = static_cast<unsigned>(scratch.state);
                const auto base = reinterpret_cast<std::uintptr_t>(scratch.unwindMap);
                const auto* step = reinterpret_cast<const volatile RethrowUnwindStep*>(
                    base + mapIndex * sizeof(RethrowUnwindStep));
                scratch.state = step->parentState;
                return;
            }
        }
        scratch.index = scratch.index + 1u;
    }
}

void ExceptionCatchDispatch::BuildObject(
    volatile CatchDispatchArguments& input, void* establisher) {
    if (input.type != nullptr) {
        void* const type = input.type;
        void* const clause = input.clause;
        void* const exception = input.exception;
        ExceptionCatchObject::Build(exception, establisher, clause, type);
    }
}

void ExceptionCatchDispatch::UnwindNested(
    volatile CatchDispatchArguments& input) {
    if (input.marker == nullptr) {
        void* const exception = input.exception;
        void* const registration = input.registration;
        platform::UnwindNestedCxxFrames(registration, exception);
    } else {
        void* const exception = input.exception;
        void* const marker = input.marker;
        platform::UnwindNestedCxxFrames(marker, exception);
    }
}

void ExceptionCatchDispatch::AdvanceFrameState(
    volatile CatchDispatchArguments& input, void* establisher) {
    const int firstState = View<TryBlockStates>(input.entry).firstState;
    void* const info = input.info;
    void* const dispatcher = input.dispatcher;
    platform::UnwindCxxFrameToState(establisher, dispatcher, info, firstState);

    // The entry and destination homes are fresh after frame unwinding. Native
    // ADD wraps even when the high state holds the signed maximum value.
    const unsigned nextState = View<TryBlockStates>(input.entry).lastState + 1u;
    View<RegistrationState>(input.registration).state = nextState;
}

void* ExceptionCatchDispatch::InvokeHandler(
    volatile CatchDispatchArguments& input, void* establisher) {
    const int depth = input.depth;
    void* const handler = View<CatchClauseHandler>(input.clause).handler;
    void* const info = input.info;
    void* const context = input.context;
    void* const exception = input.exception;
    return platform::RunCxxCatch(exception, establisher, context, info,
                                     handler, depth, 0x100u);
}

__attribute__((noipa, force_align_arg_pointer))
void ExceptionCatchDispatch::DispatchIncoming(
    volatile CatchDispatchArguments* input) {
    void* establisher = input->registration;
    // The native local remains the original registration across all callbacks;
    // later registration homes belong to nested unwind/state/continuation.
    asm volatile("" : "+r"(establisher) : : "memory");
    BuildObject(*input, establisher);
    UnwindNested(*input);
    AdvanceFrameState(*input, establisher);
    void* const continuation = InvokeHandler(*input, establisher);
    if (continuation != nullptr) {
        void* const registration = input->registration;
        platform::ResumeCxxCatchContinuation(continuation, registration);
    }
}
}  // namespace nfs::runtime
