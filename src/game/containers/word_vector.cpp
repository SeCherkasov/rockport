#include "game/containers/word_vector.h"
#include "game/containers/vector_storage.h"
#include "game/containers/word_range.h"
#include "game/memory/byte_memory.h"

namespace nfs::stl {
namespace {
unsigned WordSpan(const unsigned* first, const unsigned* last) {
    return first != nullptr
        ? static_cast<unsigned>(containers::WordDistance(last, first)) : 0u;
}
unsigned* WordAddress(unsigned address) {
    return reinterpret_cast<unsigned*>(address);
}
unsigned* StepWords(unsigned* first, unsigned bytes) {
    return WordAddress(reinterpret_cast<unsigned>(first) + bytes);
}
void ValidateAssignmentVector(const Vector* vector) {
    if (vector == nullptr) {
        __builtin_trap();
    }
    const unsigned first = reinterpret_cast<unsigned>(vector->first);
    const unsigned last = reinterpret_cast<unsigned>(vector->last);
    const unsigned end = reinterpret_cast<unsigned>(vector->end);
    if (first == 0u) {
        if (last != 0u || end != 0u) {
            __builtin_trap();
        }
        return;
    }
    // 71205D/84/DF use signed byte subtraction before SAR 2. Keep that
    // subtraction representable, and reject malformed ranges before copying
    // or deallocating. These are descriptor limits, not allocation extents.
    if (last < first || end < last || ((first | last | end) & 3u) != 0u ||
        end - first > 0x7ffffffcu) {
        __builtin_trap();
    }
}

}  // namespace

unsigned Vector::InsertWordsIncoming(Vector* receiver,
                                      volatile WordInsertArguments* arguments) {
    volatile Vector* const self = receiver;
    using RawWord = unsigned __attribute__((may_alias));
    const unsigned initialValue = arguments->value;
    const unsigned held = *reinterpret_cast<const volatile RawWord*>(initialValue);
    unsigned* const initialFirst = self->first;
    const unsigned capacity = WordSpan(initialFirst, self->end);
    // 5f0f41 replaces S12 even on a zero-count call when storage exists.
    if (initialFirst != nullptr) arguments->value = capacity;
    const unsigned count = arguments->count;
    if (count == 0) return initialFirst != nullptr ? capacity : initialValue;
    if (kMaxSize - WordSpan(initialFirst, self->last) < count) ThrowVectorTooLong();
    if (capacity < WordSpan(initialFirst, self->last) + count) {
        unsigned wanted = kMaxSize - capacity / 2u < capacity
                              ? 0u : capacity + capacity / 2u;
        arguments->value = wanted;
        if (wanted < WordSpan(initialFirst, self->last) + count) {
            wanted = WordSpan(initialFirst, self->last) + count;
            arguments->value = wanted;
        }
        unsigned* const buffer = wanted != 0
            ? static_cast<unsigned*>(memory::FastMem::Global().Allocate(wanted * 4u, nullptr))
            : nullptr;
        unsigned* const hole = containers::CopyWords(
            self->first, WordAddress(arguments->where), buffer);
        // 5f1015 reloads S8 after the prefix transfer.
        const unsigned inserted = arguments->count;
        containers::FillWords(hole, inserted, &held);
        *reinterpret_cast<volatile unsigned char*>(&arguments->count) = 0;
        containers::CopyWords(WordAddress(arguments->where), self->last,
                              StepWords(hole, inserted * 4u));
        unsigned* const oldFirst = self->first;
        const unsigned filled = WordSpan(oldFirst, self->last) + inserted;
        if (oldFirst != nullptr) {
            memory::FastMem::ReleaseDwordArray(oldFirst, WordSpan(oldFirst, self->end));
        }
        self->end = StepWords(buffer, arguments->value * 4u);
        self->last = StepWords(buffer, filled * 4u);
        self->first = buffer;
        return reinterpret_cast<unsigned>(buffer);
    }
    unsigned* const oldLast = self->last;
    unsigned* const where = WordAddress(arguments->where);
    if (static_cast<unsigned>(containers::WordDistance(oldLast, where)) < count) {
        arguments->where = count * 4u;
        containers::CopyWords(where, oldLast, StepWords(where, count * 4u));
        unsigned* const tail = self->last;
        containers::FillWords(tail, arguments->count -
            static_cast<unsigned>(containers::WordDistance(tail, where)), &held);
        unsigned* const previousLast = self->last;
        const unsigned bytes = arguments->where;
        self->last = StepWords(previousLast, bytes);
        return reinterpret_cast<unsigned>(containers::FillWordRange(where, previousLast, &held));
    }
    const unsigned bytes = count * 4u;
    arguments->where = bytes;
    unsigned* const movedFirst = StepWords(oldLast, 0u - bytes);
    arguments->count = reinterpret_cast<unsigned>(movedFirst);
    self->last = containers::CopyWords(movedFirst, oldLast, oldLast);
    containers::MoveWordsBackward(where, WordAddress(arguments->count),
                                  reinterpret_cast<unsigned char*>(oldLast));
    return reinterpret_cast<unsigned>(containers::FillWordRange(
        where, StepWords(where, arguments->where), &held));
}

unsigned Vector::InsertWords(unsigned* where, unsigned count, const unsigned* value) {
    WordInsertArguments arguments{reinterpret_cast<unsigned>(where), count,
                                  reinterpret_cast<unsigned>(value)};
    return InsertWordsIncoming(this, &arguments);
}

unsigned Vector::PushWord(const unsigned* value) {
    volatile Vector* const self = this;
    unsigned* const begin = self->first;
    if (begin != nullptr && WordSpan(begin, self->last) < WordSpan(begin, self->end)) {
        unsigned* const destination = self->last;
        const unsigned result = reinterpret_cast<unsigned>(
            containers::FillWords(destination, 1, value));
        self->last = StepWords(destination, 4u);
        return result;
    }
    return InsertWords(self->last, 1, value);
}

bool Vector::AllocateStorage(unsigned count) {
    first = nullptr;
    last = nullptr;
    end = nullptr;

    if (count == 0) {
        return false;
    }
    if (count > kMaxSize) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    unsigned* const buffer =
        static_cast<unsigned*>(memory::FastMem::Global().Allocate(count * 4, nullptr));
    // Nonzero construction cannot publish a capacity without storage.
    if (buffer == nullptr) __builtin_trap();
    end = buffer + count;
    first = buffer;
    last = buffer;
    return true;
}

void Vector::ReleaseStorage() {
    reinterpret_cast<containers::VectorStorage*>(&first)->Release(2, nullptr);
}

Vector* Vector::AssignFrom(const Vector* right) {
    ValidateAssignmentVector(this);
    // AssignInner treats an absent source as no assignment, not empty input.
    if (right == nullptr) {
        return this;
    }
    ValidateAssignmentVector(right);
    if (this == right) {
        return this;
    }

    const unsigned incoming = Span(right->first, right->last);
    if (incoming == 0) {
        ReleaseStorage();
        return this;
    }

    const unsigned size = Span(this->first, this->last);

    if (incoming <= size) {
        ::nfs::memory::Copy(this->first, right->first, incoming * 4u);
        this->last = this->first + Span(right->first, right->last);
        return this;
    }

    if (incoming <= Span(this->first, this->end)) {
        unsigned* const mid = right->first + Span(this->first, this->last);
        memory::Copy(this->first, right->first,
                     Span(right->first, mid) * sizeof(unsigned));
        this->last = containers::CopyWords(mid, right->last, this->last);
        return this;
    }

    if (this->first != nullptr) {
        memory::FastMem::Global().Free(
            this->first, Span(this->first, this->end) * sizeof(unsigned), nullptr);
    }
    // The original reloads the source size after deallocation. Validate that
    // fresh descriptor before converting it into an allocation request.
    ValidateAssignmentVector(right);
    if (AllocateStorage(Span(right->first, right->last))) {
        // _Buy publishes count*4 bytes. A failed allocation must not reach
        // _Ucopy with a null destination or a malformed published range.
        ValidateAssignmentVector(this);
        ValidateAssignmentVector(right);
        if (Span(right->first, right->last) > Span(this->first, this->end)) {
            __builtin_trap();
        }
        this->last = containers::CopyWords(right->first, right->last, this->first);
    }
    return this;
}
}  // namespace nfs::stl
