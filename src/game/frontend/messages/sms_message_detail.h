#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/messages/sms_message_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::audio {
void* NFS_THISCALL Construct_6253d0(void*, void*, unsigned);
void* Slot_6ff2d0(int);
void ReleaseVectorTable_70e570();
}
namespace nfs::sweepK { unsigned MiscSpeech_SMSCellCall(int); }
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void* FindKeyed_585b50(unsigned);
unsigned char NFS_THISCALL Classify_56d750(const void*);
void MarkSubtree(void*);

void* PostLocalisedRecord_598c00(void*, void*, void*, void*, void*, void*, void*, void*, void*, unsigned, ...);

namespace sms_message_detail {
template<class T> volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(object)) + offset);
}
inline volatile SMSMessageScreen* View(SMSMessageScreen* screen) { return screen; }
inline void* Engine() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
inline const char* Package(SMSMessageScreen* screen) { return View(screen)->base.packageName; }
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
} // namespace sms_message_detail
namespace sms_message_entries {
SMSMessageScreen* NFS_THISCALL Initialize(void*, void*);
}
} // namespace nfs::frontend
