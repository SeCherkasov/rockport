#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

// Scaling one float field by a tuning value out of the attribute database.
//
// Eleven of these on one class, identical but for the attribute they read.
// Each takes a float, looks one named value up in the class's "default"
// collection, and folds both into the field at +0x0C:
//
//     field = tuning * field * factor;
//
// The order matters and is the original's: the tuning value is loaded first,
// multiplied by the field, and the argument comes last. On x87 all three
// multiplications happen at extended precision and only the store rounds, so
// writing it in this order in C gives the same bits.
//
// The collection is looked up fresh on every call — class 0x5D417978,
// collection 0xEEC2271A, which is the "default" every class has — and the
// handle is initialised, read and released inside the call. Nothing is cached.
//
// Neither the class nor the eleven attributes have names in this image. The
// retail scale entries embed the class hash directly (e.g. 0x00582052).
//
// What happens when the attribute is missing is worth stating, because it is
// not a guard. GetValuePtr answering null does not skip the multiplication —
// the code falls back to DefaultValuePtr, which hands back the shared block of
// zeros, and the field is multiplied by zero. A missing tuning value silently
// zeroes the field rather than leaving it alone.
//
// The exception frame is not reproduced; its only job is releasing the handle
// on a throw this build cannot produce.

namespace nfs::attrib {
namespace {

// The class every one of the eleven reads from, and its "default" collection.
constexpr unsigned kClassKey = 0x5d417978u;
constexpr unsigned kDefaultCollectionKey = 0xeec2271au;

// The record size handed to the fallback. It ignores it, but it is what the
// original passes and it says the value read here is four bytes wide.
constexpr unsigned kRecordSize = 4;

}  // namespace

template <unsigned Key>
void NFS_THISCALL ScaleFieldByAttrib(void* self, float factor) {
    attrib::CollectionHandle handle;
    attrib::HandleInit(&handle,
                       attrib::FindCollection(kClassKey, kDefaultCollectionKey),
                       0, nullptr);

    const void* value = handle.ValuePointer(Key, 0);
    if (value == nullptr) {
        value = attrib::DefaultValuePtr(kRecordSize);
    }

    float& field =
        *reinterpret_cast<float*>(static_cast<unsigned char*>(self) + 0xc);
    field = *static_cast<const float*>(value) * field * factor;

    attrib::HandleRelease(&handle);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00582030, nfs::attrib::ScaleFieldByAttrib<0x1f71a77cu>);
NFS_DIAGNOSTIC_CODE(0x00582030, nfs::attrib::ScaleFieldByAttrib<0x1f71a77cu>);
NFS_BIND_CODE(0x005820c0, nfs::attrib::ScaleFieldByAttrib<0x072ca287u>);
NFS_DIAGNOSTIC_CODE(0x005820c0, nfs::attrib::ScaleFieldByAttrib<0x072ca287u>);
NFS_BIND_CODE(0x00582150, nfs::attrib::ScaleFieldByAttrib<0x55b9418bu>);
NFS_DIAGNOSTIC_CODE(0x00582150, nfs::attrib::ScaleFieldByAttrib<0x55b9418bu>);
NFS_BIND_CODE(0x005821e0, nfs::attrib::ScaleFieldByAttrib<0xe52d0fb6u>);
NFS_DIAGNOSTIC_CODE(0x005821e0, nfs::attrib::ScaleFieldByAttrib<0xe52d0fb6u>);
NFS_BIND_CODE(0x00582270, nfs::attrib::ScaleFieldByAttrib<0x678a0c91u>);
NFS_DIAGNOSTIC_CODE(0x00582270, nfs::attrib::ScaleFieldByAttrib<0x678a0c91u>);
NFS_BIND_CODE(0x00582300, nfs::attrib::ScaleFieldByAttrib<0xa9ef0056u>);
NFS_DIAGNOSTIC_CODE(0x00582300, nfs::attrib::ScaleFieldByAttrib<0xa9ef0056u>);
NFS_BIND_CODE(0x00582390, nfs::attrib::ScaleFieldByAttrib<0x4192719au>);
NFS_DIAGNOSTIC_CODE(0x00582390, nfs::attrib::ScaleFieldByAttrib<0x4192719au>);
NFS_BIND_CODE(0x00582420, nfs::attrib::ScaleFieldByAttrib<0xa27de5ffu>);
NFS_DIAGNOSTIC_CODE(0x00582420, nfs::attrib::ScaleFieldByAttrib<0xa27de5ffu>);
NFS_BIND_CODE(0x005824b0, nfs::attrib::ScaleFieldByAttrib<0xf8be97efu>);
NFS_DIAGNOSTIC_CODE(0x005824b0, nfs::attrib::ScaleFieldByAttrib<0xf8be97efu>);
NFS_BIND_CODE(0x00582540, nfs::attrib::ScaleFieldByAttrib<0xe5d29656u>);
NFS_DIAGNOSTIC_CODE(0x00582540, nfs::attrib::ScaleFieldByAttrib<0xe5d29656u>);
NFS_BIND_CODE(0x005825d0, nfs::attrib::ScaleFieldByAttrib<0x550807a7u>);
NFS_DIAGNOSTIC_CODE(0x005825d0, nfs::attrib::ScaleFieldByAttrib<0x550807a7u>);
