#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep01 {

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

// 0x0066A7D0, `ret`: the pointers inside a block are made to point at the
// block again after it has been moved or read from a file. The chain past the
// header of the last record is walked and each link is pointed at its own
// body; then every record is given the owner back at +0x3C.
//
// The first pass the original makes over the records writes nothing at all --
// it counts and it stops -- so nothing of it stands here. The flag at +0x8
// says the chain has been walked once already; the walk happens either way and
// only the flag depends on it.
void NFS_THISCALL Rebind_66a7d0Body(void* self) {
    const bool first_time = At<int>(self, 8) == 0;

    char* walk = Bytes(self, 0) + At<int>(self, 4) * 48 + 0x20;
    int step = 0;
    while (step < At<int>(Bytes(self, 0) + At<int>(self, 4) * 48, 0x10)) {
        char* const body = walk + 0x10;
        At<char*>(walk, 0xc) = body;
        walk = body + (At<int>(walk, 0) << 4);
        ++step;
    }
    if (first_time) {
        At<int>(self, 8) = 1;
    }

    int record = 0;
    while (record < At<int>(self, 4)) {
        At<void*>(self, 0x3c + 0x30 * static_cast<unsigned>(record)) = self;
        ++record;
    }
}

// The one caller, 0x006870E0, does `call` and then `mov edi,[ecx]` against the
// object it just handed over: the original holds it in ecx from the first
// instruction to the last and never writes the register. Ours does, so the
// copy goes on the stack around the body.
NFS_KEEP_ECX_THISCALL_R(0, void, Rebind_66a7d0, (void*), Rebind_66a7d0Body)

}  // namespace nfs::sweep01

NFS_BIND_CODE(0x0066a7d0, nfs::sweep01::Rebind_66a7d0);
NFS_DIAGNOSTIC_CODE(0x0066a7d0, nfs::sweep01::Rebind_66a7d0);
