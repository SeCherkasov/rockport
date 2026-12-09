#include "core/field.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape21

namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape22

namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape23

namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape24

namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape25

namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape26

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A fresh record: its own table, its own size, and four cleared words.
template <auto Vtable, unsigned Size>
void* NFS_THISCALL InitWithSize(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x8) = Size;
    return self;
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x00494730, nfs::shape27::InitWithSize<NFS_COPY_LOCATION(rdata_00895770), 0x18u>);
NFS_DIAGNOSTIC_CODE(0x00494730, nfs::shape27::InitWithSize<NFS_COPY_LOCATION(rdata_00895770), 0x18u>);
NFS_BIND_CODE(0x0049a240, nfs::shape27::InitWithSize<NFS_COPY_LOCATION(rdata_00895A38, 0x40), 0x1u>);
NFS_DIAGNOSTIC_CODE(0x0049a240, nfs::shape27::InitWithSize<NFS_COPY_LOCATION(rdata_00895A38, 0x40), 0x1u>);
