#pragma once

#include "core/original.h"

namespace nfs::world {
// Groups borrow their record-index tails; the registry owns their visibility marks.
struct __attribute__((may_alias)) SceneryGroup {
    SceneryGroup* next;
    SceneryGroup* previous;
    unsigned key;
    short number;
    short recordCount;
    unsigned char unk_10;
    unsigned char alternateMark;
    unsigned short unk_12;

    void Retag(unsigned char keep);
    void DisableRendering();
};
struct VisibleSectionManager;
class SceneryGroupRegistry {
public:
    static void Enable(unsigned key, unsigned flag);
    static void EnableNamed(const char* name, unsigned flag) __attribute__((force_align_arg_pointer));
    static void EnableDoorGroup() __attribute__((force_align_arg_pointer));
    static void ResetBarriersAndGroups() __attribute__((force_align_arg_pointer));
    // Native entries borrow the already observed requested-key table only.
    static void NFS_THISCALL RememberRequestedKey(VisibleSectionManager*, unsigned value) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ForgetRequestedKey(VisibleSectionManager*, unsigned value) __attribute__((force_align_arg_pointer));
    static void Disable(unsigned key);
    static void DisableAll();
private:
    static SceneryGroup* Find(unsigned key);
};
void NFS_THISCALL RetagSceneryGroup(SceneryGroup* group, unsigned char keep);
void NFS_THISCALL DisableSceneryGroupRendering(SceneryGroup* group);
}  // namespace nfs::world
