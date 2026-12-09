#include "game/anim/legacy/canimscene.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/anim/directory/scene_name_directory.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) SceneKeyTable {
    using Key = unsigned NFS_THISCALL(void*);
    Key* volatile key;
};
}

bool CAnimScene::HasActivePlayback() const {
    const int state = playbackState;
    return state != 0 && state != 1;
}

bool CAnimScene::Pause() {
    PauseResult();
    return true;
}

unsigned CAnimScene::PauseResult() {
    const unsigned state = static_cast<unsigned>(playbackState);
    if (state == 2u) {
        playbackState = 1;
        return 1u;
    }
    if (state == 0u || state == 1u) return 1u;
    // The physical entry promises AL=1; its other bits are the switch scratch.
    return ((state - 2u) & 0xffffff00u) | 1u;
}

void CAnimScene::CopyElapsedTimeWord(unsigned* output) const {
    volatile unsigned outputWord = reinterpret_cast<unsigned>(output);
    unsigned capturedOutput;
    CopyElapsedTimeArgument(outputWord, capturedOutput);
}

unsigned CAnimScene::CopyElapsedTimeArgument(const volatile unsigned& outputWord,
                                            unsigned& capturedOutput) const {
    const unsigned value = elapsedTimeWord;
    const unsigned output = outputWord;
    *reinterpret_cast<volatile unsigned*>(output) = value;
    capturedOutput = output;
    return value;
}

unsigned CAnimScene::GetName(char* output) {
    volatile unsigned outputWord = reinterpret_cast<unsigned>(output);
    return GetNameArgument(outputWord);
}

unsigned CAnimScene::GetNameArgument(const volatile unsigned& outputWord) {
    // Native pushes this captured output before invoking the virtual key getter.
    char* const output = reinterpret_cast<char*>(outputWord);
    const auto* const currentTable = reinterpret_cast<SceneKeyTable*>(table);
    SceneKeyTable::Key* const keyFunction = currentTable->key;
    const unsigned key = keyFunction(this);
    void* const directory = static_cast<void* const volatile&>(SceneChunk37060());
    return AnimationSceneDirectory::CopySceneName(
        static_cast<AnimationSceneDirectory*>(directory), key, output);
}
}  // namespace nfs::anim
