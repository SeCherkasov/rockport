#include "core/hook.h"
#include "core/original.h"

// Constructors of an empty container head: +0x00 zero, +0x04 the head
// itself, +0x08 zero. No reference to either copy is left in the image;
// placed with the containers by content.

// stl/tinyleaves.cpp.
namespace nfs::stl {
unsigned* NFS_THISCALL ClearThree(unsigned* self);
}  // namespace nfs::stl

// net/memcardrecords.cpp.
namespace nfs::net {
void* NFS_THISCALL Construct_7f40ce(void* self);
}  // namespace nfs::net

// world/trackleaves.cpp.
namespace nfs::world {
void NFS_THISCALL InitRing_732380(void* self);
}  // namespace nfs::world

// attrib/attribleaves2.cpp.
namespace nfs::attrib {
void NFS_THISCALL Reset_4530d0(void* self);
}  // namespace nfs::attrib

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00453090, 19 bytes (and its instruction-for-instruction twin
// 0x004531B0, 19 bytes). Stores 0 at +0x00, the object at +0x04, 0 at
// +0x08, and answers the object. Thiscall, bare `ret`.
void* NFS_THISCALL ConstructHead_453090(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<void*>(self, 0x4) = self;
    At<unsigned>(self, 0x8) = 0;
    return self;
}


// 0x00452EE0, 11 bytes. The word at +0x00 unless the link at +0x04 points
// back at the head (an empty ring), then 0. Thiscall, bare `ret`.
unsigned NFS_THISCALL FirstOrZero_452ee0(void* self) {
    if (At<void*>(self, 0x4) == self) {
        return 0;
    }
    return At<unsigned>(self, 0x0);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00453090, nfs::stl::ConstructHead_453090);
NFS_DIAGNOSTIC_CODE(0x00453090, nfs::stl::ConstructHead_453090);
NFS_BIND_CODE(0x004531b0, nfs::stl::ConstructHead_453090);
NFS_DIAGNOSTIC_CODE(0x004531b0, nfs::stl::ConstructHead_453090);
// Byte copies of head constructors already written elsewhere, with no
// reference left in the image, registered against those bodies.
// 0x007F3EF9, 13 bytes: three zero words, answers the object.
NFS_BIND_CODE(0x007f3ef9, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x007f3ef9, nfs::stl::ClearThree);
// 0x007F3F06, 10 bytes: `and [eax],0; and [eax+4],0`, answers the object.
NFS_BIND_CODE(0x007f3f06, nfs::net::Construct_7f40ce);
NFS_DIAGNOSTIC_CODE(0x007f3f06, nfs::net::Construct_7f40ce);
// 0x0045CAF0, 6 bytes: both links at the head itself.
NFS_BIND_CODE(0x0045caf0, nfs::world::InitRing_732380);
NFS_DIAGNOSTIC_CODE(0x0045caf0, nfs::world::InitRing_732380);
// 0x00453100, 10 bytes: +0x00 zero, +0x04 the head itself.
NFS_BIND_CODE(0x00453100, nfs::attrib::Reset_4530d0);
NFS_DIAGNOSTIC_CODE(0x00453100, nfs::attrib::Reset_4530d0);
NFS_BIND_CODE(0x00452ee0, nfs::stl::FirstOrZero_452ee0);
NFS_DIAGNOSTIC_CODE(0x00452ee0, nfs::stl::FirstOrZero_452ee0);
