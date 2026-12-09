#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "core/original_data/shared/objects.h"

// Batch 17: a hundred and three functions read out of the disassembler, and
// eight more that are byte-for-byte copies of bodies already in here.
//
// The batch was picked from the work queue after the queue itself was fixed:
// the marker used to enter switch tables in the database as functions, and a
// replacement on one of those would have written an E9 into a live table.
// None of the addresses below is a table or an arm of one -- that is checked,
// not assumed.
//
// Names carry their address wherever the callers have not yet said what the
// object is. A guessed name would outlive the guess.

namespace nfs::b17 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Bytes;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Bytes;

}  // namespace nfs::stl

namespace nfs::message {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;

// 0x006211D0. Build the object the caller has just allocated 0x88 bytes for:
// a descriptor pointer, a constant, and 128 bytes of payload taken by value.
//
// The payload really is by value -- the caller opens 0x80 bytes of its own
// stack, fills them with `rep movs` and lets this `ret 0x80` take them off
// again. The struct below exists to say that to the compiler; `make abi` has
// to confirm the operand of our `ret` came out as 0x80.
//
// 0x008A6974 is a class descriptor in .rdata: two code pointers followed by
// the inline name "ECollision".
struct Payload_6211d0 {
    unsigned word[32];
};

void* NFS_THISCALL Construct_6211d0(void* self, Payload_6211d0 payload) {
    // Off unless nfsmw_decomp.cfg said `collide`. Every ECollision event in
    // the game is built here, so this one line names all four builders -- ours
    // and the game's own -- by the address they return to.
    if (::nfs::CollideWatchOn()) {
        ::nfs::ReportBuild(__builtin_return_address(0), payload.word);
    }

    unsigned* const out = reinterpret_cast<unsigned*>(Bytes(self, 8));
    for (unsigned index = 0u; index < 32u; ++index) {
        out[index] = payload.word[index];
    }
    At<unsigned>(self, 4) = 0x90u;
    At<unsigned>(self, 0) = NFS_AT(rdata_008A6960, __builtin_offsetof(::nfs::copy::Rdata_008A6960, field_14));
    return self;
}


using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::message

NFS_BIND_CODE(0x006211d0, nfs::message::Construct_6211d0);
NFS_DIAGNOSTIC_CODE(0x006211d0, nfs::message::Construct_6211d0);
