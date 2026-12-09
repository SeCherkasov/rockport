#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "core/original_data/location.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/online/web_offer_return_package.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* FieldOfNamed_591e90(const char* name);
}  // namespace nfs::frontend
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep18 {
void FormatBrowserCommand_53a340(const char* url, unsigned first, unsigned second, unsigned third, unsigned fourth);
}  // namespace nfs::sweep18



// OpenLink, zFe.obj.

// Two browser-link notification handlers from zFe.obj that differ only in
// their constants.

namespace nfs::frontend {
namespace web_offer_return_detail {
alignas(8) constinit PackageNames packageNames{};
}  // namespace web_offer_return_detail

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0053A280 and 0x0053A410, 192 bytes each. stdcall, five stack words
// (only the first, the message, is read: `[esp+0x10c]` under the 0x100
// buffer and one push), `ret 0x14`, no answer; ecx is not read.
//
// 0x00591E90 (cdecl, one word) runs on the name word at 0x008F3220 and its
// answer is dropped. Only message 0x0C407210 goes on: the 0x100-byte text
// buffer on the frame starts empty; when the configuration that
// 0x0078B700 (thiscall, no stack words) answers for the singleton
// 0x00794F80 (cdecl, no words) is present, 0x0083A670 (cdecl, two words)
// looks the key `Key` up in it and 0x0083B210 (cdecl, four words) copies
// the value into the buffer with capacity 0xFF and fallback 0x00890978.
// 0x0053A340 (cdecl, five words; the `push esi` before its arguments is a
// save) formats the command from the buffer, `First`, 0, `Third` and
// 0x417B2601. bStrNCpy (0x00460CA0, cdecl) copies the name word, read once,
// into 0x009B40B8 and 0x009B4104 with 0x1F, and cFEng::QueuePackageSwitch
// (0x00525940, thiscall, `ret 0x10`) on the engine at 0x0091CADC opens
// 0x0089AF0C with 0, 0, 0.
using Link53a280FieldFn = void*(const char* name);
using Link53a280ConfFn = const char* NFS_THISCALL(void* self);
using Link53a280FormatFn = void(const char* url, unsigned first,
                                unsigned second, unsigned third,
                                unsigned fourth);
using Link53a280CopyNFn = char* (char* destination, const char* source,
                               int count);
using Link53a280SwitchFn = void NFS_THISCALL(void* engine, const char* name,
                                             unsigned a, unsigned b,
                                             unsigned c);

template <auto Key, unsigned First, unsigned Third>
void NFS_STDCALL OpenLink(unsigned message, unsigned, unsigned, unsigned,
                          unsigned) {
    char buffer[0x100];
    ::nfs::Named<Link53a280FieldFn>(&::nfs::frontend::FieldOfNamed_591e90)(Global<const char*>(NFS_AT(data_008F3220)));
    if (message != 0x0c407210u) {
        return;
    }
    void* const singleton = ::nfs::net::LobbyCore::Global();
    const char* const conf = ::nfs::CodeAt<Link53a280ConfFn>(0x0078b700u)(singleton);
    buffer[0] = 0;
    if (conf != nullptr) {
        const char* const value = ::nfs::net::ParameterLookup::Find(
            conf, reinterpret_cast<const char*>(Key.Address()));
        ::nfs::net::ParameterValueReader::Read(
            value, buffer, 0xff, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    }
    ::nfs::Named<Link53a280FormatFn>(&::nfs::sweep18::FormatBrowserCommand_53a340)(buffer, First, 0, Third,
                                            0x417b2601u);
    const char* const name = Global<const char*>(NFS_AT(data_008F3220));
    ::nfs::CodeAt<Link53a280CopyNFn>(0x00460ca0u)(
        WebOfferReturnPackage(false), name, kWebOfferReturnPackageBytes - 1);
    ::nfs::CodeAt<Link53a280CopyNFn>(0x00460ca0u)(
        WebOfferReturnPackage(true), name, kWebOfferReturnPackageBytes - 1);
    ::nfs::frontend::ScreenPackageStack::SwitchAs<Link53a280SwitchFn>(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<const char*>(NFS_AT(rdata_0089AF0C)),
        0, 0, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053a280,
            (nfs::frontend::OpenLink<NFS_COPY_LOCATION(rdata_0089DE08), 0x783f8d11u, 0x3efe5317u>));
NFS_DIAGNOSTIC_CODE(0x0053a280,
            (nfs::frontend::OpenLink<NFS_COPY_LOCATION(rdata_0089DE08), 0x783f8d11u, 0x3efe5317u>));
NFS_BIND_CODE(0x0053a410,
            (nfs::frontend::OpenLink<NFS_COPY_LOCATION(rdata_0089DEC8), 0x780207cau, 0x9016a670u>));
NFS_DIAGNOSTIC_CODE(0x0053a410,
            (nfs::frontend::OpenLink<NFS_COPY_LOCATION(rdata_0089DEC8), 0x780207cau, 0x9016a670u>));
