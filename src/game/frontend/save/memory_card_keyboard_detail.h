#pragma once

#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/save/memory_card_keyboard_screen.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ClearSubtree(void*);
void MarkSubtree(void*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void SelectAttachedByKey_515e90(const char*, const void*);
unsigned FindOrFallback(unsigned);


namespace memory_card_keyboard_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline void* Engine() { return At<void*>(Pointer(NFS_AT(publishedFrontendController))); }
constexpr unsigned kLeftSummary = 0xb8a7c6cc;
constexpr unsigned kRightSummary = 0xb8a7c6cd;
constexpr unsigned kSummaryScript = 0x5b0d9106;
constexpr unsigned kKeyboardObject = 0x6042a783;
constexpr unsigned kKeyboardOpenScript = 0x001ca7c0;
constexpr unsigned kKeyboardClearScript = 0x0016a259;
constexpr unsigned kRequestKeyboard = 0x0c407210;
constexpr unsigned kClearKeyboard = 0xc9d30688;
constexpr unsigned kKeyboardClosed = 0xda5b8712;
}  // namespace memory_card_keyboard_detail
}  // namespace nfs::frontend
