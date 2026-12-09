#include "game/audio/banks/sound_load_record.h"
#include "game/containers/word_range.h"
#include "game/containers/word_vector.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::stl {
void NFS_THISCALL Xlen_4ccf90(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_4cd6f0(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_4cd760(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
}

namespace nfs::audio {
namespace {

unsigned* AdvanceRawWords(unsigned* pointer, unsigned count) {
    return reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(pointer) + count * 4u);
}

// The view shares the allocator/three-pointer prefix; it does not own another
// object or initialize the allocator word.
static_assert(sizeof(SoundLoadWords) == sizeof(stl::Vector));
static_assert(offsetof(SoundLoadWords, begin) == offsetof(stl::Vector, first));
static_assert(offsetof(SoundLoadWords, end) == offsetof(stl::Vector, last));
static_assert(offsetof(SoundLoadWords, capacity) == offsetof(stl::Vector, end));

struct SoundWordAccess {
    static constexpr bool kNative = true;

    static unsigned* First(stl::Vector* self) {
        return static_cast<volatile stl::Vector*>(self)->first;
    }
    static unsigned* Last(stl::Vector* self) {
        return static_cast<volatile stl::Vector*>(self)->last;
    }
    static unsigned* End(stl::Vector* self) {
        return static_cast<volatile stl::Vector*>(self)->end;
    }
    static void SetFirst(stl::Vector* self, unsigned* value) {
        static_cast<volatile stl::Vector*>(self)->first = value;
    }
    static void SetLast(stl::Vector* self, unsigned* value) {
        static_cast<volatile stl::Vector*>(self)->last = value;
    }
    static void SetEnd(stl::Vector* self, unsigned* value) {
        static_cast<volatile stl::Vector*>(self)->end = value;
    }
    static unsigned Difference(const unsigned* last, const unsigned* first) {
        const unsigned bytes = reinterpret_cast<unsigned>(last) -
                               reinterpret_cast<unsigned>(first);
        return static_cast<unsigned>(__builtin_bit_cast(int, bytes) >> 2);
    }
    static unsigned Span(const unsigned* first, const unsigned* last) {
        return first != nullptr ? Difference(last, first) : 0u;
    }
    static unsigned* Advance(unsigned* pointer, unsigned count) {
        return AdvanceRawWords(pointer, count);
    }
    static unsigned* Retreat(unsigned* pointer, unsigned count) {
        return reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(pointer) - count * 4u);
    }
    static unsigned Value(const unsigned* value) {
        // Native snapshots the aliased word even when count is zero.
        return *static_cast<const volatile unsigned*>(value);
    }
    static unsigned Size(stl::Vector* self, unsigned* first) {
        return first != nullptr ? Span(first, Last(self)) : 0u;
    }
    static unsigned Needed(stl::Vector* self, unsigned* first, unsigned, unsigned count) {
        return Size(self, first) + count;
    }
    struct ReserveRange {
        unsigned* first;
        unsigned* last;
    };
    static ReserveRange PrepareReserve(stl::Vector* self) {
        unsigned* const last = Last(self);
        unsigned* const first = First(self);
        return {first, last};
    }
    static unsigned* PrepareFirst(stl::Vector* self) { return First(self); }
    static unsigned* CopyFirst(stl::Vector*, unsigned* first) { return first; }
    template <class Ops>
    static void CopyReserved(stl::Vector*, unsigned* buffer, ReserveRange range) {
        Ops::Copy(range.first, range.last, buffer);
    }

    template <class Operation>
    struct Growth {
        stl::Vector* owner;
        unsigned* buffer;
        unsigned count;
        Operation* operation;
        unsigned* capturedFirst;
        volatile bool armed;
    };

    template <class Ops, class Operation>
    static unsigned* Protect(stl::Vector* self, unsigned* buffer, unsigned count,
                             Operation& operation) {
        Growth<Operation> growth{self, buffer, count, &operation, nullptr, true};
        platform::RunWithRuntimeCleanup(
            [](void* payload) {
                auto& state = *static_cast<Growth<Operation>*>(payload);
                (*state.operation)();
                // Native retains the first pointer before leaving the try
                // region. Old storage release is outside this allocation credit.
                state.capturedFirst = First(state.owner);
                state.armed = false;
            },
            [](void* payload) {
                auto& state = *static_cast<Growth<Operation>*>(payload);
                if (state.armed) {
                    state.armed = false;
                    Ops::Free(state.buffer, state.count);
                }
            },
            &growth);
        return growth.capturedFirst;
    }
};

template <auto XlenFn>
struct WordOperations {
    static void Xlen(stl::Vector* self) { XlenFn(self); }
    static unsigned* Copy(unsigned* first, unsigned* last, unsigned* destination) {
        return containers::CopyWords(first, last, destination);
    }
    static unsigned* Fill(unsigned* destination, unsigned count, const unsigned* value) {
        return containers::FillWords(destination, count, value);
    }
    static void Free(void* buffer, unsigned count) {
        if (buffer != nullptr) {
            memory::FastMem::Global().Free(buffer, count * 4u, nullptr);
        }
    }
    static unsigned* Ucopy(stl::Vector*, unsigned* first, unsigned* last,
                           unsigned* destination) {
        return Copy(first, last, destination);
    }
    static unsigned* Ufill(stl::Vector*, unsigned* destination, unsigned count,
                           const unsigned* value) {
        Fill(destination, count, value);
        return AdvanceRawWords(destination, count);
    }
    static unsigned* FillRange(unsigned* first, unsigned* last, const unsigned* value) {
        return containers::FillWordRange(first, last, value);
    }
    static void* CopyBackward(const unsigned* first, const unsigned* last,
                              unsigned char* destination) {
        return containers::MoveWordsBackward(first, last, destination);
    }
};

using RepeatedWords = WordOperations<stl::Xlen_4ccf90>;
using ResidentBlocks = WordOperations<stl::Xlen_4cd6f0>;
using Unk4c = WordOperations<stl::Xlen_4cd760>;

}  // namespace

void SoundLoadWords::ReserveResidentBlocks(unsigned count) {
    reinterpret_cast<stl::Vector*>(this)->Reserve<ResidentBlocks, SoundWordAccess>(count);
}

void SoundLoadWords::ReserveUnk4c(unsigned count) {
    reinterpret_cast<stl::Vector*>(this)->Reserve<Unk4c, SoundWordAccess>(count);
}

void SoundLoadWords::InsertRepeated(unsigned char* where, unsigned count,
                                    const unsigned* value) {
    reinterpret_cast<stl::Vector*>(this)->Insert<RepeatedWords, SoundWordAccess>(
        reinterpret_cast<unsigned*>(where), count, value);
}

void SoundLoadWords::InsertResidentBlocks(unsigned char* where, unsigned count,
                                         const unsigned* value) {
    reinterpret_cast<stl::Vector*>(this)->Insert<ResidentBlocks, SoundWordAccess>(
        reinterpret_cast<unsigned*>(where), count, value);
}

void SoundLoadWords::InsertUnk4c(unsigned char* where, unsigned count,
                               const unsigned* value) {
    reinterpret_cast<stl::Vector*>(this)->Insert<Unk4c, SoundWordAccess>(
        reinterpret_cast<unsigned*>(where), count, value);
}

}  // namespace nfs::audio
