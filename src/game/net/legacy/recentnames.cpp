#include "game/net/containers/filtered_list.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::net {
int Field18_83e390(const void* self);;
using Field18_83e390Fn = int(const void* self);;
}  // namespace nfs::net

// The parser's list of the last ten names seen (+0xCC), most recent last.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The byte-pair compare MSVC expanded strcmp into (0x008369A6..0x008369CC);
// only whether the two texts are equal is read.
bool SameText_836950(const unsigned char* left, const unsigned char* right) {
    for (;;) {
        const unsigned char first = left[0];
        if (first != right[0]) {
            return false;
        }
        if (first == 0) {
            return true;
        }
        const unsigned char second = left[1];
        if (second != right[1]) {
            return false;
        }
        left += 2;
        right += 2;
        if (second == 0) {
            return true;
        }
    }
}

using Create836950Fn = void*(void* parser);
using Count836950Fn = int(void* list);
using ElementAt836950Fn = void*(void* list, int index);
using Alloc836950Fn = void*(unsigned size);
using Free836950Fn = void(void* block);
// 0x00836950, 314 bytes. Records `name` in the parser's list at +0xCC,
// creating the list on first use (0x008367D0, handed the parser as the
// original pushes it). A name already listed is taken out at its index
// (0x0083E2F0; the answer is dropped and the entry found by 0x0083E3B0
// kept); otherwise a 0x28-byte entry comes from the parser's allocator at
// +0x00, is zeroed word by word and gets the name through strncpy
// (0x007C64E0, 0x21). `flags` is OR-ed into the entry's word at +0x24, the
// entry appended (0x0083E220) when the list exists, and while the list
// holds ten or more (0x0083E390, signed) the first is removed and handed to
// the parser's free function at +0x04. A null parser does nothing. cdecl,
// bare `ret`, the parser taken in edi (`test edi,edi` at 0x00836951);
// the only caller 0x00838E70 loads it at 0x00838EDB and reads no answer.
void RecordNameBody_836950(void* parser, const char* name, unsigned flags) {
    if (parser == nullptr) {
        return;
    }
    if (At<void*>(parser, 0xcc) == nullptr) {
        At<void*>(parser, 0xcc) =
            ::nfs::CodeAt<Create836950Fn>(0x008367d0u)(parser);
    }
    const int count =
        ::nfs::Named<::nfs::net::Field18_83e390Fn>(&::nfs::net::Field18_83e390)(At<void*>(parser, 0xcc));
    void* entry = nullptr;
    bool fresh = true;
    // 0x00836984..0x008369E0: the search.
    for (int index = 0; index < count; ++index) {
        entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(At<void*>(parser, 0xcc)), index);
        if (SameText_836950(static_cast<const unsigned char*>(entry),
                            reinterpret_cast<const unsigned char*>(name))) {
            if (index != count) {
                reinterpret_cast<void*>(::nfs::net::FilteredList::RemoveAt(::nfs::net::FilteredList::Borrow(At<void*>(parser, 0xcc)), index));
                fresh = false;
            }
            break;
        }
    }
    // 0x008369E2..0x00836A19: a new entry.
    if (fresh) {
        entry = At<Alloc836950Fn*>(parser, 0x00)(0x28u);
        At<unsigned>(entry, 0x00) = 0;
        At<unsigned>(entry, 0x04) = 0;
        At<unsigned>(entry, 0x08) = 0;
        At<unsigned>(entry, 0x0c) = 0;
        At<unsigned>(entry, 0x10) = 0;
        At<unsigned>(entry, 0x14) = 0;
        At<unsigned>(entry, 0x18) = 0;
        At<unsigned>(entry, 0x1c) = 0;
        At<unsigned>(entry, 0x20) = 0;
        At<unsigned>(entry, 0x24) = 0;
        ::nfs::str::bytes::CopyPadded(
            static_cast<char*>(entry), name, 0x21u);
    }
    At<unsigned>(entry, 0x24) |= flags;
    void* const list = At<void*>(parser, 0xcc);
    if (list != nullptr) {
        ::nfs::net::FilteredList::Append(static_cast<::nfs::net::FilteredList*>(list), entry);
    }
    // 0x00836A4B..0x00836A86: trim to nine.
    while (::nfs::Named<::nfs::net::Field18_83e390Fn>(&::nfs::net::Field18_83e390)(
               At<void*>(parser, 0xcc)) >= 10) {
        void* const oldest = reinterpret_cast<void*>(::nfs::net::FilteredList::RemoveAt(::nfs::net::FilteredList::Borrow(At<void*>(parser, 0xcc)), 0));
        At<Free836950Fn*>(parser, 0x04)(oldest);
    }
}

}  // namespace

NFS_TAKE_EDI_CDECL_R(2, void, RecordName_836950,
                     ([[maybe_unused]] void* parser,
                      [[maybe_unused]] const char* name,
                      [[maybe_unused]] unsigned flags),
                     RecordNameBody_836950)

}  // namespace nfs::net

NFS_BIND_CODE(0x00836950, nfs::net::RecordName_836950);
NFS_DIAGNOSTIC_CODE(0x00836950, nfs::net::RecordName_836950);
