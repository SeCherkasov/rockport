#include "core/hook.h"
#include "core/original.h"

// InsertOneWide12, zAI.obj.

namespace nfs::shape36 {
namespace {
// The container the second shape works on: an empty allocator and the three
// pointers, spelled as bytes so that the stride is arithmetic rather than a
// type.
struct WideVector {
    void*          allocator;  // +0x00  std::allocator, empty, never read
    unsigned char* first;      // +0x04  _First
    unsigned char* last;       // +0x08  _Last
    unsigned char* end;        // +0x0c  _End
};

// The element of that vector is twelve bytes, and the division is signed, as
// the original's is.
constexpr int kWide12 = 0xc;

// _Insert_n(where, count, value): this in ecx, three arguments on the stack,
// and it takes them off itself.
using InsertNFn = void NFS_THISCALL(void* self, unsigned char* where,
                                    unsigned count, const void* value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x004397D0 and its two copies. Called by name from stl/vectorpushwide.cpp,
// where the declaration repeats this head word for word.
// ---------------------------------------------------------------------------

template <unsigned InsertN>
void** NFS_THISCALL InsertOneWide12(void* self, void** result,
                                    unsigned char* where, const void* value) {
    WideVector* const vector = static_cast<WideVector*>(self);
    unsigned char* const first = vector->first;

    int offset = 0;
    if (first != nullptr) {
        const int size = static_cast<int>(vector->last - first) / kWide12;
        if (size != 0) {
            offset = static_cast<int>(where - first) / kWide12;
        }
    }

    // CodeAt and not OriginalAt: the original reaches _Insert_n by address
    // here, so the call must land on whatever lives at that address. One of
    // the three, 0x006E3400, is ours since stl/vectorinsert12.cpp, and
    // OriginalAt there would assert the game's own code and come straight
    // back to us.
    CodeAt<InsertNFn>(InsertN)(vector, where, 1u, value);

    *result = vector->first + offset * kWide12;
    return result;
}

}  // namespace nfs::shape36

NFS_BIND_CODE(0x004397d0, nfs::shape36::InsertOneWide12<0x00436f10u>);
NFS_DIAGNOSTIC_CODE(0x004397d0, nfs::shape36::InsertOneWide12<0x00436f10u>);
NFS_BIND_CODE(0x00439950, nfs::shape36::InsertOneWide12<0x00437a70u>);
NFS_DIAGNOSTIC_CODE(0x00439950, nfs::shape36::InsertOneWide12<0x00437a70u>);
NFS_BIND_CODE(0x006e3da0, nfs::shape36::InsertOneWide12<0x006e3400u>);
NFS_DIAGNOSTIC_CODE(0x006e3da0, nfs::shape36::InsertOneWide12<0x006e3400u>);
