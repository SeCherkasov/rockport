#include "core/hook.h"
#include "core/original.h"

// 0x00405680 and eight copies: one message built in place. The shape is the
// same every time -- the kind asked of the message class, the word 0x18 that
// says how long the record is, two zeroes, and the two words the caller hands
// in. What separates the copies is the class: the address of its _GetKind,
// which is one of the seventy-four restored in message/ids.cpp.
//
// That address is reached as an address rather than by name. All nine of them
// are ours already, so the call lands on our own replacement, which is what
// the shape wants: whatever stands at the address. `OriginalAt` would mean the
// opposite and is not used here.
//
// _GetKind takes the storage and writes the hash into it, returning the
// storage back; the local here is that storage.

namespace nfs::message {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

template <unsigned GetKind>
void* NFS_THISCALL MakeMessage(void* self, unsigned first, unsigned second) {
    unsigned kind = 0;
    CodeAddress<unsigned* (*)(unsigned*)>(GetKind)(&kind);
    At<unsigned>(self, 0x0) = kind;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0x18u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = first;
    At<unsigned>(self, 0x14) = second;
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00405680, nfs::message::MakeMessage<0x00405600u>);
NFS_DIAGNOSTIC_CODE(0x00405680, nfs::message::MakeMessage<0x00405600u>);
NFS_BIND_CODE(0x00405960, nfs::message::MakeMessage<0x004058e0u>);
NFS_DIAGNOSTIC_CODE(0x00405960, nfs::message::MakeMessage<0x004058e0u>);
NFS_BIND_CODE(0x0040a7c0, nfs::message::MakeMessage<0x0040a740u>);
NFS_DIAGNOSTIC_CODE(0x0040a7c0, nfs::message::MakeMessage<0x0040a740u>);
NFS_BIND_CODE(0x005db090, nfs::message::MakeMessage<0x005db010u>);
NFS_DIAGNOSTIC_CODE(0x005db090, nfs::message::MakeMessage<0x005db010u>);
NFS_BIND_CODE(0x005db170, nfs::message::MakeMessage<0x005db0f0u>);
NFS_DIAGNOSTIC_CODE(0x005db170, nfs::message::MakeMessage<0x005db0f0u>);
NFS_BIND_CODE(0x005db250, nfs::message::MakeMessage<0x005db1d0u>);
NFS_DIAGNOSTIC_CODE(0x005db250, nfs::message::MakeMessage<0x005db1d0u>);
NFS_BIND_CODE(0x005dd670, nfs::message::MakeMessage<0x005dd5f0u>);
NFS_DIAGNOSTIC_CODE(0x005dd670, nfs::message::MakeMessage<0x005dd5f0u>);
NFS_BIND_CODE(0x005de3f0, nfs::message::MakeMessage<0x005de370u>);
NFS_DIAGNOSTIC_CODE(0x005de3f0, nfs::message::MakeMessage<0x005de370u>);
NFS_BIND_CODE(0x006eaa90, nfs::message::MakeMessage<0x00626280u>);
NFS_DIAGNOSTIC_CODE(0x006eaa90, nfs::message::MakeMessage<0x00626280u>);
