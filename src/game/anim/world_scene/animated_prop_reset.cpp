#include "game/anim/legacy/canimplayer.h"
#include "game/anim/world_scene/animated_prop_reset.h"
#include "game/anim/world_scene/animated_prop_names.h"
#include "game/anim/world_scene/world_scene.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::anim {
// Existing native-compatible entries own entity traversal and callbacks.
void NFS_THISCALL SetTime_44a230(void*, unsigned);
void NFS_THISCALL Pause_44a260(void*);
namespace {
// Preserve the complete physical reply through both existing void providers.
// Empty Pause inherits SetTime's EAX; replacing either answer by zero loses it.
__attribute__((noipa, force_align_arg_pointer))
unsigned ResetTree(WorldSceneTree* tree) {
    unsigned reply = reinterpret_cast<unsigned>(tree);
    void* receiver = tree;
    asm volatile("push $0\n\tcall %c[time]\n\tmov %[held],%%ecx\n\tcall %c[pause]"
        : "+a"(reply), "+c"(receiver)
        : [held] "S"(tree), [time] "i"(&SetTime_44a230),
          [pause] "i"(&Pause_44a260)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
unsigned ResetByName(const char* name) {
    const unsigned hash = str::Hash(name);
    auto* const scene = *reinterpret_cast<CAnimWorldScene* volatile*>(
        NFS_ADDR(::nfs::anim::WorldAnimationPlayer().field_0C));
    if (scene == nullptr) return hash;
    WorldSceneTree* const tree = scene->FindByKey(hash);
    if (tree == nullptr) return 0;
    return ResetTree(tree);
}
} // namespace

unsigned AnimatedPropReset::CloseTollBoothArms() {
    const auto names = TollboothArmsInAnimationOrder();
    unsigned reply = 0;
    for (const char* name : names) reply = ResetByName(name);
    return reply;
}

unsigned AnimatedPropReset::CloseChopshopDoors() {
    const char* const names[] = {
        reinterpret_cast<const char*>(NFS_AT(rdata_0089386C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089385C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089384C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089383C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089382C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089381C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089380C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008937FC)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008937EC)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008937DC)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008937CC)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008937BC)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008937AC)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089379C)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089378C)),
    };
    unsigned reply = 0;
    for (const char* name : names) reply = ResetByName(name);
    return reply;
}

} // namespace nfs::anim
NFS_BIND_CODE(0x0044b5e0, nfs::anim::AnimatedPropReset::CloseTollBoothArms);
NFS_DIAGNOSTIC_CODE(0x0044b5e0, nfs::anim::AnimatedPropReset::CloseTollBoothArms);
NFS_BIND_CODE(0x0044b6b0, nfs::anim::AnimatedPropReset::CloseChopshopDoors);
NFS_DIAGNOSTIC_CODE(0x0044b6b0, nfs::anim::AnimatedPropReset::CloseChopshopDoors);
