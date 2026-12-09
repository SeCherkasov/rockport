#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/online/ea_messenger.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::str { unsigned HashFormatted(const char*, ...); }

namespace nfs::net {
int NFS_THISCALL CountLobbyPeers(void* self);
}

namespace nfs::frontend {
void* BuildRecordSummary_513bc0(void* destination, void* record);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr unsigned kSummaryWords = 0x9fu;
constexpr unsigned kSummaryBytes = kSummaryWords * 4u;

using OwnerFn = void*();

using EntryFn = void* NFS_THISCALL(void* owner, int index);

using SummaryFn = void*(void* out, void* entry);

using PickFn = void* NFS_STDCALL(void* out, int index);

}  // namespace

void* OnlineEAMessenger::NextRecord(OptionSessionSummary* const volatile& output) {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);

    unsigned char scratch[kSummaryBytes];
    unsigned char latest[kSummaryBytes];

    const unsigned kind = fields->category;

    // 0x00513EFA: anything above four goes straight to the exhausted arm.
    bool matched = false;
    if (kind <= 4u && fields->recordCursor < fields->recordCount) {
        if (kind == 0u) {
            // 0x00513F78. One entry, no test, and the cursor stepped after.
            const int index = fields->recordCursor;
            void* built = ::nfs::CodeAt<PickFn>(0x00513e30u)(scratch, index);
            ::nfs::CopyWords(latest, built, kSummaryWords);
            fields->recordCursor = index + 1;
            matched = true;
        } else {
            for (;;) {
                const int index = fields->recordCursor;
                void* owner = ::nfs::Named<OwnerFn>(&::nfs::frontend::SingletonAt9b4c08)();
                void* entry =
                    ::nfs::CodeAt<EntryFn>(0x0078c760u)(owner, index);
                void* built =
                    ::nfs::Named<SummaryFn>(&::nfs::frontend::BuildRecordSummary_513bc0)(scratch, entry);
                ::nfs::CopyWords(latest, built, kSummaryWords);

                const int stepped = fields->recordCursor + 1;
                fields->recordCursor = stepped;

                if (kind == 1u) {
                    matched = At<unsigned>(latest, 0x18) != 0u;
                } else if (kind == 2u) {
                    matched = At<unsigned>(latest, 0x20) != 0u ||
                              At<unsigned>(latest, 0x1c) != 0u;
                } else if (kind == 3u) {
                    matched = At<unsigned>(latest, 0x30) != 0u;
                } else {
                    matched = At<unsigned>(latest, 0x14) != 0u;
                }
                if (matched || stepped >= fields->recordCount) {
                    break;
                }
            }
        }
    }

    if (!matched) {
        // 0x005140EF: the one word the exhausted answer carries.
        At<unsigned>(latest, 0x58) = 0u;
    }

    // 0x00514100: `rep movs` of the same 0x9F words into the caller's buffer.
    OptionSessionSummary* const out = output;
    ::nfs::CopyWords(out, latest, kSummaryWords);
    return out;

}
using Instance5240d0Fn = void*();
using Handle5240d0Fn = void* NFS_THISCALL(void* service, int index);
using Fetch5240d0Fn = void*(void* result, void* handle);
void OnlineEAMessenger::CountOnline() {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);

    alignas(8) unsigned char scratch[0x280];
    alignas(8) unsigned char record[0x27c];
    const int count = ::nfs::net::CountLobbyPeers(
        ::nfs::Named<Instance5240d0Fn>(&::nfs::frontend::SingletonAt9b4c08)());
    fields->recordCount = count;
    for (int index = 0; index < fields->recordCount; ++index) {
        void* const handle = CodeAt<Handle5240d0Fn>(0x0078c760u)(
            ::nfs::Named<Instance5240d0Fn>(&::nfs::frontend::SingletonAt9b4c08)(), index);
        void* const fetched =
            ::nfs::Named<Fetch5240d0Fn>(&::nfs::frontend::BuildRecordSummary_513bc0)(scratch, handle);
        ::nfs::CopyWords(record, fetched, 0x9f);
        if (At<int>(record, 0x50) != 0 && At<int>(record, 0x18) != 0) {
            fields->onlineChallengeCount = __builtin_bit_cast(int, static_cast<unsigned>(fields->onlineChallengeCount) + 1u);
        }
    }
    if (fields->onlineChallengeCount == 0) {
        ::nfs::frontend::session_status::SetBit(0, 0);
    }

}

void OnlineEAMessenger::PublishCategory() {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);
    constexpr unsigned keys[] = {0x8cac9d6a, 0xb204477c, 0x0b1b1fc4, 0x7087ce45, 0xf155ab34};
    unsigned kind = static_cast<unsigned>(fields->category);
    if (kind > 4) return;
    const char* const package = fields->base.packageName;
    using Localize = unsigned(unsigned);
    using Publish = int(const char*, unsigned, const char*, ...);
    unsigned text = CodeAt<Localize>(0x0056bc60u)(keys[kind]);
    unsigned hash = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089E194)));
    ::nfs::frontend::FormatPackageText(package, hash, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), text);
}
} // namespace nfs::frontend
