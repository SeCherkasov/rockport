#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float sharedFloat11 __asm__("sharedFloat11");
extern NFS_COPY_READONLY float raceLengthMetresToMiles __asm__("raceLengthMetresToMiles");

namespace raw {
extern unsigned char animatingFlagName[] __asm__("animatingFlagName");
extern unsigned char leaderboardSessionDispatch[] __asm__("leaderboardSessionDispatch");
extern unsigned char longListFilterFormat[] __asm__("longListFilterFormat");
extern unsigned char loadedObjectVisitorTable[] __asm__("loadedObjectVisitorTable");
extern unsigned char objectVisibilitySetterTable[] __asm__("objectVisibilitySetterTable");
extern unsigned char languageKeyVisitorTable[] __asm__("languageKeyVisitorTable");
extern unsigned char formattedTextVisitorTable[] __asm__("formattedTextVisitorTable");
extern unsigned char lowercaseRToken[] __asm__("lowercaseRToken");
extern unsigned char asteriskToken[] __asm__("asteriskToken");
extern unsigned char saveDirectorySearchSuffix[] __asm__("saveDirectorySearchSuffix");
extern unsigned char sharedFloat11[] __asm__("sharedFloat11");
extern unsigned char itemTypeToggleName[] __asm__("itemTypeToggleName");
extern unsigned char raceLengthMetresToMiles[] __asm__("raceLengthMetresToMiles");
extern unsigned char onlineLapCountKey[] __asm__("onlineLapCountKey");
extern unsigned char onlineEventKey[] __asm__("onlineEventKey");
extern unsigned char gameRoomPlayerDetailsPackageName[] __asm__("gameRoomPlayerDetailsPackageName");
extern unsigned char onlineMSettingKey[] __asm__("onlineMSettingKey");
extern unsigned char gameRoomReadyFormat[] __asm__("gameRoomReadyFormat");
extern unsigned char zeroDigitToken[] __asm__("zeroDigitToken");
extern unsigned char friendDialoguePackageName[] __asm__("friendDialoguePackageName");
extern unsigned char twoWordsFormat[] __asm__("twoWordsFormat");
extern unsigned char onlinePlayerOptionsRingDispatch[] __asm__("onlinePlayerOptionsRingDispatch");
extern unsigned char notPresentText[] __asm__("notPresentText");
extern unsigned char chatArrowText[] __asm__("chatArrowText");
extern unsigned char onlineFeedbackBaseDispatch[] __asm__("onlineFeedbackBaseDispatch");
}  // namespace raw

namespace at {
inline constexpr unsigned animatingFlagName = 0x0089B340u;
inline constexpr unsigned leaderboardSessionDispatch = 0x0089B34Cu;
inline constexpr unsigned longListFilterFormat = 0x0089B350u;
inline constexpr unsigned loadedObjectVisitorTable = 0x0089B378u;
inline constexpr unsigned objectVisibilitySetterTable = 0x0089B380u;
inline constexpr unsigned languageKeyVisitorTable = 0x0089B388u;
inline constexpr unsigned formattedTextVisitorTable = 0x0089B390u;
inline constexpr unsigned lowercaseRToken = 0x0089B398u;
inline constexpr unsigned asteriskToken = 0x0089B6D8u;
inline constexpr unsigned saveDirectorySearchSuffix = 0x0089B6DCu;
inline constexpr unsigned sharedFloat11 = 0x0089D8D4u;
inline constexpr unsigned itemTypeToggleName = 0x0089D8D8u;
inline constexpr unsigned raceLengthMetresToMiles = 0x0089DCC8u;
inline constexpr unsigned onlineLapCountKey = 0x0089DCCCu;
inline constexpr unsigned onlineEventKey = 0x0089DCD0u;
inline constexpr unsigned gameRoomPlayerDetailsPackageName = 0x0089DD80u;
inline constexpr unsigned onlineMSettingKey = 0x0089DDA0u;
inline constexpr unsigned gameRoomReadyFormat = 0x0089DDE4u;
inline constexpr unsigned zeroDigitToken = 0x0089DDF0u;
inline constexpr unsigned friendDialoguePackageName = 0x0089E17Cu;
inline constexpr unsigned twoWordsFormat = 0x0089E228u;
inline constexpr unsigned onlinePlayerOptionsRingDispatch = 0x0089E230u;
inline constexpr unsigned notPresentText = 0x0089E2CCu;
inline constexpr unsigned chatArrowText = 0x0089E2D8u;
inline constexpr unsigned onlineFeedbackBaseDispatch = 0x0089E2DCu;
}  // namespace at

}  // namespace nfs::copy
