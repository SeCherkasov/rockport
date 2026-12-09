#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/country_selection_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* argument);
}  // namespace nfs::frontend
namespace nfs::net {
void* NFS_THISCALL Load_78b3f0(void* self);
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::sweep18 {
void NextEndScreen_532dd0();
}  // namespace nfs::sweep18
namespace nfs::sweep22 {
void NFS_THISCALL Relayout_5926b0(void* self, unsigned char full);
}  // namespace nfs::sweep22


// Construct, Destroy, Destruct, Notify and others, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::frontend


namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00548490, 24 bytes, slot 2 of 0x0089C3F8. On message 0x406415E3
// advances the rival flow held at 0x0091CA48 (0x005302C0); ecx on entry
// is never read. Stdcall, four stack words, `ret 0x10`.
void NFS_STDCALL Notify_548490(unsigned message, unsigned /*unused*/,
                               unsigned /*unused*/, unsigned /*unused*/) {
    if (message == 0x406415e3u) {
        ::nfs::frontend::RivalCareerFlow::Advance(::nfs::frontend::RivalCareerFlow::Current());
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using PlainFn_549380 = void();

}  // namespace

// 0x00549380, 18 bytes, slot 4 of 0x0089B208. On message 0xE1FDE1D1
// moves to the next end screen (0x00532DD0, which reads no ecx). Stdcall,
// four stack words, `ret 0x10`.
void NFS_STDCALL Notify_549380(unsigned message, unsigned /*unused*/,
                               unsigned /*unused*/, unsigned /*unused*/) {
    if (message == 0xe1fde1d1u) {
        ::nfs::Named<PlainFn_549380>(&::nfs::sweep18::NextEndScreen_532dd0)();
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend



namespace nfs::frontend {
void* NFS_THISCALL Construct_54a310(void* self, void* argument) {
    return static_cast<CountrySelectionScreen*>(self)->Initialize(argument);
}

}  // namespace nfs::frontend


NFS_BIND_CODE(0x00548490, nfs::frontend::Notify_548490);
NFS_DIAGNOSTIC_CODE(0x00548490, nfs::frontend::Notify_548490);
NFS_BIND_CODE(0x00549380, nfs::frontend::Notify_549380);
NFS_DIAGNOSTIC_CODE(0x00549380, nfs::frontend::Notify_549380);
NFS_BIND_CODE(0x0054a310, nfs::frontend::Construct_54a310);
NFS_DIAGNOSTIC_CODE(0x0054a310, nfs::frontend::Construct_54a310);
