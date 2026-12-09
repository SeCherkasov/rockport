#pragma once

#include "core/original.h"

namespace nfs::attrib {

// 0x00440330: ECX is the pursuit base, one raw context word, ret 0x4.
// The callers ignore the reply; the selected constructor receives context.
void NFS_THISCALL RemakeGoalByKind_440330(void* self, void* context);

// Pit: one unused context word, ret 0x4. BoxIn/RollingBlock: an unused
// context word followed by the provider interface, ret 0x8. EAX is self.
void* NFS_THISCALL PitFormation_PitFormation(void* self, void* context);
void* NFS_THISCALL RollingBlockFormation_RollingBlockFormation(void* self,
                                                            void* context,
                                                            void* provider);

// Each constructor takes ECX and one unused raw DWORD, returns self in EAX,
// and clears that word with ret 0x4.
void* NFS_THISCALL FollowFormation_FollowFormation(void* self, unsigned context);
void* NFS_THISCALL HerdFormation_HerdFormation(void* self, unsigned context);
void* NFS_THISCALL StaggerFollowFormation_StaggerFollowFormation(void* self,
                                                               unsigned context);

}  // namespace nfs::attrib
