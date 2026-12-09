#include <bit>

#include "game/anim/controllers/character_controller.h"
#include "game/anim/scenes/scene_playback.h"
#include "game/math/precision_arithmetic.h"
#include "game/world/render/matrix_multiply.h"

namespace nfs::anim {
void PublishSceneFrameRange(ScenePlaybackRange& range) {
    math::WithPrecision([&]<class Real> {
        const int first = range.firstFrame;
        range.startTime =
            math::StoreCalculation32(math::IntegerFloatProduct<Real>(first, .033333335f));
        const int last = range.lastFrame;
        range.endTime =
            math::StoreCalculation32(math::IntegerFloatProduct<Real>(last, .033333335f));
    });
}
bool BindScenePlaybackRange(ScenePlaybackRange& range) {
    if (range.bound == 0) {
        range.pendingStart = 1;
        PublishSceneFrameRange(range);
        range.bindCars(range.owner);
        range.bound = 1;
    }
    return true;
}
// 4507C0: reverse entity callbacks precede the next elapsed-time publication.
void UpdateSceneTime(ScenePlayback& scene, const volatile unsigned& timeWord) {
    if (!scene.calls.active(scene)) {
        if (scene.playbackState == 1) {
            const unsigned zero = 0;
            UpdateSceneCars(scene, zero);
        }
        return;
    }
    auto* node = scene.entities.previous;
    while (node != &scene.entities) {
        void* const entity = node->owner;
        const unsigned step = scene.previousStepWord;
        node->update(entity, step);
        node = node->previous;
    }
    const int state = scene.definitionState;
    if (state == 0 || state == 2 || state == 4) {
        volatile float length = static_cast<float>(scene.calls.length(scene));
        const auto position = scene.calls.position(scene);
        if (position < length) {
            const unsigned char advanced = scene.calls.advance(scene);
            if (state == 0 && advanced != 0) scene.pendingStart = 0;
        }
    }
    math::WithPrecision([&]<class Real> {
        const math::Calculation elapsed = std::bit_cast<float>(scene.elapsedWord);
        const unsigned incoming = timeWord;
        const auto sum = math::RoundCalculation<Real>(
            elapsed + std::bit_cast<float>(scene.previousStepWord));
        scene.previousStepWord = incoming;
        scene.elapsedWord = std::bit_cast<unsigned>(math::StoreCalculation32(sum));
    });
}
// 44FF50: property gates and the complete controller-to-placement chain.
void UpdateSceneCars(ScenePlayback& scene, const volatile unsigned& timeWord) {
    const auto* enabled = scene.calls.property(scene, 1u);
    if (!enabled || *enabled == 0) return;
    const auto* stopAtEnd = scene.calls.property(scene, 2u);
    if (stopAtEnd && *stopAtEnd != 0 &&
        std::bit_cast<float>(scene.elapsedWord) > scene.endTime) {
        scene.calls.unbindCars(scene);
        return;
    }
    const unsigned step = timeWord;
    if(scene.calls.updateCars){scene.calls.updateCars(scene,step);return;}
    for (unsigned index = 0; index < scene.carCount; ++index) {
        auto& slot = scene.cars[index];
        CAnimCtrl* const controller = slot.controller;
        if (!controller || slot.number < 0) continue;
        controller->AdvanceWord(step);
        controller->UpdatePose(1u);
        PlaceSceneCar(scene, index, *controller, step);
    }
}
// 44B040: the collision and car interfaces are borrowed output boundaries.
void PlaceSceneCar(ScenePlayback& scene, const volatile unsigned& index,
                   CAnimCtrl& controller, const volatile unsigned& timeWord) {
    alignas(16) math::Matrix4 matrix;
    math::CopyMatrix4x4_444fe0(&matrix, controller.matrices + 0x40);
    // 45ECF0 swaps arguments two and three before eMulMatrix.
    world::eMulMatrix(&matrix, &matrix, &scene.initialMatrix);
    world::eMulMatrix(&matrix, &matrix, &scene.offsetMatrix);
    matrix.ChangeSceneBasis(matrix);
    float height = 0;
    if (scene.calls.height(scene, matrix.rows[3], &height)) {
        math::WithPrecision([&]<class Real> {
            matrix.rows[3][1] = math::StoreCalculation32(
                math::RoundCalculation<Real>(math::Calculation(height) + 5.0f));
        });
    }
    auto& slot = scene.cars[index];
    const unsigned first = slot.placementCount == 0;
    void* const car = scene.calls.carInterface(slot.car);
    if (car) {
        const unsigned step = timeWord;
        if (!scene.calls.place(car, &matrix.rows[0][0], first, step))
            slot.placementCount = ~0u;
    }
    slot.placementCount = slot.placementCount + 1u;
}
// 450940.
void ReleaseSceneCars(ScenePlayback& scene, const volatile unsigned& timeWord) {
    for (unsigned i = 0; i < scene.carCount; ++i) {
        auto& slot = scene.cars[i];
        auto* controller = slot.controller;
        slot.placementCount = 0;
        if (!controller) continue;
        controller->cursorWord = 0;
        controller->AdvanceWord(0);
        controller->UpdatePose(1);
    }
    UpdateSceneCars(scene, timeWord);
}
// 450BE0.
void SeekSceneTime(ScenePlayback& scene, const volatile unsigned& timeWord) {
    const unsigned captured = timeWord;
    auto* node = scene.entities.previous;
    while (node != &scene.entities) {
        node->seek(node->owner, captured);
        node = node->previous;
    }
    ReleaseSceneCars(scene, captured);
    scene.elapsedWord = timeWord;
    scene.previousStepWord = 0;
}
}  // namespace nfs::anim
