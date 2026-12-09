#pragma once

namespace nfs::render {
struct Emitter;
namespace xbox360_particles {
// Independent next-generation particles; baseline emitter storage is unchanged.
void BeginFrame();
void QueueEmitter(const Emitter& emitter);
void Update(float seconds);
void Render(void* view);
void UpdateCar(const void* car, const void* packet);
void QueueCar(const void* car);
void ForgetCar(const void* car);
void Reset();
void ReleaseStorage();
void* EmitterAttributeBase(void* handle);
void RefreshEmitterCurves(void* handle);
}
}
