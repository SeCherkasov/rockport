#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// CWebOfferUG2::StartNews (reference map, unassigned_00.obj). Belongs next
// to net/cwebofferug2.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005257F0 -- the front end's screen push, thiscall, `ret 0x10`.
using NewsPushFn = void NFS_THISCALL(void* fe, const char* name,
                                     void* payload, void* extra, int quiet);

}  // namespace

// 0x0078DF60, 69 bytes. CWebOfferUG2::StartNews: the payload at +0xF4
// gets the word +0x738 and `tag`, then 0x47 words of `news` (+0xFC,
// `rep movs`), and the front end at 0x0091CADC pushes
// "OL_News_and_Terms.fng" (0x0089E808) with it. Thiscall, `ret 0x8`.
void NFS_THISCALL StartNews_78df60(void* self, unsigned tag,
                                   const void* news) {
    unsigned char* const payload = static_cast<unsigned char*>(self) + 0xf4;
    At<unsigned>(payload, 0x0) = At<unsigned>(self, 0x738);
    At<unsigned>(payload, 0x4) = tag;
    ::nfs::CopyWords(payload + 0x8, news, 0x47);
    ::nfs::frontend::ScreenPackageStack::PushAs<NewsPushFn>(
        NFS_OBJ(publishedFrontendController),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E808)), payload, nullptr, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078df60, nfs::net::StartNews_78df60);
NFS_DIAGNOSTIC_CODE(0x0078df60, nfs::net::StartNews_78df60);
