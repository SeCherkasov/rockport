#include "game/frontend/language/language_services.h"
#include "game/frontend/online/personal_rankings_request.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T>
T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
using Emit7Fn = void*(void*, const char*, int, unsigned, int, int, unsigned);
}  // namespace

// Complete the existing request: dismiss unconditionally, clear the current
// dialog cell after the callback, release prompts and retire the request status.
// The borrowed result selects the existing fill or error-publication path.
// Do not use DismissWaitDialog here: that operation has a different null policy.
void PersonalRankingsRequest::Complete(void* record, PersonalRankingsRequest* screen) {
    ::nfs::frontend::OwnedDialogSession::Dismiss(screen->waitDialog);
    screen->waitDialog = nullptr;
    At<char>(Global<void*>(NFS_AT(bss_0091CAE0)), 0x1) = 1;
    screen->requestStatus = -1;
    if (At<unsigned>(record, 0xc) == 0) {
        RefreshStatistics(screen);
        return;
    }
    ::nfs::CodeAt<Emit7Fn>(0x00598970u)(
        screen->package, Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u,
        static_cast<int>(0x911ab364u), static_cast<int>(0x911ab364u),
        ::nfs::frontend::FindOrFallback(0x6cf6e689u));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053d6d0, nfs::frontend::PersonalRankingsRequest::Complete);
NFS_DIAGNOSTIC_CODE(0x0053d6d0, nfs::frontend::PersonalRankingsRequest::Complete);
