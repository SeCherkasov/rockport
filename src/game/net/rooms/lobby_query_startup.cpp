#include "game/init/build_identity_storage.h"
#include "game/text/locale_tags.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/init/build_identity.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
const char* FormatSixBytes_83fcf0();

unsigned SetFieldForTag_840d60(void* self, unsigned tag, unsigned value);
void NFS_THISCALL LobbyCore_Reset(void* self);
}  // namespace nfs::net
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::sweep49 {
void* Create_844340(int slots);
}  // namespace nfs::sweep49

namespace nfs::net {
namespace {

template <class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

using TextFn = const char*();

using FormatFn = int(char* destination, const char* format, ...);

using CreateTableFn = void*(int slots);

using ShutDownFn = void NFS_THISCALL(void* self);

using SetTagFn = unsigned(void* self, unsigned tag, unsigned value);

constexpr auto kKeyRegion = NFS_DATA_LOCATION(rdata_008B6DF8);   // "REGN"
constexpr auto kKeyCluster = NFS_DATA_LOCATION(rdata_008B6DF0);  // "CLST"
constexpr auto kKeyNetVersion = NFS_DATA_LOCATION(rdata_008B6DE8);  // "NETV"
constexpr auto kKeyFrom = NFS_DATA_LOCATION(rdata_008B6DE0);     // "FROM"
constexpr auto kKeyLanguage = NFS_DATA_LOCATION(rdata_008B6DD8); // "LANG"
constexpr auto kKeyMachine = NFS_DATA_LOCATION(rdata_008B6DC8, 0xc);  // "MID"
constexpr auto kKeyProduct = NFS_DATA_LOCATION(rdata_008B6DC0);  // "PROD"
constexpr auto kKeyVersion = NFS_DATA_LOCATION(rdata_008B6DA0);  // "VERS"
constexpr auto kKeySlus = NFS_DATA_LOCATION(rdata_008B6D98);     // "SLUS"
constexpr auto kKeySku = NFS_DATA_LOCATION(rdata_008B6D8C, 0x8);      // "SKU"

constexpr auto kProductFormat = NFS_DATA_LOCATION(rdata_008B6DC8);  // "%s-%s-%s"
constexpr auto kVersionFormat = NFS_DATA_LOCATION(rdata_008B6DA8);  // "%s/%s-%s"
constexpr auto kBuildDate = NFS_DATA_LOCATION(rdata_008B6DB4);      // "Nov 21 2005"

constexpr auto kClusterWord = NFS_DATA_LOCATION(buildIdentityRecord);
constexpr auto kLongTimeouts = NFS_DATA_LOCATION(bss_00926114);

constexpr unsigned kTagRequestTime = 0x7274696du;  // "mitr"
constexpr unsigned kTagSessionTime = 0x7374696du;  // "mits"

constexpr int kTextBytes = 0x400;

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// Preserve the relative buffer addresses if a provider retains a pointer to
// the payload and observes the later product/version clears and writes.
struct alignas(8) QueryStartupText {
    char version[0x10];
    char product[0x40];
    char fields[kTextBytes];
};
static_assert(offsetof(QueryStartupText, product) == 0x10);
static_assert(offsetof(QueryStartupText, fields) == 0x50);
static_assert(sizeof(QueryStartupText) == 0x450);
using RawHalf = unsigned short __attribute__((may_alias, aligned(1)));
using RawWord = unsigned __attribute__((may_alias, aligned(1)));

void ClearText(char* text, unsigned words) {
    *static_cast<volatile char*>(text) = '\0';
    ZeroWordsBlock(text + 1, words);
    *reinterpret_cast<volatile RawHalf*>(text + 1 + words * 4) = 0;
    *reinterpret_cast<volatile char*>(text + 3 + words * 4) = '\0';
}

}  // namespace

// 0x007948A0. thiscall, no stack arguments, plain `ret`, answers 0 or -1.
int NFS_THISCALL LobbyCore::StartQueryService(LobbyCore* core) {
    QueryStartupText buffers;
    char* const version = buffers.version;
    char* const product = buffers.product;
    char* const text = buffers.fields;
    // Calls may replace this field; each native reload remains a fresh read.
    void* volatile& querySlot = core->field_38;

    if (querySlot != nullptr) {
        return 0;
    }

    ClearText(text, 0xffu);

    ::nfs::net::PutEscapedParameter(
        text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeyRegion)),
        ::nfs::init::BuildIdentity::RegionCode());
    ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                             Literal(NFS_LOCATION_ADDRESS(kKeyCluster)),
                                             ReadGlobal<int>(NFS_LOCATION_ADDRESS(kClusterWord)));
    ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                             Literal(NFS_LOCATION_ADDRESS(kKeyNetVersion)), 0x14);

    if (::nfs::text::LocaleTags::RegionOverrideOrDefault() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeyFrom)),
            ::nfs::text::LocaleTags::RegionOverrideOrDefault());
    }
    if (::nfs::text::LocaleTags::Language() != nullptr) {
        ::nfs::net::PutEscapedParameter(
            text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeyLanguage)),
            ::nfs::text::LocaleTags::Language());
    }

    ::nfs::net::PutEscapedParameter(
        text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeyMachine)),
        ::nfs::Named<TextFn>(&::nfs::net::FormatSixBytes_83fcf0)());

    ClearText(product, 0xfu);
    ::nfs::Named<FormatFn>(&::nfs::str::Format)(product, Literal(NFS_LOCATION_ADDRESS(kProductFormat)),
        ::nfs::init::BuildIdentity::OnlineProductName(),
        ::nfs::init::BuildIdentity::OnlinePlatformName(),
        ::nfs::init::BuildIdentity::OnlineReleaseYear());
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeyProduct)), product);

    *reinterpret_cast<volatile RawWord*>(version + 1) = 0;
    *reinterpret_cast<volatile RawWord*>(version + 5) = 0;
    *reinterpret_cast<volatile RawWord*>(version + 9) = 0;
    *reinterpret_cast<volatile RawHalf*>(version + 0xd) = 0;
    *static_cast<volatile char*>(version) = '\0';
    *reinterpret_cast<volatile char*>(version + 0xf) = '\0';
    ::nfs::init::BuildIdentity::WriteVersion(version, 0x10);

    ::nfs::Named<FormatFn>(&::nfs::str::Format)(product, Literal(NFS_LOCATION_ADDRESS(kVersionFormat)),
                                         ::nfs::init::BuildIdentity::OnlinePlatformName(), version,
                                         Literal(NFS_LOCATION_ADDRESS(kBuildDate)));
    ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                            Literal(NFS_LOCATION_ADDRESS(kKeyVersion)), product);

    ::nfs::net::PutEscapedParameter(
        text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeySlus)),
        ::nfs::init::BuildIdentity::SlusCode());
    ::nfs::net::PutEscapedParameter(
        text, kTextBytes, Literal(NFS_LOCATION_ADDRESS(kKeySku)),
        ::nfs::init::BuildIdentity::SkuName());

    static_cast<void* volatile&>(core->field_3c) = ::nfs::Named<CreateTableFn>(&::nfs::sweep49::Create_844340)(0x3e8);

    void* const query = ::nfs::net::SessionRequestQueue::Create(
        text, nullptr, CodeAddress<void*>(0x0078b730u));
    querySlot = query;
    if (query == nullptr) {
        ::nfs::Named<ShutDownFn>(&::nfs::net::LobbyCore_Reset)(core);
        return -1;
    }

    if (ReadGlobal<int>(NFS_LOCATION_ADDRESS(kLongTimeouts)) != 0) {
        ::nfs::Named<SetTagFn>(&::nfs::net::SetFieldForTag_840d60)(query, kTagRequestTime,
                                             0x1dcd6500u);
        ::nfs::Named<SetTagFn>(&::nfs::net::SetFieldForTag_840d60)(querySlot,
                                             kTagSessionTime, 0x1dcd6500u);
    } else {
        ::nfs::Named<SetTagFn>(&::nfs::net::SetFieldForTag_840d60)(query, kTagRequestTime, 0x9c40u);
    }

    ::nfs::net::SessionRequestQueue::RegisterHandler(
        static_cast<::nfs::net::SessionRequestQueue*>(querySlot),
        3u, CodeAddress(0x00793510u),
        reinterpret_cast<unsigned>(core));
    ::nfs::net::SessionRequestQueue::RegisterHandler(
        static_cast<::nfs::net::SessionRequestQueue*>(querySlot),
        0u, CodeAddress(0x007900f0u),
        reinterpret_cast<unsigned>(core));
    ::nfs::net::SessionRequestQueue::RegisterHandler(
        static_cast<::nfs::net::SessionRequestQueue*>(querySlot),
        4u, CodeAddress(0x00790130u),
        reinterpret_cast<unsigned>(core));
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007948a0, nfs::net::LobbyCore::StartQueryService);
NFS_DIAGNOSTIC_CODE(0x007948a0, nfs::net::LobbyCore::StartQueryService);
