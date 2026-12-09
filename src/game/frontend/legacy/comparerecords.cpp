#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::str {
char* FindChar(char* text, int ch);;
using FindCharFn = char*(char* text, int ch);;
}  // namespace nfs::str

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0079BB20 -- the comparator that 0x0079C210, 0x0079C470, 0x0079C7D0 and
// 0x0079C840 hand to the sort, dispatched on the low bits of its *second*
// argument.
//
// cdecl, bare `ret`. The first argument is never read: the body takes the mode
// out of the second slot and the two records out of the third and the fourth,
// and in the first arm it reuses the second slot as scratch for an out-param
// once the mode is already in a register.
//
// The mode carries the direction in its top bit and the column in the rest --
// `shr ebx,0x1F` and `and bl,1` for the direction, `and eax,0xFFFFFFF` before
// the bounds check -- and every arm but the zero ends on the same test: keep
// the answer when the bit is set and negate it when it is not.
//
// The jump table at 0x0079BBFC sends 0 and 1 to the two blocks below, 3 to the
// straight subtraction, and 2, 4 and anything above 4 to the zero, which is
// returned without the negation.
//
// The first arm asks the table at 0x0079BAC0 to resolve both records through
// 0x00794E70 -- thiscall, two stack arguments (the scratch slot first, the
// record second), `ret 0x8` -- and then compares the signed field at +0x10 of
// each, with a negative on one side ordering against a non-negative on the
// other rather than by difference.
int CompareRecords_79bb20([[maybe_unused]] void* unused_first, unsigned mode,
                          void* third, void* fourth) {
    using TableFn = void*();
    using ResolveFn = void* NFS_THISCALL(void* table, void** slot, void* record);
    using ChrFn = char*(const char* text, int character);
    using ICmpFn = int(const char* left, const char* right);

    const bool keep = ((mode >> 31) & 1u) != 0;
    const unsigned column = mode & 0x0fffffffu;
    int answer;

    if (column == 0) {
        void* const table = ::nfs::Named<TableFn>(&::nfs::sweep13::GetSingleton_79bac0)();
        void* first_slot = nullptr;
        void* second_slot = nullptr;
        void* const left =
            ::nfs::CodeAt<ResolveFn>(0x00794e70u)(table, &first_slot, third);
        void* const a = At<void*>(left, 0x00);
        void* const right =
            ::nfs::CodeAt<ResolveFn>(0x00794e70u)(table, &second_slot, fourth);
        void* const b = At<void*>(right, 0x00);

        const int one = At<int>(a, 0x10);
        const int two = At<int>(b, 0x10);
        if (one < 0 && two >= 0) {
            answer = 1;
        } else if (one >= 0 && two < 0) {
            answer = -1;
        } else {
            answer = one - two;
        }
    } else if (column == 1) {
        char* const a = ::nfs::Named<::nfs::str::FindCharFn>(&::nfs::str::FindChar)(
            static_cast<char*>(third) + 0x28, 0x2e);
        char* const b = ::nfs::Named<::nfs::str::FindCharFn>(&::nfs::str::FindChar)(
            static_cast<char*>(fourth) + 0x28, 0x2e);
        answer = ::nfs::Named<ICmpFn>(&::nfs::str::CompareNoCase)(a + 1, b + 1);
    } else if (column == 3) {
        answer = At<int>(third, 0x24) - At<int>(fourth, 0x24);
    } else {
        return 0;
    }

    return keep ? answer : -answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0079bb20, nfs::frontend::CompareRecords_79bb20);
NFS_DIAGNOSTIC_CODE(0x0079bb20, nfs::frontend::CompareRecords_79bb20);
