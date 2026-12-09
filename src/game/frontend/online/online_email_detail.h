#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/frontend/online/online_email_screen.h"
#include "game/frontend/engine/fengine.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
bool CheckAtAndDot_512ae0(const char* text);
unsigned FindOrFallback(unsigned key);
void* SelectByName(const char* package, const void* key);

void* ShowOneButton_598970(unsigned package, unsigned name, unsigned kind,
                         unsigned button, unsigned firstReply, unsigned secondReply,
                         unsigned text, ...);
void* NFS_THISCALL ConstructHudPanel_589600(void* option, void* limit,
                                         const char* text, void* kind, unsigned char enabled);
unsigned NFS_THISCALL AttachSample(void* menu, void* option);
namespace online_email_detail {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct __attribute__((may_alias)) AccountInput {
    unsigned char unk_00[0xfc];
    char email[0x40];
};
struct __attribute__((may_alias)) SavedContact {
    unsigned char unk_00[0x32c];
    char email[0x40];
};
struct __attribute__((may_alias)) EngineOwner { FEngine* engine; };
struct __attribute__((may_alias)) MessageTarget {
    unsigned char unk_00[0x10];
    unsigned key;
};
static_assert(offsetof(AccountInput, email) == 0xfc);
static_assert(offsetof(SavedContact, email) == 0x32c);
static_assert(offsetof(MessageTarget, key) == 0x10);
inline AccountInput* Input() { return Global<AccountInput*>(NFS_AT(bss_0091CA68)); }
inline EngineOwner* Engine() { return Global<EngineOwner*>(NFS_AT(publishedFrontendController)); }
inline const char* Package(const volatile OnlineEmailEntryScreen* screen) {
    return static_cast<const char*>(screen->menu.package);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline const char* Text(unsigned word) { return reinterpret_cast<const char*>(word); }
void BroadcastContactChanged(EngineOwner* heldOwner);
constexpr unsigned kInputKey = 0xd79b07a0u;
}  // namespace online_email_detail
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
char* Copy(char* destination, const char* source);
}
