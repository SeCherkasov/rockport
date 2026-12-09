#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::stl {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Ten words: the element of the forty-byte vectors below.
struct Words10_7808c0 {
    unsigned word[10];
};

// 0x0077DA30: thiscall, `ret 0xc` -- _Insert_n(where, count, const T&).
using InsertN40_7808c0Fn = void NFS_THISCALL(void* vector, void* where,
                                             unsigned count,
                                             const void* value);
// 0x0077C7C0: thiscall, `ret 0xc` -- erase(out, first, last).
using Erase40_7808c0Fn = void NFS_THISCALL(void* vector, void** out,
                                           void* first, void* last);

unsigned Count40_7808c0(void* vector) {
    char* const first = At<char*>(vector, 0x4);
    if (first == nullptr) {
        return 0u;
    }
    return static_cast<unsigned>(
        static_cast<int>(At<char*>(vector, 0x8) - first) / 40);
}

}  // namespace

// 0x007808C0, 152 bytes. resize(n, value) of a vector of forty-byte
// elements, the filler taken BY VALUE (ten words, `ret 0x2c`). Growing is
// _Insert_n at the end (0x0077DA30) with the count asked for twice; a
// shrink below the size erases [first + n, last) (0x0077C7C0) and lets the
// answer land in the filler's own slot. Thiscall, `ret 0x2c`.
void NFS_THISCALL Resize_7808c0(void* self, unsigned wanted,
                                Words10_7808c0 value) {
    char* const first = At<char*>(self, 0x4);
    if (Count40_7808c0(self) < wanted) {
        const unsigned size = Count40_7808c0(self);
        ::nfs::CodeAt<InsertN40_7808c0Fn>(0x0077da30u)(
            self, At<char*>(self, 0x8), wanted - size, &value);
        return;
    }
    if (first == nullptr) {
        return;
    }
    char* const last = At<char*>(self, 0x8);
    if (wanted >= static_cast<unsigned>(
                      static_cast<int>(last - first) / 40)) {
        return;
    }
    void* answer;
    ::nfs::CodeAt<Erase40_7808c0Fn>(0x0077c7c0u)(
        self, &answer, first + wanted * 40u, last);
}
namespace {

// 0x0077E8A0: thiscall, `ret 0xc` -- _Insert_n for 48-byte elements.
using InsertN48_780d50Fn = void NFS_THISCALL(void* vector, void* where,
                                             unsigned count,
                                             const void* value);

}  // namespace

// 0x00780D50, 107 bytes. insert(where, value) of a vector of 48-byte
// elements: the index of `where` is taken first (zero with no storage or
// no elements), _Insert_n of one (0x0077E8A0) follows, and the answer is
// the new begin plus the index, written through the hidden result pointer,
// which also goes back in eax. Thiscall, `ret 0xc`.
void** NFS_THISCALL Insert_780d50(void* self, void** out, char* where,
                                  const void* value) {
    char* const first = At<char*>(self, 0x4);
    unsigned index = 0u;
    if (first != nullptr &&
        static_cast<int>(At<char*>(self, 0x8) - first) / 48 != 0) {
        index = static_cast<unsigned>(static_cast<int>(where - first) / 48);
    }
    ::nfs::CodeAt<InsertN48_780d50Fn>(0x0077e8a0u)(self, where, 1u, value);
    *out = At<char*>(self, 0x4) + index * 48u;
    return out;
}

}  // namespace nfs::stl

namespace nfs::sweep04 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x007808c0, nfs::stl::Resize_7808c0);
NFS_DIAGNOSTIC_CODE(0x007808c0, nfs::stl::Resize_7808c0);
NFS_BIND_CODE(0x00780d50, nfs::stl::Insert_780d50);
NFS_DIAGNOSTIC_CODE(0x00780d50, nfs::stl::Insert_780d50);
