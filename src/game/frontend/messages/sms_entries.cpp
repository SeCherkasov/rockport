#include "game/frontend/messages/sms_inbox.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void NFS_THISCALL DeliverMessage_5ddd20(void*, int id) {
    SmsInbox::DeliverDirect(id);
}
int NFS_THISCALL PushMessages_5ec160(void* self) {
    return static_cast<attrib::GameplayManager*>(self)->PushMessagesToInbox();
}
void* NFS_THISCALL SlotAt12_56d720(void* self, unsigned id) {
    if (id >= 150) {
        return nullptr;
    }
    return static_cast<SmsInbox*>(self)->Find(id);
}
unsigned short NFS_THISCALL Bump_56d740(void* self) {
    return static_cast<SmsInbox*>(self)->NextSequence();
}
unsigned char NFS_THISCALL Classify_56d750(const void* self) {
    return static_cast<const SmsRecord*>(self)->ShouldDisplay();
}
}  // namespace nfs::frontend

namespace nfs::race {
void NFS_THISCALL QueueMessage_5f5120(void* self, int id) {
    attrib::GameplayManager::QueueMessage(
        static_cast<attrib::GameplayManager*>(self), id);
}
void NFS_THISCALL DeliverMessages_5edfe0(void* self) {
    static_cast<attrib::GameplayManager*>(self)->DeliverMessages();
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005ddd20, nfs::frontend::DeliverMessage_5ddd20);
NFS_DIAGNOSTIC_CODE(0x005ddd20, nfs::frontend::DeliverMessage_5ddd20);
NFS_BIND_CODE(0x005ec160, nfs::frontend::PushMessages_5ec160);
NFS_DIAGNOSTIC_CODE(0x005ec160, nfs::frontend::PushMessages_5ec160);
NFS_BIND_CODE(0x0056d720, nfs::frontend::SlotAt12_56d720);
NFS_DIAGNOSTIC_CODE(0x0056d720, nfs::frontend::SlotAt12_56d720);
NFS_BIND_CODE(0x0056d740, nfs::frontend::Bump_56d740);
NFS_DIAGNOSTIC_CODE(0x0056d740, nfs::frontend::Bump_56d740);
NFS_BIND_CODE(0x0056d750, nfs::frontend::Classify_56d750);
NFS_DIAGNOSTIC_CODE(0x0056d750, nfs::frontend::Classify_56d750);
NFS_BIND_CODE(0x005f5120, nfs::race::QueueMessage_5f5120);
NFS_DIAGNOSTIC_CODE(0x005f5120, nfs::race::QueueMessage_5f5120);
NFS_BIND_CODE(0x005edfe0, nfs::race::DeliverMessages_5edfe0);
NFS_DIAGNOSTIC_CODE(0x005edfe0, nfs::race::DeliverMessages_5edfe0);
