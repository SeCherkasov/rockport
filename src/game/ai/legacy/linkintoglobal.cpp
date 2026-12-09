#include "core/hook.h"
#include "core/original.h"
#include "game/ai/navigation/current_gps.h"
#include "game/attrib/keys/behaviour_maker_registry.h"

namespace {

// 0x0040BA20 writes the key and callback before reading the old head (RET 8).
void* NFS_THISCALL LinkBehaviourMaker(void* self, const unsigned* key,
                                     unsigned callback) {
    auto* const entry = static_cast<nfs::attrib::MakerEntry*>(self);
    entry->key = *key;
    entry->make = reinterpret_cast<nfs::attrib::BehaviourMaker*>(callback);
    auto& head = nfs::attrib::BehaviourMakerRegistryHead();
    entry->next = head;
    head = entry;
    return self;
}

void* NFS_THISCALL SetCurrentGpsFromNavigator(void* self) {
    nfs::ai::CurrentGpsSlot() = self == nullptr ? nullptr :
        reinterpret_cast<nfs::ai::Gps*>(static_cast<unsigned char*>(self) - 0x48u);
    return self;
}

NFS_BIND_CODE(0x0040ba20, LinkBehaviourMaker);
NFS_DIAGNOSTIC_CODE(0x0040ba20, LinkBehaviourMaker);
NFS_BIND_CODE(0x0040e700, SetCurrentGpsFromNavigator);
NFS_DIAGNOSTIC_CODE(0x0040e700, SetCurrentGpsFromNavigator);

}  // namespace
