#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int IndexOfBit_572ff0(unsigned mask);
}  // namespace nfs::frontend


// PickPort, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace
using Switch533460Fn = void NFS_THISCALL(void* engine, const char* name,
                                         int arg1, int arg2, int arg3);

// 0x00532750, 130 bytes. Callback for message 0x0C407210 only: the joy
// parameter (fourth word) is mapped to a port (0x00572FF0, cdecl) and set
// for player 0 (0x0056DBA0, thiscall on the database at 0x0091CF90,
// `ret 0x8`). When bit 0 of +0xAC of the database's +0x10 is clear and the
// database byte +0x3 is set, a new career starts (0x005A3950 on +0xA8,
// `ret 0x4`, with 1) and cFEng::QueuePackageSwitch (0x00525940) goes to
// the first word with 0, 0, 0; otherwise 0x00527940 (cdecl, seven words)
// gets the first word twice, 0x80063 and four zeros. stdcall (ecx unread),
// five words, `ret 0x14`.
using Port532750Fn = int(unsigned parameter);
using SetPort532750Fn = void NFS_THISCALL(void* database, int player,
                                          int port);

void NFS_STDCALL PickPort_532750(const char* package, unsigned message,
                                 unsigned, unsigned parameter, unsigned) {
    if (message != 0x0c407210u) {
        return;
    }
    const int port = ::nfs::Named<Port532750Fn>(&::nfs::frontend::IndexOfBit_572ff0)(parameter);
    ::nfs::CodeAt<SetPort532750Fn>(0x0056dba0u)(NFS_OBJ(bss_0091CF90, .field_00), 0,
                                         port);
    unsigned char* const database = Global<unsigned char*>(NFS_AT(bss_0091CF90));
    unsigned char* const settings = At<unsigned char*>(database, 0x10);
    if ((At<unsigned char>(settings, 0xac) & 1u) == 0 &&
        At<unsigned char>(database, 0x3) != 0) {
        CareerSettings::StartCareer(reinterpret_cast<CareerSettings*>(settings + 0xa8), 1);
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch533460Fn>(NFS_OBJ(publishedFrontendController),
                                            package, 0, 0, 0);
        return;
    }
    MainMenuTransition::Request(const_cast<char*>(package), const_cast<char*>(package),
                                0x80063u, nullptr, nullptr, nullptr, nullptr);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00532750, nfs::frontend::PickPort_532750);
NFS_DIAGNOSTIC_CODE(0x00532750, nfs::frontend::PickPort_532750);
