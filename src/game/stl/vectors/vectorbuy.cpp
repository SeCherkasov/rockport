#include "game/stl/vectors/vector.h"

#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

// Compatibility entries for the four-byte vector allocation operation.

namespace nfs::stl {

template <class T>
bool NFS_THISCALL Buy(Vector* self, unsigned count) {
    return self->AllocateStorage(count);
}

// One traits type per instantiation, carrying nothing but its _Xlen.

struct Buy_4cd7d0 {
};
struct Buy_4ce780 {
};
struct Buy_4ce7d0 {
};
struct Buy_4f9f40 {
};
struct Buy_5f00b0 {
};
struct Buy_5f2450 {
};
struct Buy_5f24e0 {
};
struct Buy_5f2580 {
};
struct Buy_5f2620 {
};
struct Buy_619d00 {
};
struct Buy_619d50 {
};
struct Buy_619de0 {
};
struct Buy_6fb550 {
};
struct Buy_6fb5f0 {
};
struct Buy_710230 {
};
struct Buy_7126f0 {
};
struct Buy_712740 {
};
struct Buy_712830 {
};
struct Buy_7128d0 {
};
struct Buy_712920 {
};
struct Buy_75e010 {
};
struct Buy_75e060 {
};
struct Buy_780ab0 {
};
struct Buy_780b50 {
};
struct Buy_780c30 {
};
struct Buy_4356a0 {
};
struct Buy_4356f0 {
};
struct Buy_4392b0 {
};
struct Buy_439460 {
};
struct Buy_4394b0 {
};
struct Buy_4395a0 {
};
struct Buy_4395f0 {
};

}  // namespace nfs::stl

NFS_BIND_CODE(0x004cd7d0, nfs::stl::Buy<nfs::stl::Buy_4cd7d0>);
NFS_DIAGNOSTIC_CODE(0x004cd7d0, nfs::stl::Buy<nfs::stl::Buy_4cd7d0>);
NFS_BIND_CODE(0x004ce780, nfs::stl::Buy<nfs::stl::Buy_4ce780>);
NFS_DIAGNOSTIC_CODE(0x004ce780, nfs::stl::Buy<nfs::stl::Buy_4ce780>);
NFS_BIND_CODE(0x004ce7d0, nfs::stl::Buy<nfs::stl::Buy_4ce7d0>);
NFS_DIAGNOSTIC_CODE(0x004ce7d0, nfs::stl::Buy<nfs::stl::Buy_4ce7d0>);
NFS_BIND_CODE(0x004f9f40, nfs::stl::Buy<nfs::stl::Buy_4f9f40>);
NFS_DIAGNOSTIC_CODE(0x004f9f40, nfs::stl::Buy<nfs::stl::Buy_4f9f40>);
NFS_BIND_CODE(0x005f00b0, nfs::stl::Buy<nfs::stl::Buy_5f00b0>);
NFS_DIAGNOSTIC_CODE(0x005f00b0, nfs::stl::Buy<nfs::stl::Buy_5f00b0>);
NFS_BIND_CODE(0x005f2450, nfs::stl::Buy<nfs::stl::Buy_5f2450>);
NFS_DIAGNOSTIC_CODE(0x005f2450, nfs::stl::Buy<nfs::stl::Buy_5f2450>);
NFS_BIND_CODE(0x005f24e0, nfs::stl::Buy<nfs::stl::Buy_5f24e0>);
NFS_DIAGNOSTIC_CODE(0x005f24e0, nfs::stl::Buy<nfs::stl::Buy_5f24e0>);
NFS_BIND_CODE(0x005f2580, nfs::stl::Buy<nfs::stl::Buy_5f2580>);
NFS_DIAGNOSTIC_CODE(0x005f2580, nfs::stl::Buy<nfs::stl::Buy_5f2580>);
NFS_BIND_CODE(0x005f2620, nfs::stl::Buy<nfs::stl::Buy_5f2620>);
NFS_DIAGNOSTIC_CODE(0x005f2620, nfs::stl::Buy<nfs::stl::Buy_5f2620>);
NFS_BIND_CODE(0x00619d00, nfs::stl::Buy<nfs::stl::Buy_619d00>);
NFS_DIAGNOSTIC_CODE(0x00619d00, nfs::stl::Buy<nfs::stl::Buy_619d00>);
NFS_BIND_CODE(0x00619d50, nfs::stl::Buy<nfs::stl::Buy_619d50>);
NFS_DIAGNOSTIC_CODE(0x00619d50, nfs::stl::Buy<nfs::stl::Buy_619d50>);
NFS_BIND_CODE(0x00619de0, nfs::stl::Buy<nfs::stl::Buy_619de0>);
NFS_DIAGNOSTIC_CODE(0x00619de0, nfs::stl::Buy<nfs::stl::Buy_619de0>);
NFS_BIND_CODE(0x006fb550, nfs::stl::Buy<nfs::stl::Buy_6fb550>);
NFS_DIAGNOSTIC_CODE(0x006fb550, nfs::stl::Buy<nfs::stl::Buy_6fb550>);
NFS_BIND_CODE(0x006fb5f0, nfs::stl::Buy<nfs::stl::Buy_6fb5f0>);
NFS_DIAGNOSTIC_CODE(0x006fb5f0, nfs::stl::Buy<nfs::stl::Buy_6fb5f0>);
NFS_BIND_CODE(0x00710230, nfs::stl::Buy<nfs::stl::Buy_710230>);
NFS_DIAGNOSTIC_CODE(0x00710230, nfs::stl::Buy<nfs::stl::Buy_710230>);
NFS_BIND_CODE(0x007126f0, nfs::stl::Buy<nfs::stl::Buy_7126f0>);
NFS_DIAGNOSTIC_CODE(0x007126f0, nfs::stl::Buy<nfs::stl::Buy_7126f0>);
NFS_BIND_CODE(0x00712740, nfs::stl::Buy<nfs::stl::Buy_712740>);
NFS_DIAGNOSTIC_CODE(0x00712740, nfs::stl::Buy<nfs::stl::Buy_712740>);
NFS_BIND_CODE(0x00712830, nfs::stl::Buy<nfs::stl::Buy_712830>);
NFS_DIAGNOSTIC_CODE(0x00712830, nfs::stl::Buy<nfs::stl::Buy_712830>);
NFS_BIND_CODE(0x007128d0, nfs::stl::Buy<nfs::stl::Buy_7128d0>);
NFS_DIAGNOSTIC_CODE(0x007128d0, nfs::stl::Buy<nfs::stl::Buy_7128d0>);
NFS_BIND_CODE(0x00712920, nfs::stl::Buy<nfs::stl::Buy_712920>);
NFS_DIAGNOSTIC_CODE(0x00712920, nfs::stl::Buy<nfs::stl::Buy_712920>);
NFS_BIND_CODE(0x0075e010, nfs::stl::Buy<nfs::stl::Buy_75e010>);
NFS_DIAGNOSTIC_CODE(0x0075e010, nfs::stl::Buy<nfs::stl::Buy_75e010>);
NFS_BIND_CODE(0x0075e060, nfs::stl::Buy<nfs::stl::Buy_75e060>);
NFS_DIAGNOSTIC_CODE(0x0075e060, nfs::stl::Buy<nfs::stl::Buy_75e060>);
NFS_BIND_CODE(0x00780ab0, nfs::stl::Buy<nfs::stl::Buy_780ab0>);
NFS_DIAGNOSTIC_CODE(0x00780ab0, nfs::stl::Buy<nfs::stl::Buy_780ab0>);
NFS_BIND_CODE(0x00780b50, nfs::stl::Buy<nfs::stl::Buy_780b50>);
NFS_DIAGNOSTIC_CODE(0x00780b50, nfs::stl::Buy<nfs::stl::Buy_780b50>);
NFS_BIND_CODE(0x00780c30, nfs::stl::Buy<nfs::stl::Buy_780c30>);
NFS_DIAGNOSTIC_CODE(0x00780c30, nfs::stl::Buy<nfs::stl::Buy_780c30>);

// Seven more, found by `make twins` after the first twenty-five were in.
// Byte for byte the same forty instructions; what differs is the address of
// the _Xlen each one calls, and all seven of those build the same
// "vector<T> too long" over the same vtable and throw-info.
NFS_BIND_CODE(0x004356a0, nfs::stl::Buy<nfs::stl::Buy_4356a0>);
NFS_DIAGNOSTIC_CODE(0x004356a0, nfs::stl::Buy<nfs::stl::Buy_4356a0>);
NFS_BIND_CODE(0x004356f0, nfs::stl::Buy<nfs::stl::Buy_4356f0>);
NFS_DIAGNOSTIC_CODE(0x004356f0, nfs::stl::Buy<nfs::stl::Buy_4356f0>);
NFS_BIND_CODE(0x004392b0, nfs::stl::Buy<nfs::stl::Buy_4392b0>);
NFS_DIAGNOSTIC_CODE(0x004392b0, nfs::stl::Buy<nfs::stl::Buy_4392b0>);
NFS_BIND_CODE(0x00439460, nfs::stl::Buy<nfs::stl::Buy_439460>);
NFS_DIAGNOSTIC_CODE(0x00439460, nfs::stl::Buy<nfs::stl::Buy_439460>);
NFS_BIND_CODE(0x004394b0, nfs::stl::Buy<nfs::stl::Buy_4394b0>);
NFS_DIAGNOSTIC_CODE(0x004394b0, nfs::stl::Buy<nfs::stl::Buy_4394b0>);
NFS_BIND_CODE(0x004395a0, nfs::stl::Buy<nfs::stl::Buy_4395a0>);
NFS_DIAGNOSTIC_CODE(0x004395a0, nfs::stl::Buy<nfs::stl::Buy_4395a0>);
NFS_BIND_CODE(0x004395f0, nfs::stl::Buy<nfs::stl::Buy_4395f0>);
NFS_DIAGNOSTIC_CODE(0x004395f0, nfs::stl::Buy<nfs::stl::Buy_4395f0>);
