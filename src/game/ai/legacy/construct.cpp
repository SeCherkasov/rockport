#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/goals/aiaction.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/attrib/instances/attrib.h"
#include "game/ai/racing/aiactionrace.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0042EDE0 (AIActionRace::AIActionRace in the reference map). Thiscall
// (self, parameters, second), `ret 0x8`, answers self; built by the pooled
// factory in newpooled.cpp (size 0xB0). The action base (0x00418D90) takes
// both arguments, the tables 0x00891090 and 0x00891088 go in, the fields
// +0x58..+0xAC are cleared but for the key 0xCCBEBC20 at +0x6C and 1.0 at
// +0x90. The owner (word 0 of the parameters) gives its slot 0x54 answer
// to +0x48 and interfaces 0x00404020, 0x00403F90, 0x00405240 and
// 0x004037E0 to +0x4C, +0x50, +0x54 and +0x74; +0x67 is cleared and the
// potentials computed (0x00428450). The EH frame only unwinds the base.
using RaceActionOwnerFn = void* NFS_THISCALL(void* owner);
using RaceActionFindFn = void* NFS_THISCALL(void* list, unsigned key);

void* NFS_THISCALL Construct_42ede0(void* self, void* parameters,
                                    unsigned second) {
    auto* const ai_action_race = static_cast<AIActionRace*>(self);
    ::nfs::ai::AIAction::Initialize(
        self, static_cast<const unsigned*>(parameters), second);
    ai_action_race->field_68 = 0u;
    ai_action_race->field_0 = NFS_AT(rdata_00891088, 0x8);
    ai_action_race->field_8 = NFS_AT(rdata_00891088);
    At<unsigned>(self, 0x58) = 0u;
    ai_action_race->field_5c = 0u;
    ai_action_race->field_60 = 0u;
    ai_action_race->field_64 = 0;
    ai_action_race->field_65 = 0;
    ai_action_race->field_6c = 0xccbebc20u;
    ai_action_race->field_70 = 0u;
    At<unsigned>(self, 0x78) = 0u;
    At<unsigned>(self, 0x7c) = 0u;
    At<unsigned>(self, 0x80) = 0u;
    At<unsigned>(self, 0x84) = 0u;
    At<unsigned>(self, 0x88) = 0u;
    At<unsigned>(self, 0x8c) = 0u;
    At<unsigned>(self, 0x90) = 0x3f800000u;
    At<unsigned>(self, 0x94) = 0u;
    At<unsigned>(self, 0x98) = 0u;
    At<unsigned>(self, 0x9c) = 0u;
    At<unsigned>(self, 0xa0) = 0u;
    At<unsigned>(self, 0xa4) = 0u;
    At<unsigned>(self, 0xa8) = 0u;
    At<unsigned>(self, 0xac) = 0u;
    void* const owner = At<void*>(parameters, 0x0);
    ai_action_race->field_48 = Slot<RaceActionOwnerFn>(owner, 0x54)(owner);
    ai_action_race->field_4c = ::nfs::Named<RaceActionFindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(parameters, 0x0), 0x4), CodeAddress(0x00404020u));
    ai_action_race->field_50 = ::nfs::Named<RaceActionFindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(parameters, 0x0), 0x4), CodeAddress(0x00403f90u));
    ai_action_race->field_54 = ::nfs::Named<RaceActionFindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(parameters, 0x0), 0x4), CodeAddress(0x00405240u));
    ai_action_race->field_74 = ::nfs::Named<RaceActionFindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(parameters, 0x0), 0x4), CodeAddress(0x004037e0u));
    ai_action_race->field_67 = 0;
    ai_action_race->ComputePotentials();
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0042ede0, nfs::ai::Construct_42ede0);
NFS_DIAGNOSTIC_CODE(0x0042ede0, nfs::ai::Construct_42ede0);
