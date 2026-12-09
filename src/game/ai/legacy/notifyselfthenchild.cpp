#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/physics/broadphase/sweep_root_storage.h"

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

// The object is told first, then the child it holds -- if it holds one, and
// through a different slot of the child's own table.
void NFS_THISCALL NotifySelfThenChild(void* self, void* argument) {
    void* const* const table = *reinterpret_cast<void* const* const*>(self);
    reinterpret_cast<void(NFS_THISCALL*)(void*, void*)>(table[1])(self,
                                                                 argument);
    void* const child = At<void*>(self, 4);
    if (child != nullptr) {
        void* const* const own = *reinterpret_cast<void* const* const*>(child);
        reinterpret_cast<void(NFS_THISCALL*)(void*, void*)>(own[7])(child,
                                                                   argument);
    }
}

}  // namespace nfs::shape25

namespace nfs::physics {

unsigned SortAvoidanceSweepAxes() {
    // Resolve each call separately to keep the original call boundary.
    const auto& roots = AvoidanceSweepRoots();
    // 0x0042C920 sorts Z first, then reads the X root.
    const unsigned z = static_cast<unsigned>(CodeAt<int(SweepEndpoint*)>(0x0041c260u)(roots.zRoot));
    const unsigned x = static_cast<unsigned>(CodeAt<int(SweepEndpoint*)>(0x0041c260u)(roots.xRoot));
    return z + x;
}

}  // namespace nfs::physics

NFS_BIND_CODE(0x0040a6d0, nfs::shape25::NotifySelfThenChild);
NFS_DIAGNOSTIC_CODE(0x0040a6d0, nfs::shape25::NotifySelfThenChild);
NFS_BIND_CODE(0x0040a700, nfs::shape25::NotifySelfThenChild);
NFS_DIAGNOSTIC_CODE(0x0040a700, nfs::shape25::NotifySelfThenChild);
NFS_BIND_CODE(0x0042c920,
            nfs::physics::SortAvoidanceSweepAxes);
NFS_DIAGNOSTIC_CODE(0x0042c920,
            nfs::physics::SortAvoidanceSweepAxes);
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

}  // namespace nfs::shape27
