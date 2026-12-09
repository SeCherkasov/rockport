#include "game/lua/bindings/message_delivery_context.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
void NFS_THISCALL MaterializeMessageTable(MessageDeliveryContext* context) {
    context->EnsureTable();
}
} // namespace nfs::lua

NFS_BIND_CODE(0x00609fe0, nfs::lua::MaterializeMessageTable);
NFS_DIAGNOSTIC_CODE(0x00609fe0, nfs::lua::MaterializeMessageTable);
