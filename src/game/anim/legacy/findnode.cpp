#include "core/fill.h"
#include "game/anim/legacy/canimworldscene.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "game/anim/original_data/objects.h"

namespace nfs::b17 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::stl

namespace nfs::anim {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Global;




using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x00492790. Spread three triples out of the first argument into the object
// as four-wide rows -- three fields and a zero -- and then append four fields
// from the second argument at +0x30.
//
// The zeroing of +0x0C happens BEFORE [first + 0x0C] is read, and the zeroing
// of +0x2C before [second + 0x00]; called in place, the original reads the
// zeros it has just written. The statement order below is the original's for
// that reason, and every access goes through the same type so the compiler may
// not move one past the other.
//
// eax on the way out is the last thing read -- second[+0x0C]. Nothing in the
// five callers uses it, and it is handed back rather than dropped.
unsigned NFS_THISCALL Compose_492790(void* self, const void* first,
                                     const void* second) {
    nfs::b17::At<unsigned>(self, 0x00) = nfs::b17::At<unsigned>(first, 0x00);
    nfs::b17::At<unsigned>(self, 0x04) = nfs::b17::At<unsigned>(first, 0x04);
    nfs::b17::At<unsigned>(self, 0x08) = nfs::b17::At<unsigned>(first, 0x08);
    nfs::b17::At<unsigned>(self, 0x0c) = 0u;
    nfs::b17::At<unsigned>(self, 0x10) = nfs::b17::At<unsigned>(first, 0x0c);
    nfs::b17::At<unsigned>(self, 0x14) = nfs::b17::At<unsigned>(first, 0x10);
    nfs::b17::At<unsigned>(self, 0x18) = nfs::b17::At<unsigned>(first, 0x14);
    nfs::b17::At<unsigned>(self, 0x1c) = 0u;
    nfs::b17::At<unsigned>(self, 0x20) = nfs::b17::At<unsigned>(first, 0x18);
    nfs::b17::At<unsigned>(self, 0x24) = nfs::b17::At<unsigned>(first, 0x1c);
    nfs::b17::At<unsigned>(self, 0x28) = nfs::b17::At<unsigned>(first, 0x20);
    nfs::b17::At<unsigned>(self, 0x2c) = 0u;
    nfs::b17::At<unsigned>(self, 0x30) = nfs::b17::At<unsigned>(second, 0x00);
    nfs::b17::At<unsigned>(self, 0x34) = nfs::b17::At<unsigned>(second, 0x04);
    nfs::b17::At<unsigned>(self, 0x38) = nfs::b17::At<unsigned>(second, 0x08);
    const unsigned last = nfs::b17::At<unsigned>(second, 0x0c);
    nfs::b17::At<unsigned>(self, 0x3c) = last;
    return last;
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::anim

NFS_BIND_CODE(0x00492790, nfs::anim::Compose_492790);
NFS_DIAGNOSTIC_CODE(0x00492790, nfs::anim::Compose_492790);
