#include "game/frontend/online/online_connection_flow.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::connection_flow_entries {
OnlineConnectionFlow* NFS_THISCALL Initialize(OnlineConnectionFlow* self, unsigned unused, unsigned returnTo, unsigned cancelTo) {
    return self->Initialize(unused, returnTo, cancelTo);
}
void NFS_THISCALL Destroy(OnlineConnectionFlow* self) { self->Destroy(); }
__attribute__((noipa)) OnlineConnectionFlow* NFS_THISCALL Delete(OnlineConnectionFlow* self, unsigned flags) {
    return self->Delete(flags);
}
void NFS_THISCALL Open(OnlineConnectionFlow* self, unsigned, const char* package) { self->OpenStage(package); }
__attribute__((noipa)) OnlineConnectionFlow* Create(void* argument) { return OnlineConnectionFlow::Start(argument); }
}
#define CONNECTION_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::connection_flow_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::connection_flow_entries::name)
CONNECTION_ENTRY(0x5496a0, Initialize);
CONNECTION_ENTRY(0x5499b0, Destroy);
CONNECTION_ENTRY(0x553960, Delete);
CONNECTION_ENTRY(0x533530, Open);
CONNECTION_ENTRY(0x5538e0, Create);
#undef CONNECTION_ENTRY
