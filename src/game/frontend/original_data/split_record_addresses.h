#pragma once

namespace nfs::copy {

namespace raw {
extern unsigned char heatMultiplierLabelFormat[] __asm__("heatMultiplierLabelFormat");
extern unsigned char overrevShiftMeterCaption[] __asm__("overrevShiftMeterCaption");
extern unsigned char minimapTrackingElementName[] __asm__("minimapTrackingElementName");
extern unsigned char trackHudLayoutResourceFormat[] __asm__("trackHudLayoutResourceFormat");
extern unsigned char screenPassShortScale[] __asm__("screenPassShortScale");
extern unsigned char installationSettingOffText[] __asm__("installationSettingOffText");
}  // namespace raw

namespace at {
inline constexpr unsigned heatMultiplierLabelFormat = 0x008A04A0u;
inline constexpr unsigned overrevShiftMeterCaption = 0x008A05C8u;
inline constexpr unsigned minimapTrackingElementName = 0x008A0D68u;
inline constexpr unsigned trackHudLayoutResourceFormat = 0x008A0DC0u;
inline constexpr unsigned screenPassShortScale = 0x008AF2BCu;
inline constexpr unsigned installationSettingOffText = 0x008AF5D4u;
}  // namespace at

}  // namespace nfs::copy
