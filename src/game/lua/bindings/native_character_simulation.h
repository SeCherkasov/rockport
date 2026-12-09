#pragma once
namespace nfs::lua {
struct CharacterPlacementState {
    unsigned position[3], heading[3];
    float speed;
    unsigned sourceFirst[3], sourceSecond[3];
    unsigned short placementFlags;
    unsigned char flags;
};
struct CharacterPlacementSource { unsigned first[3], second[3]; };
struct CharacterSpawnArguments {
    void* volatile character;
    void* volatile instance;
    const CharacterPlacementSource* volatile source;
    volatile unsigned scale;
};
struct StimulusReceiver;
struct StimulusTable {
    void (*deliver)(StimulusReceiver*, unsigned hash, float time, unsigned, unsigned);
};
struct StimulusReceiver { StimulusTable* volatile table; };
struct CharacterSimulationSource {
    void* context;
    bool (*position)(void*, void* instance, unsigned* output);
    bool (*direction)(void*, void* instance, unsigned* output);
    CharacterPlacementState& (*state)(void*, void* character);
    void (*unspawn)(void*, void* character);
    void (*advanceSpawn)(void*, void* character);
    void (*addPending)(void*, void* character);
    void* (*spawnedVehicle)(void*, void* character);
    void* (*linkInterface)(void*, void* vehicle);
    void* (*linkedObject)(void*, void* link);
    void* (*receiverInterface)(void*, void* vehicle);
    StimulusReceiver* (*receiver)(void*, void* face);
};
void SpawnScriptCharacter(CharacterSpawnArguments&, const CharacterSimulationSource&);
void SendScriptStimulus(void* character, const char* volatile& name,
                        const CharacterSimulationSource&);
}
