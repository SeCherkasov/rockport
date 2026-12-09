#pragma once

#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/messages/sms_mailbox_screen.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend::sms_detail {

template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Engine() {
    return Global<void*>(NFS_AT(publishedFrontendController));
}
inline SmsRecord* SelectedRecord() {
    return Global<SmsRecord*>(NFS_AT(bss_0091CA50));
}
inline void PublishSelected(SmsRecord* record) {
    Global<SmsRecord*>(NFS_AT(bss_0091CA50)) = record;
}
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
inline unsigned PointerBits(const void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}

// Existing frontend boundaries: these signatures are established by the
// immediate callers. Their package/provider implementations remain unchanged.
void* ResolvePackage(const char* name);
void* FindWidget(void* package, unsigned key);
void SelectScript(const char* name, unsigned groupKey, unsigned scriptKey);

}  // namespace nfs::frontend::sms_detail
