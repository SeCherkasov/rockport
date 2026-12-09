#include "game/audio/nodes/audio_node_list.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::audio {
// Accepted intrusive-list, reference-release and registry-lock boundaries.
void NFS_THISCALL ReleaseOneReference(void* owner);
int WaitRegistryMutex();
int ReleaseRegistryMutex();
int NFS_THISCALL Guarded_83179c(void* owner, void* argument);

namespace {
struct __attribute__((may_alias)) OwnerPrefix {
    unsigned unk_00;
    volatile unsigned references;
};
static_assert(sizeof(OwnerPrefix) == 8);
static_assert(offsetof(OwnerPrefix, references) == 4);
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
void* ListHead(void* owner, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + offset);
}
} // namespace

int NFS_THISCALL MessageBankNodeLists::ReadReferenceCount(void* owner, volatile void* output) {
    const unsigned count = static_cast<OwnerPrefix*>(owner)->references;
    *static_cast<volatile Word*>(output) = count;
    return 0;
}
int NFS_THISCALL MessageBankNodeLists::Notify(void* owner, void* argument) {
    ::nfs::audio::MessageBankNodeLists::SendAll(owner, reinterpret_cast<unsigned>(argument));
    return 0;
}

unsigned MessageBankNodeLists::NotifyFromHolder(void* holder) {
    const unsigned receiver = *static_cast<volatile Word*>(holder);
    if (receiver == 0) return reinterpret_cast<unsigned>(holder);
    return static_cast<unsigned>(Guarded_83179c(
        reinterpret_cast<void*>(receiver), static_cast<unsigned char*>(holder) + 4));
}

int MessageBankNodeLists::Register(void* owner, List list, void* node) {
    ::nfs::audio::AudioNodeList::PushFront(ListHead(owner, static_cast<unsigned>(list)), node);
    // The insertion can change the owner; read its count only afterwards.
    auto& references = static_cast<OwnerPrefix*>(owner)->references;
    references = references + 1u;
    return 0;
}
int MessageBankNodeLists::Remove(void* owner, List list, void* node) {
    ::nfs::audio::AudioNodeList::Unlink(ListHead(owner, static_cast<unsigned>(list)), node);
    ReleaseOneReference(owner);
    return 0;
}
int MessageBankNodeLists::LockedIncoming(void* owner, volatile Word* nodeCell,
                                        unsigned offset, unsigned remove) {
    WaitRegistryMutex();
    // Native S+4 is fetched after waiting, while the receiver stays held.
    void* const node = reinterpret_cast<void*>(*nodeCell);
    const auto list = static_cast<List>(offset);
    const int answer = remove != 0 ? Remove(owner, list, node)
                                   : Register(owner, list, node);
    ReleaseRegistryMutex();
    return answer;
}
int NFS_THISCALL MessageBankNodeLists::Register0c(void* owner, void* node) {
    return Register(owner, List::At0c, node);
}
int NFS_THISCALL MessageBankNodeLists::Remove0c(void* owner, void* node) {
    return Remove(owner, List::At0c, node);
}
int NFS_THISCALL MessageBankNodeLists::Register08(void* owner, void* node) {
    return Register(owner, List::At08, node);
}
int NFS_THISCALL MessageBankNodeLists::Remove08(void* owner, void* node) {
    return Remove(owner, List::At08, node);
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008311d4, nfs::audio::MessageBankNodeLists::Register0c);
NFS_DIAGNOSTIC_CODE(0x008311d4, nfs::audio::MessageBankNodeLists::Register0c);
NFS_BIND_CODE(0x008311ec, nfs::audio::MessageBankNodeLists::Remove0c);
NFS_DIAGNOSTIC_CODE(0x008311ec, nfs::audio::MessageBankNodeLists::Remove0c);
NFS_BIND_CODE(0x00831208, nfs::audio::MessageBankNodeLists::Register08);
NFS_DIAGNOSTIC_CODE(0x00831208, nfs::audio::MessageBankNodeLists::Register08);
NFS_BIND_CODE(0x00831220, nfs::audio::MessageBankNodeLists::Remove08);
NFS_DIAGNOSTIC_CODE(0x00831220, nfs::audio::MessageBankNodeLists::Remove08);

NFS_BIND_CODE(0x008311aa, nfs::audio::MessageBankNodeLists::ReadReferenceCount);
NFS_DIAGNOSTIC_CODE(0x008311aa, nfs::audio::MessageBankNodeLists::ReadReferenceCount);
NFS_BIND_CODE(0x008311c6, nfs::audio::MessageBankNodeLists::Notify);
NFS_DIAGNOSTIC_CODE(0x008311c6, nfs::audio::MessageBankNodeLists::Notify);
