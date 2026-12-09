#include "game/anim/resources/scene_loader.h"
#include "game/anim/resources/scene_resource_state.h"

#include "game/anim/resources/resource_arena.h"
#include "game/file/bfile_system.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::anim {
namespace {
void* Description(unsigned pair, unsigned index) {
    const unsigned table = reinterpret_cast<unsigned>(static_cast<void* volatile&>(SceneChunk37060()));
    const unsigned slot = ((pair >> 8) & 0xffu) + index;
    return reinterpret_cast<void*>(table + 0x808u + (slot << 6));
}

unsigned AddFileSize(unsigned total, unsigned pair, unsigned index) {
    total += static_cast<unsigned>(
        ::nfs::file::GetSize(static_cast<const char*>(Description(pair, index))));
    const unsigned slack = total & 0xfu;
    if (slack != 0) total += 0x10u - slack;
    return total;
}
}  // namespace

// 447280: both indices survive callbacks. Every second-band file returns to
// the first-band check, whose packed DWORD remains live across GetSize.
__attribute__((noipa, force_align_arg_pointer))
int AnimationSceneLoader::SizeNeeded() {
    unsigned firstIndex = 0;
    unsigned secondIndex = 0;
    unsigned total = 0;
    for (;;) {
        const unsigned first = ReadSelectedFirstBand();
        if (std::bit_cast<int>(firstIndex) < static_cast<int>(first & 0xffu)) {
            total = AddFileSize(total, first, firstIndex);
            ++firstIndex;
            continue;
        }
        const unsigned second = ReadSelectedSecondBand();
        if (std::bit_cast<int>(secondIndex) >= static_cast<int>(second & 0xffu)) {
            return std::bit_cast<int>(total);
        }
        total = AddFileSize(total, second, secondIndex);
        ++secondIndex;
    }
}

__attribute__((noipa, force_align_arg_pointer))
unsigned AnimationSceneLoader::NextActiveStep() {
    volatile auto& progress = SceneLoading();
    const unsigned first = ReadSelectedFirstBand();
    const unsigned taken = progress.registeredFirstBand;
    if (std::bit_cast<int>(taken) < static_cast<int>(first & 0xffu)) {
        AnimationResourceArena::Register(Description(first, taken));
        const unsigned next = progress.registeredFirstBand + 1u;
        progress.registeredFirstBand = next;
        return next;
    }

    const unsigned second = ReadSelectedSecondBand();
    const unsigned done = progress.registeredSecondBand;
    if (std::bit_cast<int>(done) < static_cast<int>(second & 0xffu)) {
        AnimationResourceArena::Register(Description(second, done));
        const unsigned next = progress.registeredSecondBand + 1u;
        progress.registeredSecondBand = next;
        return next;
    }

    progress.active = 0;
    // Native MOV AX retains the first pair's high half before clearing busy.
    return (first & 0xffff0000u) | second;
}

// 44A5D0: a C++ return cannot express the inactive partial-register reply.
__attribute__((naked, noipa))
unsigned AnimationSceneLoader::NextStep() {
    asm volatile("movb " NFS_ASM_AT(data_0090DA10, +0x0, 0x0090da10) ",%%al\n\t"
                 "test %%al,%%al\n\tjz 1f\n\tjmp %P0\n\t1: ret"
                 : : "i"(&AnimationSceneLoader::NextActiveStep) : "memory");
}

// Player_Load reaches 44CDC2 with the allocated block still in EAX.
__attribute__((naked, noipa))
unsigned AnimationSceneLoader::NextStepWithSeed(unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\tjmp %P0"
                 : : "i"(&AnimationSceneLoader::NextStep) : "memory");
}

// 447320 is a tail jump, with no argument access or physical EAX conversion.
__attribute__((naked, noipa))
void AnimationSceneLoader::ResourceLoaded(unsigned) {
    asm volatile("jmp %P0" : : "i"(&AnimationSceneLoader::NextStep) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00447280, nfs::anim::AnimationSceneLoader::SizeNeeded);
NFS_DIAGNOSTIC_CODE(0x00447280, nfs::anim::AnimationSceneLoader::SizeNeeded);
NFS_BIND_CODE(0x0044a5d0, nfs::anim::AnimationSceneLoader::NextStep);
NFS_DIAGNOSTIC_CODE(0x0044a5d0, nfs::anim::AnimationSceneLoader::NextStep);
NFS_BIND_CODE(0x00447320, nfs::anim::AnimationSceneLoader::ResourceLoaded);
NFS_DIAGNOSTIC_CODE(0x00447320, nfs::anim::AnimationSceneLoader::ResourceLoaded);
