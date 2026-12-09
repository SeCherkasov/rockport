#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::math { unsigned RandomBelow(unsigned bound); }

namespace nfs::audio {
namespace {
template<class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Address(void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Begin(void* speech) { return Cell<unsigned>(Address(speech) + 0x5c); }
unsigned End(void* speech) { return Cell<unsigned>(Address(speech) + 0x60); }
// Native SUB/SAR, including signed and wrapped address differences.
unsigned Span(unsigned first, unsigned last, unsigned shift) {
    return static_cast<unsigned>(static_cast<int>(last - first) >> shift);
}
using Ask = unsigned char NFS_THISCALL(void*);
unsigned char Query(void* cop, unsigned slot) {
    const unsigned table = Cell<unsigned>(Address(cop));
    return reinterpret_cast<Ask*>(Cell<unsigned>(table + slot))(cop);
}
struct __attribute__((may_alias)) LocalVector {
    unsigned allocator;
    volatile unsigned first;
    volatile unsigned last;
    volatile unsigned end;
};
struct __attribute__((may_alias)) CollectedVector {
    volatile unsigned table;
    LocalVector values;
};
static_assert(sizeof(LocalVector) == 16);
static_assert(offsetof(LocalVector, first) == 4);
static_assert(offsetof(CollectedVector, values) == 4);
using Reserve = void NFS_THISCALL(LocalVector*, unsigned);
using Push = void NFS_THISCALL(LocalVector*, const volatile void*);

void FreeStorage(LocalVector& vector, unsigned first) {
    if (first != 0) {
        const unsigned bytes = Span(first, vector.end, 2) * 4u;
        memory::FastMem::Global().Free(reinterpret_cast<void*>(first), bytes, nullptr);
    }
}
void DestroyVector(LocalVector& vector) {
    FreeStorage(vector, vector.first);
    vector.first = 0;
    vector.last = 0;
    vector.end = 0;
}
struct Partition {
    LocalVector vector;
    void* speech;
    unsigned first;
    unsigned last;
    unsigned count;
    bool rows;
    bool wanted;
    volatile bool armed;
    void* answer;
};
void PartitionOperation(void* payload) {
    auto& state = *static_cast<Partition*>(payload);
    // 715701/715766 fetch the row begin before arming the vector's unwind.
    const unsigned initial = state.rows ? Begin(state.speech) : state.first;
    state.armed = true;
    const unsigned count = state.rows
        ? (initial != 0 ? Span(initial, End(state.speech), 3) : 0u) : state.count;
    CodeAt<Reserve>(0x007124f0u)(&state.vector, count);
    unsigned cursor = state.rows ? Begin(state.speech) : state.first;
    unsigned end = state.rows ? End(state.speech) : state.last;
    while (cursor != end) {
        const unsigned source = cursor + (state.rows ? 4u : 0u);
        void* const cop = Cell<void*>(source);
        if ((Query(cop, 0x19c) != 0) == state.wanted) {
            // The callback can replace this row/element before Push reads it.
            CodeAt<Push>(0x00713850u)(&state.vector,
                reinterpret_cast<const volatile void*>(source));
        }
        end = state.rows ? End(state.speech) : state.last;
        cursor += state.rows ? 8u : 4u;
    }
    const unsigned first = state.vector.first;
    if (first != 0) {
        const unsigned count = Span(first, state.vector.last, 2);
        if (count != 0)
            state.answer = Cell<void*>(first + math::RandomBelow(count) * 4u);
        // Native state remains armed through the normal free itself.
        FreeStorage(state.vector, first);
    }
    state.armed = false;
}
void PartitionCleanup(void* payload) {
    auto& state = *static_cast<Partition*>(payload);
    if (state.armed) {
        state.armed = false;
        DestroyVector(state.vector);
    }
}
void* DrawPartition(void* speech, unsigned first, unsigned last,
                    unsigned count, bool rows, bool wanted) {
    Partition state;
    state.vector.first = 0;
    state.vector.last = 0;
    state.vector.end = 0;
    state.speech = speech;
    state.first = first;
    state.last = last;
    state.count = count;
    state.rows = rows;
    state.wanted = wanted;
    state.armed = false;
    state.answer = nullptr;
    platform::RunWithRuntimeCleanup(&PartitionOperation, &PartitionCleanup, &state);
    return state.answer;
}
struct __attribute__((may_alias)) ActiveArguments {
    int mode;
    unsigned candidate;
};
static_assert(sizeof(ActiveArguments) == 8);
struct ActiveSelection {
    CollectedVector collected;
    void* speech;
    volatile ActiveArguments* arguments;
    volatile bool armed;
    void* answer;
};
void ActiveOperation(void* payload) {
    auto& state = *static_cast<ActiveSelection*>(payload);
    const unsigned initial = Begin(state.speech);
    state.armed = true;
    const unsigned pairs = initial != 0 ? Span(initial, End(state.speech), 3) : 0u;
    CodeAt<Reserve>(0x00712180u)(&state.collected.values, pairs);
    unsigned cursor = Begin(state.speech);
    unsigned end = End(state.speech);
    if (cursor != end) {
        // 71540D captures BL once, before S8 is reused for each candidate.
        const unsigned char second = *reinterpret_cast<const volatile unsigned char*>(
            &state.arguments->candidate);
        do {
            void* const cop = Cell<void*>(cursor + 4u);
            state.arguments->candidate = Address(cop);
            if (Query(cop, 0x60) != 0 &&
                (second == 0 || Query(cop, 0x70) != 0)) {
                CodeAt<Push>(0x00713750u)(&state.collected.values,
                    &state.arguments->candidate);
            }
            end = End(state.speech);
            cursor += 8u;
        } while (cursor != end);
    }
    const unsigned first = state.collected.values.first;
    const unsigned last = first != 0 ? state.collected.values.last : 0u;
    const unsigned count = first != 0 ? Span(first, last, 2) : 0u;
    if (first == 0 || count == 0) {
        // 715465 disarms before the empty-collection normal free.
        state.armed = false;
        FreeStorage(state.collected.values, first);
        return;
    }
    // 71549F reads the actual original mode only after collection callbacks.
    const int mode = state.arguments->mode;
    if (mode == 0 && count > 1) {
        state.answer = Cell<void*>(first + math::RandomBelow(count) * 4u);
    } else if (count == 1) {
        if (mode == 0) {
            state.answer = Cell<void*>(first);
        } else if (mode == 1 || mode == 2) {
            void* const cop = Cell<void*>(first);
            if ((Query(cop, 0x19c) != 0) == (mode == 1))
                state.answer = Cell<void*>(first);
        }
    } else if (mode == 1 || mode == 2) {
        state.answer = DrawPartition(nullptr, first, last, count, false, mode == 1);
    }
    FreeStorage(state.collected.values, first);
    state.armed = false;
}
void ActiveCleanup(void* payload) {
    auto& state = *static_cast<ActiveSelection*>(payload);
    if (state.armed) {
        state.armed = false;
        // 880150 enters 70E9A0: restore this prefix, then destroy its vector.
        state.collected.table = NFS_AT(soundObjectBaseDispatch);
        DestroyVector(state.collected.values);
    }
}
}  // namespace

void* PursuitSpeechFlow::SelectPursuer(void* speech, int mode) {
    if (mode == 0) {
        const unsigned first = Begin(speech);
        if (first != 0 && Span(first, End(speech), 3) > 1u) {
            // Native rereads the count's end, then reloads begin after random.
            const unsigned index = math::RandomBelow(Span(first, End(speech), 3));
            return Cell<void*>(Begin(speech) + index * 8u + 4u);
        }
    }
    const unsigned first = Begin(speech);
    if (first != 0 && Span(first, End(speech), 3) == 1u) {
        if (mode == 0) return Cell<void*>(Begin(speech) + 4u);
        if (mode == 1 || mode == 2) {
            const unsigned source = mode == 1 ? Begin(speech) : first;
            void* const cop = Cell<void*>(source + 4u);
            if ((Query(cop, 0x19c) != 0) == (mode == 1))
                return Cell<void*>(Begin(speech) + 4u);
        }
        return nullptr;
    }
    if (mode != 1 && mode != 2) return nullptr;
    return DrawPartition(speech, 0, 0, 0, true, mode == 1);
}

void* PursuitSpeechFlow::SelectActiveArguments(void* speech, volatile void* arguments) {
    ActiveSelection state;
    state.collected.values.first = 0;
    state.collected.values.last = 0;
    state.collected.values.end = 0;
    state.collected.table = NFS_AT(rdata_008B264C, 0xc);
    state.speech = speech;
    state.arguments = static_cast<volatile ActiveArguments*>(arguments);
    state.armed = false;
    state.answer = nullptr;
    platform::RunWithRuntimeCleanup(&ActiveOperation, &ActiveCleanup, &state);
    return state.answer;
}

void* PursuitSpeechFlow::SelectActive(void* speech, int mode, unsigned char second) {
    ActiveArguments arguments{mode, second};
    return SelectActiveArguments(speech, &arguments);
}

void* NFS_THISCALL PursuitSpeechFlow::SelectPursuerNative(void* speech, int mode) {
    return SelectPursuer(speech, mode);
}
void* NFS_THISCALL PursuitSpeechFlow::SelectActiveNative(void*, int, unsigned char) {
    asm volatile("leal 4(%%esp),%%eax\n\tsubl $12,%%esp\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "addl $20,%%esp\n\tret $8"
                 : : "i"(&SelectActiveArguments) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00715610, nfs::audio::PursuitSpeechFlow::SelectPursuerNative);
NFS_DIAGNOSTIC_CODE(0x00715610, nfs::audio::PursuitSpeechFlow::SelectPursuerNative);
NFS_BIND_CODE(0x007153b0, nfs::audio::PursuitSpeechFlow::SelectActiveNative);
NFS_DIAGNOSTIC_CODE(0x007153b0, nfs::audio::PursuitSpeechFlow::SelectActiveNative);
