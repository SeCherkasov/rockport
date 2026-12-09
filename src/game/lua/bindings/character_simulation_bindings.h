#pragma once
#if defined(__x86_64__)
#include "game/lua/bindings/native_character_simulation.h"
#else

namespace nfs::lua {

// Script-facing placement, retirement and stimulus delivery share the same
// gameplay-character/vehicle lifetime; providers retain ownership of objects.
class CharacterSimulationBindings {
public:
    static void SpawnCharacter(void* character, void* instance, void* source,
                               float scale);
    static void UnspawnCharacter(void* character);
    static void SpawnCop(void* instance, const char* name, unsigned pursue,
                         unsigned roadblock);
    static void SendStimulus(void* character, const char* name);

private:
    struct SpawnArguments;
    struct StimulusArguments;
    static void SpawnCharacterIncoming(SpawnArguments* arguments);
    static void SpawnCopIncoming(SpawnArguments* arguments);
    static void SendStimulusIncoming(StimulusArguments* arguments);
};

} // namespace nfs::lua

#endif
