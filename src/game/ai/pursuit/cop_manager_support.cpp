#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"

namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::ai {
namespace {
struct SupportRequest { int kind; unsigned unk_4; unsigned duration; };
struct SupportAssignment {
    SupportRequest* request;
    unsigned unk_4;
    unsigned char cars[0x6c];
    unsigned duration;
    int state;
};
static_assert(offsetof(SupportAssignment, cars) == 8);
static_assert(offsetof(SupportAssignment, duration) == 0x74);
static_assert(offsetof(SupportAssignment, state) == 0x78);
struct SupportPursuitTable {
    void* unk_0[15]; cop::Integer* roadblock;
    void* unk_40; cop::Object* support;
};
static_assert(offsetof(SupportPursuitTable, roadblock) == 0x3c);
static_assert(offsetof(SupportPursuitTable, support) == 0x44);

void ReportSupport(const char* channelName, unsigned address, int kind) {
    unsigned channel;
    using HashInto = void* NFS_THISCALL(unsigned*, const char*);
    CodeAt<HashInto>(0x004023c0u)(&channel, channelName);
    alignas(4) unsigned message[5];
    using Build = void* NFS_THISCALL(void*, int);
    void* const built = CodeAt<Build>(address)(message, kind);
    static_cast<unsigned*>(built)[1] = channel;
    frontend::Hermes_Message_Deliver(built);
}
}

void AICopManager::UpdateSupport(void* pursuit) {
    auto* const support = static_cast<SupportAssignment*>(
        cop::TableOf<SupportPursuitTable>(pursuit).support(pursuit));
    if (support == nullptr || support->state != 1) return;
    const auto denied = reinterpret_cast<const char*>(
        NFS_AT(rdata_00892ED8, __builtin_offsetof(copy::Rdata_00892ED8, field_04)));
    if (support->request != nullptr) {
        if (FillSupportRequest(*reinterpret_cast<cop::SupportAssignment*>(support)) != 1) return;
        if (support->request->kind == 4) {
            if (cop::TableOf<SupportPursuitTable>(pursuit).roadblock(pursuit) != 0) return;
            const unsigned char made = CreateRoadblock(pursuit, support->cars);
            if (made != 0) {
                SupportRequest* const held = support->request;
                support->state = 2;
                support->duration = held->duration;
            }
            ReportSupport(reinterpret_cast<const char*>(NFS_AT(rdata_00892EE8)),
                          0x00405a40u, made != 0 ? 1 : 0);
            return;
        }
        if (DeployHeavySupport(pursuit, *reinterpret_cast<cop::SupportAssignment*>(support)) == 1) return;
        ReportSupport(denied, 0x00405b20u, 0x10);
        return;
    }
    if (static_cast<unsigned char>(PrepareLeaderSupport(*reinterpret_cast<cop::SupportAssignment*>(support))) != 1) return;
    const bool started = DeployLeaderSupport(pursuit, *reinterpret_cast<cop::SupportAssignment*>(support)) == 1;
    ReportSupport(started ? reinterpret_cast<const char*>(NFS_AT(rdata_00891228)) : denied,
                  0x00405b20u, 0x40);
}
}  // namespace nfs::ai
namespace nfs::message {
void NFS_THISCALL UpdateSupport_43e770(void* self, void* pursuit) {
    static_cast<ai::AICopManager*>(self)->UpdateSupport(pursuit);
}
}
NFS_BIND_CODE(0x0043e770, nfs::message::UpdateSupport_43e770);
NFS_DIAGNOSTIC_CODE(0x0043e770, nfs::message::UpdateSupport_43e770);
