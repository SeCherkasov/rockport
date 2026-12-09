#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
// Native mismatches clear AL alone; success/profile comparison answers EAX 0/1.
unsigned NFS_THISCALL CompareLayoutNative_51d4b0(void* self) {
    return static_cast<PCControllerScreen*>(self)->CompareBindings();
}
bool NFS_THISCALL MatchesLayout_51d4b0(void* self) {
    return static_cast<PCControllerScreen*>(self)->BindingsMatch();
}
}
NFS_BIND_CODE(0x0051d4b0, nfs::frontend::CompareLayoutNative_51d4b0);
NFS_DIAGNOSTIC_CODE(0x0051d4b0, nfs::frontend::CompareLayoutNative_51d4b0);
