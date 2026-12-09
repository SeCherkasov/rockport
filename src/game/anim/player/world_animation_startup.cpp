#include "game/anim/legacy/canimplayer.h"
#include "game/anim/world_scene/animated_prop_names.h"
#include "game/anim/directory/directory.h"
#include "game/anim/world_scene/world_scene.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::anim {
// Existing entries transport the physical replies of these void owners.
void NFS_THISCALL InitWorldScene_44e3c0(void*);
void NFS_THISCALL SetTime_44a230(void*, unsigned);
void NFS_THISCALL Stop_44a300(void*);
namespace {
template<class T> T volatile& Global(unsigned address) {
    return *reinterpret_cast<T volatile*>(address);
}
CAnimPlayer& CurrentPlayer() {
    return WorldAnimationPlayer();
}
struct __attribute__((may_alias)) StartupInstance {
    DirectoryLink links;
    void* volatile record;
};
static_assert(offsetof(StartupInstance, record) == 8);

__attribute__((noipa, force_align_arg_pointer))
unsigned InitializeSceneReply(CAnimPlayer* player) {
    unsigned reply = 0; // Native called initialization only after EAX scene==0.
    asm volatile("call %c[target]"
        : "+a"(reply), "+c"(player)
        : [target] "i"(&InitWorldScene_44e3c0)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned ResetStartupTree(WorldSceneTree* tree) {
    unsigned reply = reinterpret_cast<unsigned>(tree);
    void* receiver = tree;
    asm volatile("push $0\n\tcall %c[time]\n\tmov %[held],%%ecx\n\tcall %c[stop]"
        : "+a"(reply), "+c"(receiver)
        : [held] "S"(tree), [time] "i"(&SetTime_44a230),
          [stop] "i"(&Stop_44a300)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

unsigned ResetStartupArm(const char* name) {
    const unsigned key = str::Hash(name);
    asm volatile("" : : "r"(key) : "memory");
    CAnimWorldScene* const scene = CurrentPlayer().typedWorldScene;
    if (scene == nullptr) return key;
    WorldSceneTree* const tree = scene->FindByKey(key);
    if (tree == nullptr) return 0;
    return ResetStartupTree(tree);
}
} // namespace

void ReleaseSharedAnimPlayer() {
    CurrentPlayer().Destroy();
}

// Startup slot 0x008EA130 initializes the player before registering teardown.
int InitializeSharedAnimPlayer() {
    CurrentPlayer().Initialize();
    return runtime::ExitRegistry::RegisterAtExit(ReleaseSharedAnimPlayer);
}

unsigned CAnimPlayer::StartWorldAnimations() {
    return StartWorldAnimationsIncoming(0);
}

unsigned CAnimPlayer::StartWorldAnimationsIncoming(unsigned incoming) {
    const unsigned blocked = Global<unsigned char>(NFS_AT(data_0090D9EC));
    if (blocked != 0) return (incoming & 0xffffff00u) | blocked;
    unsigned reply = Global<unsigned>(NFS_AT(bss_009260D8));
    if (reply != 0) return reply;

    auto& directory = WorldAnimInstanceDirectory::Shared();
    directory.InitializePools();
    CAnimWorldScene* const before = CurrentPlayer().typedWorldScene;
    reply = reinterpret_cast<unsigned>(before);
    if (before == nullptr) reply = InitializeSceneReply(&CurrentPlayer());
    CAnimWorldScene* const scene = CurrentPlayer().typedWorldScene;
    if (scene == nullptr) return reply;

    DirectoryLink* const head = &directory.instances;
    DirectoryLink* node = head->next;
    while (node != head) {
        void* const record = reinterpret_cast<StartupInstance*>(node)->record;
        scene->InstantiateTree(record);
        node = node->next;
    }

    const auto names = TollboothArmsInAnimationOrder();
    for (const char* name : names) reply = ResetStartupArm(name);
    return reply;
}

unsigned CAnimPlayer::StartWorldAnimationsEntry() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tlea 4(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CAnimPlayer::StartWorldAnimationsIncoming) : "memory");
}
} // namespace nfs::anim

NFS_BIND_CODE(0x00450310, nfs::anim::CAnimPlayer::StartWorldAnimationsEntry);
NFS_DIAGNOSTIC_CODE(0x00450310, nfs::anim::CAnimPlayer::StartWorldAnimationsEntry);
NFS_BIND_CODE(0x00884a70, nfs::anim::InitializeSharedAnimPlayer);
NFS_DIAGNOSTIC_CODE(0x00884a70, nfs::anim::InitializeSharedAnimPlayer);
NFS_BIND_CODE(0x0088dfc0, nfs::anim::ReleaseSharedAnimPlayer);
NFS_DIAGNOSTIC_CODE(0x0088dfc0, nfs::anim::ReleaseSharedAnimPlayer);
