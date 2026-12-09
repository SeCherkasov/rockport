#include "game/runtime/exceptions/exception_handler_search.h"
#include "game/runtime/exceptions/exception_type_metadata.h"
#include "game/runtime/exceptions/exception_catch_dispatch.h"
#include "game/runtime/thread_exception_handlers.h"
#include "game/runtime/thread_record.h"
#include "core/original.h"
#include "platform/address_access.h"
#include "platform/native_catch_frame.h"
#include "platform/native_exception_translator.h"


namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) ExceptionRecordPrefix {
    unsigned code;
    unsigned unk_04[3];
    unsigned parameterCount;
    unsigned magic;
    void* object;
    void* throwInfo;
};
struct __attribute__((may_alias)) RegistrationPrefix {
    unsigned unk_00[2];
    int state;
};
struct __attribute__((may_alias)) FunctionInfoPrefix {
    unsigned unk_00;
    int stateLimit;
    unsigned unk_08;
    unsigned tryBlockCount;
    void* tryBlocks;
};
struct __attribute__((may_alias)) TryBlock {
    int firstState;
    int lastState;
    int catchEndState;
    int clauseCount;
    void* clauses;
};
struct __attribute__((may_alias)) CatchClause {
    unsigned unk_00;
    void* descriptor;
    unsigned unk_08[2];
};
struct __attribute__((may_alias)) TypeDescriptorPrefix {
    unsigned unk_00[2];
    signed char name[1];
};
struct __attribute__((may_alias)) ThrowInfoPrefix {
    unsigned unk_00[3];
    void* catchableTypes;
};
struct __attribute__((may_alias)) CatchableTypesPrefix {
    int count;
};
static_assert(sizeof(ExceptionRecordPrefix) == 32);
static_assert(offsetof(ExceptionRecordPrefix, parameterCount) == 0x10);
static_assert(offsetof(ExceptionRecordPrefix, magic) == 0x14);
static_assert(offsetof(ExceptionRecordPrefix, throwInfo) == 0x1c);
static_assert(offsetof(RegistrationPrefix, state) == 8);
static_assert(offsetof(FunctionInfoPrefix, stateLimit) == 4);
static_assert(offsetof(FunctionInfoPrefix, tryBlockCount) == 0xc);
static_assert(offsetof(FunctionInfoPrefix, tryBlocks) == 0x10);
static_assert(sizeof(TryBlock) == 20);
static_assert(offsetof(TryBlock, clauseCount) == 12);
static_assert(offsetof(TryBlock, clauses) == 16);
static_assert(sizeof(CatchClause) == 16);
static_assert(offsetof(CatchClause, descriptor) == 4);
static_assert(offsetof(TypeDescriptorPrefix, name) == 8);
static_assert(offsetof(ThrowInfoPrefix, catchableTypes) == 12);

template<class T> volatile T& View(void* storage) {
    return *static_cast<volatile T*>(storage);
}
template<class T> T* Advance(T* storage, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(storage) + bytes);
}
bool IsCpp(void* const volatile& exception) {
    return View<ExceptionRecordPrefix>(exception).code == 0xe06d7363u &&
        View<ExceptionRecordPrefix>(exception).parameterCount == 3u &&
        (View<ExceptionRecordPrefix>(exception).magic == 0x19930520u ||
         View<ExceptionRecordPrefix>(exception).magic == 0x19930521u);
}
volatile ThreadRecord& CurrentThread() {
    return *ThreadRecord::Current();
}

// 0x007C4FC0: walk the try map backwards to the requested nesting depth.
// Native checks the preceding record before accepting the -1 sentinel.
__attribute__((noipa)) unsigned char* FindTryRange(void* info, int depth, int state,
                                                   unsigned& first, unsigned& last) {
    auto& map = View<FunctionInfoPrefix>(info);
    auto* const table = static_cast<unsigned char*>(map.tryBlocks);
    unsigned cursor = map.tryBlockCount;
    unsigned upper = cursor;
    unsigned previous = cursor;
    constexpr unsigned beforeTable = ~0u;
    while (depth >= 0) {
        if (cursor == beforeTable) ThreadExceptionHandlers::Inconsistency();
        --cursor;
        const auto& record = View<TryBlock>(Advance(table, cursor * sizeof(TryBlock)));
        if ((record.lastState < state && state <= record.catchEndState) || cursor == beforeTable) {
            --depth;
            upper = previous;
            previous = cursor;
        }
    }
    ++cursor;
    first = cursor;
    last = upper;
    if (upper > map.tryBlockCount || cursor > upper) ThreadExceptionHandlers::Inconsistency();
    return Advance(table, cursor * sizeof(TryBlock));
}

// Every invocation takes fresh argument homes after the match/translator
// callback, while clause, candidate and entry remain held loop values.
template<class Arguments>
void InvokeCatch(volatile Arguments& input, void* clause, void* candidate,
                 void* entry, unsigned char rethrow) {
    void* const marker = input.marker;
    const int depth = input.depth;
    void* const info = input.info;
    void* const dispatcher = input.dispatcher;
    void* const context = input.context;
    void* const registration = input.registration;
    void* const exception = input.exception;
    ExceptionCatchDispatch::Dispatch(exception, registration, context, dispatcher, info,
                        clause, candidate, entry, depth, marker, rethrow);
}
void* LastClause(void* entry) {
    const unsigned offset =
        (static_cast<unsigned>(View<TryBlock>(entry).clauseCount) - 1u) << 4;
    return Advance(static_cast<unsigned char*>(View<TryBlock>(entry).clauses),
                   offset);
}
}  // namespace

bool ExceptionHandlerSearch::NormalizeRethrow(
    volatile CatchSearchArguments& input, unsigned char& rethrow) {
    if (!IsCpp(input.exception) ||
        View<ExceptionRecordPrefix>(input.exception).throwInfo != nullptr) {
        return true;
    }
    if (CurrentThread().currentCppException == nullptr) {
        return false;
    }
    input.exception = CurrentThread().currentCppException;
    input.context = CurrentThread().currentCppExceptionContext;
    rethrow = 1;
    if (!platform::CanReadAddressRange(input.exception, 1u)) {
        ThreadExceptionHandlers::Inconsistency();
    }
    if (IsCpp(input.exception) &&
        View<ExceptionRecordPrefix>(input.exception).throwInfo == nullptr) {
        ThreadExceptionHandlers::Inconsistency();
    }
    return true;
}

void ExceptionHandlerSearch::SearchCpp(volatile CatchSearchArguments& input,
                                      int state, unsigned char rethrow) {
    unsigned first;
    unsigned last;
    auto* entry = FindTryRange(input.info, input.depth, state, first, last);
    for (; first < last; ++first, entry = Advance(entry, 20u)) {
        if (View<TryBlock>(entry).firstState > state ||
            state > View<TryBlock>(entry).lastState) {
            continue;
        }
        auto* clause = static_cast<unsigned char*>(View<TryBlock>(entry).clauses);
        for (int clauses = View<TryBlock>(entry).clauseCount; clauses > 0;
             --clauses, clause = Advance(clause, 16u)) {
            // Native obtains the held type-cell pointer before separately
            // reloading the exception/throw-info chain for its held count.
            void* types = View<ThrowInfoPrefix>(
                View<ExceptionRecordPrefix>(input.exception).throwInfo).catchableTypes;
            auto* candidateCell = reinterpret_cast<void* volatile*>(
                reinterpret_cast<unsigned>(types) + 4u);
            types = View<ThrowInfoPrefix>(
                View<ExceptionRecordPrefix>(input.exception).throwInfo).catchableTypes;
            bool caught = false;
            for (int count = View<CatchableTypesPrefix>(types).count; count > 0;
                 --count, candidateCell = Advance(candidateCell, 4u)) {
                void* candidate = *candidateCell;
                asm volatile("" : "+r"(candidate) : : "memory");
                void* const throwInfo =
                    View<ExceptionRecordPrefix>(input.exception).throwInfo;
                if (CatchTypeClause::Matches(
                        reinterpret_cast<const CatchTypeClause*>(clause),
                        static_cast<const CatchableTypeIdentity*>(candidate),
                        static_cast<const ExceptionThrowQualifiers*>(throwInfo)) == 0) {
                    continue;
                }
                InvokeCatch(input, clause, candidate, entry, rethrow);
                caught = true;
                break;
            }
            if (caught) {
                break;
            }
        }
    }
}

void ExceptionHandlerSearch::DispatchForeign(volatile CatchSearchArguments& input,
                                            int state) {
    if (input.recursive != 0) {
        ThreadExceptionHandlers::Terminate();
        return;
    }
    void* const marker = input.marker;
    const int depth = input.depth;
    void* const info = input.info;
    void* const dispatcher = input.dispatcher;
    void* const context = input.context;
    void* const registration = input.registration;
    void* const exception = input.exception;
    SearchForeign(exception, registration, context, dispatcher, info, state,
                  depth, marker);
}

__attribute__((noipa, force_align_arg_pointer)) void ExceptionHandlerSearch::SearchIncoming(
    volatile CatchSearchArguments* input) {
    const int state = View<RegistrationPrefix>(input->registration).state;
    if (state < -1 || state >= View<FunctionInfoPrefix>(input->info).stateLimit) {
        ThreadExceptionHandlers::Inconsistency();
    }
    unsigned char rethrow = 0;
    if (!NormalizeRethrow(*input, rethrow)) {
        return;
    }
    if (!IsCpp(input->exception)) {
        DispatchForeign(*input, state);
        return;
    }
    SearchCpp(*input, state, rethrow);
    if (input->recursive != 0) {
        platform::DestroyThrownCxxException(input->exception, 1);
    }
}

__attribute__((noipa, force_align_arg_pointer)) void ExceptionHandlerSearch::SearchForeignIncoming(
    volatile ForeignSearchArguments* input) {
    if (View<ExceptionRecordPrefix>(input->exception).code == 0x80000003u) {
        return;
    }
    if (CurrentThread().exceptionTranslator != nullptr) {
        void* const marker = input->marker;
        const int depth = input->depth;
        void* const info = input->info;
        void* const dispatcher = input->dispatcher;
        void* const context = input->context;
        void* const registration = input->registration;
        void* const exception = input->exception;
        if (platform::InvokeStructuredExceptionTranslator(exception, registration, context,
                dispatcher, info, depth, marker) != 0) {
            return;
        }
    }
    unsigned first;
    unsigned last;
    auto* entry = FindTryRange(input->info, input->depth, input->state, first, last);
    for (; first < last; ++first, entry = Advance(entry, 20u)) {
        if (input->state < View<TryBlock>(entry).firstState ||
            input->state > View<TryBlock>(entry).lastState) {
            continue;
        }
        if (View<CatchClause>(LastClause(entry)).descriptor != nullptr) {
            void* const descriptor =
                View<CatchClause>(LastClause(entry)).descriptor;
            if (View<TypeDescriptorPrefix>(descriptor).name[0] != 0) {
                continue;
            }
        }
        // Recompute the last clause after its tests, as in native 7CFB69..7D.
        void* const marker = input->marker;
        const int depth = input->depth;
        void* const clause = LastClause(entry);
        void* const info = input->info;
        void* const dispatcher = input->dispatcher;
        void* const context = input->context;
        void* const registration = input->registration;
        void* const exception = input->exception;
        ExceptionCatchDispatch::Dispatch(exception, registration, context, dispatcher, info,
                            clause, nullptr, entry, depth, marker, 1);
    }
}
}  // namespace nfs::runtime
