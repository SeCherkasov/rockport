#include "game/race/infractions/infraction_tracker.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/message/events/infraction_event.h"

namespace nfs::race {
void* NFS_THISCALL Construct_5de290(void* self) {
    static_cast<InfractionTracker*>(self)->Clear();
    return self;
}
void* Create_5de2c0() {
    return InfractionTracker::Create();
}
void Release_5e54d0() {
    InfractionTracker::DestroyCurrent();
}
void NFS_THISCALL Clear_5de310(void* self) {
    static_cast<InfractionTracker*>(self)->Clear();
}
bool NFS_THISCALL GInfractionManager_DidInfractionOccur(const void* self, unsigned mask) {
    return static_cast<const InfractionTracker*>(self)->HasAny(mask);
}
void NFS_THISCALL ReportInfraction_5fdda0(void* self, unsigned kind) {
    static_cast<InfractionTracker*>(self)->Report(kind);
}
}
namespace nfs::frontend {
int NFS_THISCALL PopCount_5de330(const void* self) {
    return static_cast<const race::InfractionTracker*>(self)->CountKinds();
}
}
namespace nfs::shape12 {
template<unsigned Field, unsigned Kind>
void NFS_THISCALL SetFlagAnnounce(void* self, unsigned char on) {
    static_cast<race::InfractionTracker*>(self)->SetObservedFlag(Field - 8u, Kind, on);
}
}
namespace nfs::message {
void* NFS_THISCALL ConstructInfractionEvent_624770(void* self, void* value) {
    return static_cast<message::InfractionEvent*>(self)->Initialize(
        reinterpret_cast<unsigned>(value));
}
}

NFS_BIND_CODE(0x005de290, nfs::race::Construct_5de290);
NFS_DIAGNOSTIC_CODE(0x005de290, nfs::race::Construct_5de290);
NFS_BIND_CODE(0x005de2c0, nfs::race::Create_5de2c0);
NFS_DIAGNOSTIC_CODE(0x005de2c0, nfs::race::Create_5de2c0);
NFS_BIND_CODE(0x005e54d0, nfs::race::Release_5e54d0);
NFS_DIAGNOSTIC_CODE(0x005e54d0, nfs::race::Release_5e54d0);
NFS_BIND_CODE(0x005de310, nfs::race::Clear_5de310);
NFS_DIAGNOSTIC_CODE(0x005de310, nfs::race::Clear_5de310);
NFS_BIND_CODE(0x005db330, nfs::race::Clear_5de310);
NFS_DIAGNOSTIC_CODE(0x005db330, nfs::race::Clear_5de310);
NFS_BIND_CODE(0x005de350, nfs::race::GInfractionManager_DidInfractionOccur);
NFS_DIAGNOSTIC_CODE(0x005de350, nfs::race::GInfractionManager_DidInfractionOccur);
NFS_BIND_CODE(0x005de330, nfs::frontend::PopCount_5de330);
NFS_DIAGNOSTIC_CODE(0x005de330, nfs::frontend::PopCount_5de330);
NFS_BIND_CODE(0x005fdda0, nfs::race::ReportInfraction_5fdda0);
NFS_DIAGNOSTIC_CODE(0x005fdda0, nfs::race::ReportInfraction_5fdda0);
NFS_BIND_CODE(0x006e9830, nfs::shape12::SetFlagAnnounce<0x8u, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x006e9830, nfs::shape12::SetFlagAnnounce<0x8u, 0x1u>);
NFS_BIND_CODE(0x006e9860, nfs::shape12::SetFlagAnnounce<0x9u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x006e9860, nfs::shape12::SetFlagAnnounce<0x9u, 0x4u>);
NFS_BIND_CODE(0x006e9890, nfs::shape12::SetFlagAnnounce<0xau, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x006e9890, nfs::shape12::SetFlagAnnounce<0xau, 0x2u>);
NFS_BIND_CODE(0x00624770, nfs::message::ConstructInfractionEvent_624770);
NFS_DIAGNOSTIC_CODE(0x00624770, nfs::message::ConstructInfractionEvent_624770);
