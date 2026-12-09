#include "game/sim/player/local_player.h"

namespace nfs::sim {
void* LocalPlayer::GetForceFeedback() const { return feedback; }
void* LocalPlayer::GetSteeringDevice() const { return steeringInput; }
void LocalPlayer::SetRenderPort(unsigned port) { renderPort = port; }
unsigned LocalPlayer::GetRenderPort() const { return renderPort; }
int LocalPlayer::GetSettingsIndex() const { return settingsIndex; }
void LocalPlayer::SetSettingsIndex(int index) { settingsIndex = index; }
void* LocalPlayer::GetHud() const { return hud; }
int LocalPlayer::GetControllerPort() const { return controllerPort; }
unsigned char LocalPlayer::InGameBreaker() const { return gameBreakerEnabled; }
}  // namespace nfs::sim
