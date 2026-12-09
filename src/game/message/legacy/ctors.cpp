#include "core/hook.h"
#include "core/original.h"
#include "game/message/legacy/msettrafficspeed.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::message {
unsigned* MAudioReflection__GetKind(unsigned* out);
unsigned* MControlPathfinder__GetKind(unsigned* out);
unsigned* MNotifyRaceTime__GetKind(unsigned* out);
unsigned* MSetTrafficSpeed__GetKind(unsigned* out);
}  // namespace nfs::message



// The constructors of four of the message classes whose `_GetKind` statics live
// in ids.cpp. All four are written by the same generator and read the same way:
// the kind is fetched into a slot on the stack, laid into the header at +0x0,
// the two words at +0x4 and +0xC are cleared, the size goes in at +0x8, and the
// arguments follow it. The object travels back in eax -- `mov eax,esi` stands
// before the epilogue of every one of them.
//
// `_GetKind` is reached through its address rather than by name. The original
// spells it `call rel32`, and a call by name would step over a neighbouring
// plugin that had hooked the same address; `CodeAt` says "the code that lives
// here", which is what the original means.

namespace nfs::message {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

using KindFn = unsigned*(unsigned*);

// The header the four share. The size differs, so it is named at each site.
inline void OpenMessage(void* self, unsigned kind, unsigned size) {
    At<unsigned>(self, 0x0) = kind;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = size;
    At<unsigned>(self, 0xc) = 0u;
}

}  // namespace

// 0x00404CF0. MSetTrafficSpeed, 0x1C bytes, three words of payload.
void* NFS_THISCALL MSetTrafficSpeed_MSetTrafficSpeed(void* self, unsigned first,
                                               unsigned second, unsigned third) {
    auto* const set_traffic_speed = static_cast<MSetTrafficSpeed*>(self);
    unsigned kind = 0u;
    ::nfs::Named<KindFn>(&::nfs::message::MSetTrafficSpeed__GetKind)(&kind);
    OpenMessage(self, kind, 0x1cu);
    set_traffic_speed->field_10 = first;
    set_traffic_speed->field_14 = second;
    set_traffic_speed->field_18 = third;
    return self;
}

// 0x00405DA0. MControlPathfinder, 0x20 bytes; the first argument is a byte.
void* NFS_THISCALL MControlPathfinder_MControlPathfinder(void* self, unsigned char first,
                                                 unsigned second, unsigned third,
                                                 unsigned fourth) {
    unsigned kind = 0u;
    ::nfs::Named<KindFn>(&::nfs::message::MControlPathfinder__GetKind)(&kind);
    OpenMessage(self, kind, 0x20u);
    At<unsigned char>(self, 0x10) = first;
    At<unsigned>(self, 0x14) = second;
    At<unsigned>(self, 0x18) = third;
    At<unsigned>(self, 0x1c) = fourth;
    return self;
}

// 0x004D2830. MAudioReflection, 0x1C bytes; the third argument is a byte.
void* NFS_THISCALL MAudioReflection_MAudioReflection(void* self, unsigned first,
                                               unsigned second,
                                               unsigned char third) {
    unsigned kind = 0u;
    ::nfs::Named<KindFn>(&::nfs::message::MAudioReflection__GetKind)(&kind);
    OpenMessage(self, kind, 0x1cu);
    At<unsigned>(self, 0x10) = first;
    At<unsigned>(self, 0x14) = second;
    At<unsigned char>(self, 0x18) = third;
    return self;
}

// 0x005DB920. MNotifyRaceTime, 0x1C bytes; the second argument is a byte.
void* NFS_THISCALL MNotifyRaceTime__Construct(void* self, unsigned first,
                                              unsigned char second,
                                              unsigned third) {
    unsigned kind = 0u;
    ::nfs::Named<KindFn>(&::nfs::message::MNotifyRaceTime__GetKind)(&kind);
    OpenMessage(self, kind, 0x1cu);
    At<unsigned>(self, 0x10) = first;
    At<unsigned char>(self, 0x14) = second;
    At<unsigned>(self, 0x18) = third;
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00404cf0, nfs::message::MSetTrafficSpeed_MSetTrafficSpeed);
NFS_DIAGNOSTIC_CODE(0x00404cf0, nfs::message::MSetTrafficSpeed_MSetTrafficSpeed);
NFS_BIND_CODE(0x00405da0, nfs::message::MControlPathfinder_MControlPathfinder);
NFS_DIAGNOSTIC_CODE(0x00405da0, nfs::message::MControlPathfinder_MControlPathfinder);
NFS_BIND_CODE(0x004d2830, nfs::message::MAudioReflection_MAudioReflection);
NFS_DIAGNOSTIC_CODE(0x004d2830, nfs::message::MAudioReflection_MAudioReflection);
NFS_BIND_CODE(0x005db920, nfs::message::MNotifyRaceTime__Construct);
NFS_DIAGNOSTIC_CODE(0x005db920, nfs::message::MNotifyRaceTime__Construct);
