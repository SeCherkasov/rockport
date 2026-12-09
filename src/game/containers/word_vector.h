#pragma once

#include "game/memory/pools/fast_memory.h"
#include "game/stl/legacy/xlen.h"
#include <cstddef>

namespace nfs::stl {

struct __attribute__((may_alias)) WordInsertArguments {
    unsigned where;
    unsigned count;
    unsigned value;
};
static_assert(sizeof(WordInsertArguments) == 12);

// Existing instantiations retain ordinary pointer arithmetic and field access.
// Owners with a native raw-address contract can opt into a separate access
// policy while using the same reserve/insert algorithm.
struct VectorAccess {
    static constexpr bool kNative = false;
    template <class V>
    static unsigned* First(V* self) {
        return self->first;
    }
    template <class V>
    static unsigned* Last(V* self) {
        return self->last;
    }
    template <class V>
    static unsigned* End(V* self) {
        return self->end;
    }
    template <class V>
    static void SetFirst(V* self, unsigned* value) {
        self->first = value;
    }
    template <class V>
    static void SetLast(V* self, unsigned* value) {
        self->last = value;
    }
    template <class V>
    static void SetEnd(V* self, unsigned* value) {
        self->end = value;
    }
    static unsigned Span(const unsigned* first, const unsigned* last) {
        return first != nullptr ? static_cast<unsigned>(last - first) : 0u;
    }
    static unsigned Difference(const unsigned* last, const unsigned* first) {
        return static_cast<unsigned>(last - first);
    }
    static unsigned* Advance(unsigned* pointer, unsigned count) {
        return pointer + count;
    }
    static unsigned* Retreat(unsigned* pointer, unsigned count) {
        return pointer - count;
    }
    static unsigned Value(const unsigned* value) {
        return *value;
    }
    template <class V>
    static unsigned Size(V* self, unsigned*) {
        return Span(self->first, self->last);
    }
    template <class V>
    static unsigned Needed(V*, unsigned*, unsigned size, unsigned count) {
        return size + count;
    }
    struct ReserveRange {
        unsigned* first;
        unsigned* last;
    };
    template <class V>
    static ReserveRange PrepareReserve(V*) {
        return {};
    }
    template <class V>
    static unsigned* PrepareFirst(V*) {
        return nullptr;
    }
    template <class V>
    static unsigned* CopyFirst(V* self, unsigned*) {
        return self->first;
    }
    template <class CopyPolicy, class V>
    static void CopyReserved(V* self, unsigned* buffer, ReserveRange) {
        CopyPolicy::Copy(self->first, self->last, buffer);
    }
};

// The leading allocator word is part of the binary layout; the remaining
// words own constructed and reserved ranges.
struct __attribute__((may_alias)) Vector {
    void* allocator;
    unsigned* first;
    unsigned* last;
    unsigned* end;

    static constexpr unsigned kMaxSize = 0x3fffffffu;
    static unsigned Span(const unsigned* base, const unsigned* limit) {
        return VectorAccess::Span(base, limit);
    }
    unsigned Size() const { return Span(first, last); }
    unsigned Capacity() const { return Span(first, end); }
    bool AllocateStorage(unsigned count);
    Vector* AssignFrom(const Vector* source);
    void ReleaseStorage();
    unsigned InsertWords(unsigned* where, unsigned count, const unsigned* value);
    unsigned PushWord(const unsigned* value);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
    InsertWordsIncoming(Vector* receiver, volatile WordInsertArguments* arguments);

    template <class CopyPolicy, class Access = VectorAccess>
    void Reserve(unsigned count) {
        if (count > kMaxSize) {
            if constexpr (Access::kNative) {
                CopyPolicy::Xlen(this);
            } else {
                ::nfs::stl::ThrowVectorTooLong();
            }
        }
        unsigned* const initialFirst = Access::First(this);
        unsigned capacity;
        if constexpr (Access::kNative) {
            capacity = initialFirst != nullptr
                           ? Access::Span(initialFirst, Access::End(this)) : 0u;
        } else {
            capacity = Span(initialFirst, this->end);
        }
        if (capacity >= count) {
            return;
        }

        unsigned* const buffer =
            count != 0
                ? static_cast<unsigned*>(memory::FastMem::Global().Allocate(count * 4, nullptr))
                : nullptr;
        const auto range = Access::PrepareReserve(this);
        auto transfer = [&] {
            Access::template CopyReserved<CopyPolicy>(this, buffer, range);
        };
        unsigned* capturedFirst = nullptr;
        if constexpr (Access::kNative) {
            capturedFirst = Access::template Protect<CopyPolicy>(this, buffer, count, transfer);
        } else {
            transfer();
        }

        unsigned size;
        if constexpr (Access::kNative) {
            size = capturedFirst != nullptr
                       ? Access::Span(capturedFirst, Access::Last(this)) : 0u;
            if (capturedFirst != nullptr) {
                CopyPolicy::Free(capturedFirst, Access::Span(capturedFirst, Access::End(this)));
            }
        } else {
            size = Span(this->first, this->last);
            if (this->first != nullptr) {
                memory::FastMem::Global().Free(this->first, Span(this->first, this->end) * 4,
                                                nullptr);
            }
        }
        Access::SetEnd(this, Access::Advance(buffer, count));
        Access::SetLast(this, Access::Advance(buffer, size));
        Access::SetFirst(this, buffer);
    }

    template <class Ops, class Access = VectorAccess>
    void Insert(unsigned* where, unsigned count, const unsigned* value) {
        const unsigned tmp = Access::Value(value);
        unsigned* const initialFirst = Access::First(this);
        unsigned capacity;
        if constexpr (Access::kNative) {
            capacity = initialFirst != nullptr
                           ? Access::Span(initialFirst, Access::End(this)) : 0u;
        } else {
            capacity = Span(initialFirst, this->end);
        }

        if (count == 0) {
            return;
        }
        if (kMaxSize - Access::Size(this, initialFirst) < count) {
            Ops::Xlen(this);
        }
        const unsigned size = Access::Size(this, initialFirst);
        if (capacity < size + count) {
            unsigned wanted = kMaxSize - capacity / 2 < capacity
                                  ? 0
                                  : capacity + capacity / 2;
            if (wanted < Access::Needed(this, initialFirst, size, count)) {
                wanted = Access::Needed(this, initialFirst, size, count);
            }
            unsigned* const buffer =
                wanted != 0
                    ? static_cast<unsigned*>(memory::FastMem::Global().Allocate(wanted * 4, nullptr))
                    : nullptr;
            unsigned* const copyFirst = Access::PrepareFirst(this);
            auto transfer = [&] {
                unsigned* const hole = Ops::Copy(Access::CopyFirst(this, copyFirst), where, buffer);
                Ops::Fill(hole, count, &tmp);
                Ops::Copy(where, Access::Last(this), Access::Advance(hole, count));
            };
            unsigned* capturedFirst = nullptr;
            if constexpr (Access::kNative) {
                capturedFirst = Access::template Protect<Ops>(this, buffer, wanted, transfer);
            } else {
                transfer();
            }

            unsigned filled;
            if constexpr (Access::kNative) {
                filled = (capturedFirst != nullptr
                              ? Access::Span(capturedFirst, Access::Last(this)) : 0u) + count;
                if (capturedFirst != nullptr) {
                    Ops::Free(capturedFirst, Access::Span(capturedFirst, Access::End(this)));
                }
            } else {
                filled = Span(this->first, this->last) + count;
                if (this->first != nullptr) {
                    Ops::Free(this->first, Span(this->first, this->end));
                }
            }
            Access::SetEnd(this, Access::Advance(buffer, wanted));
            Access::SetLast(this, Access::Advance(buffer, filled));
            Access::SetFirst(this, buffer);
            return;
        }

        if (Access::Difference(Access::Last(this), where) < count) {
            Ops::Ucopy(this, where, Access::Last(this), Access::Advance(where, count));
            if constexpr (Access::kNative) {
                unsigned* const oldLast = Access::Last(this);
                Ops::Ufill(this, oldLast, count - Access::Difference(oldLast, where), &tmp);
            } else {
                Ops::Ufill(this, this->last,
                           count - static_cast<unsigned>(this->last - where), &tmp);
            }
            unsigned* const oldLast = Access::Last(this);
            Access::SetLast(this, Access::Advance(oldLast, count));
            Ops::FillRange(where, oldLast, &tmp);
            return;
        }

        unsigned* const last = Access::Last(this);
        Access::SetLast(this, Ops::Ucopy(this, Access::Retreat(last, count), last, last));
        Ops::CopyBackward(where, Access::Retreat(last, count),
                          reinterpret_cast<unsigned char*>(last));
        Ops::FillRange(where, Access::Advance(where, count), &tmp);
    }
};
static_assert(sizeof(Vector) == 0x10);
static_assert(offsetof(Vector, first) == 0x04);
static_assert(offsetof(Vector, last) == 0x08);
static_assert(offsetof(Vector, end) == 0x0c);

}  // namespace nfs::stl
