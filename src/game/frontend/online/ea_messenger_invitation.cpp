#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/frontend/online/online_player_summary.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend { void* BuildRecordSummary_513bc0(void*, void*); void* SingletonAt9b4c08(); void ReportCode_513b50(void*, int); }
namespace nfs::frontend {
namespace {
template<class T> T& At(void* p, unsigned off) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + off); }
template<class T> T& Global(unsigned p) { return *reinterpret_cast<T*>(p); }
using BuddyRootFn = void*();
using SummariseFn = void*(void* destination, void* record);
using StandingNowFn = unsigned(void* object);
using ReadRecordFn = void* NFS_STDCALL(void* out, const char* name);
using ReportCodeFn = void(void* screen, int code);
void CopyInvitationName(char* destination, const char* source) {
    constexpr unsigned capacity = sizeof(::nfs::copy::Bss_0091C39C::name_prefix);
    for (unsigned i = 0; i + 1u < capacity; ++i) {
        const char value = source[i];
        destination[i] = value;
        if (value == '\0') { return; }
    }
    destination[capacity - 1u] = '\0';
}
using QueuePushFn = void NFS_THISCALL(void* self, unsigned name,
                                      unsigned first, unsigned second,
                                      unsigned third);

}
void OnlineEAMessenger::Invite(unsigned char online) {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);

    unsigned char record[kOnlinePlayerSummaryBytes];
    if (online == 0) {
        if (fields->visibleCount == 0) {
            return;
        }
        const char* const name =
            static_cast<const char*>(fields->roster.selectedDatum) + 0x18;
        void* const found = ::nfs::net::SessionRecordLookup::FindByKey(
            ::nfs::Named<BuddyRootFn>(&::nfs::frontend::SingletonAt9b4c08)(), name);
        PublishOnlinePlayerSummary(
            ::nfs::Named<SummariseFn>(&::nfs::frontend::BuildRecordSummary_513bc0)(
                record, found));
        NFS_OBJ(bss_0091C39C, .name_prefix[15]) = '\0';
        net::RequestCompletionSession::SendPayloadRequest(
            static_cast<net::RequestCompletionSession*>(At<void*>(::nfs::Named<BuddyRootFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8u)),
            &NFS_OBJ(bss_0091C39C, .name_prefix[0]), reinterpret_cast<void*>(1));
    } else {
        if (::nfs::CodeAt<StandingNowFn>(0x00591e90u)(
                NFS_OBJ(data_008F32B0)) != 0) {
            const int answer = net::RequestCompletionSession::SendPayloadRequest(
                static_cast<net::RequestCompletionSession*>(At<void*>(::nfs::Named<BuddyRootFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8u)),
                const_cast<char*>(Global<const char*>(NFS_AT(bss_0091C2F8))), reinterpret_cast<void*>(1));
            if (answer != 0) {
                ::nfs::Named<ReportCodeFn>(&::nfs::frontend::ReportCode_513b50)(
                    const_cast<char*>(fields->base.packageName), answer);
                return;
            }
        }
        PublishOnlinePlayerSummary(
            ::nfs::CodeAt<ReadRecordFn>(0x00513e80u)(
                record, Global<const char*>(NFS_AT(bss_0091C2F8))));
        CopyInvitationName(
            &NFS_OBJ(bss_0091C39C, .name_prefix[0]),
            Global<const char*>(NFS_AT(bss_0091C2F8)));
    }
    ::nfs::frontend::ScreenPackageStack::PushAs<QueuePushFn>(NFS_OBJ(publishedFrontendController),
                                            NFS_AT(friendDialoguePackageName), 0u, 0u, 0u);

}
} // namespace nfs::frontend
