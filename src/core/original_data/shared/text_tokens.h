#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// These spellings are shared by independent consumers, including serialized keys.
extern NFS_COPY_READONLY char unknownLowercaseText[8] __asm__("unknownLowercaseText");
extern NFS_COPY_READONLY char unknownTitlecaseText[8] __asm__("unknownTitlecaseText");
extern NFS_COPY_READONLY char nameFieldToken[8] __asm__("nameFieldToken");
extern NFS_COPY_READONLY char shapeFieldToken[8] __asm__("shapeFieldToken");

using FileAndChunkToken = char[4];
extern NFS_COPY_READONLY FileAndChunkToken binaryReadFileMode __asm__("binaryReadFileMode");
extern NFS_COPY_READONLY FileAndChunkToken luaChunkSourceFormat __asm__("luaChunkSourceFormat");

using SharedClassToken = char[8];

extern NFS_COPY_READONLY SharedClassToken playerClassToken __asm__("playerClassToken");
extern NFS_COPY_READONLY SharedClassToken remapFieldToken __asm__("remapFieldToken");
using SharedToken12 = char[12];

extern NFS_COPY_READONLY SharedToken12 positionFieldToken __asm__("positionFieldToken");
using SharedToken8 = char[8];

extern NFS_COPY_READONLY SharedToken8 joinedNamesFormat __asm__("joinedNamesFormat");
extern NFS_COPY_READONLY SharedToken12 cinematicsResourceToken __asm__("cinematicsResourceToken");
extern NFS_COPY_READONLY SharedToken12 momentStreamEventToken __asm__("momentStreamEventToken");
using SharedToken16 = char[16];

extern NFS_COPY_READONLY SharedToken16 raceStartEventToken __asm__("raceStartEventToken");
extern NFS_COPY_READONLY SharedToken16 frontBarrierPartToken __asm__("frontBarrierPartToken");
extern NFS_COPY_READONLY SharedToken8 showFieldToken __asm__("showFieldToken");
using SharedErrorText = char[8];
extern NFS_COPY_READONLY SharedErrorText sharedErrorText __asm__("sharedErrorText");

using SharedToken4 = char[4];

extern NFS_COPY_READONLY SharedToken4 singleStringFormat __asm__("singleStringFormat");
extern NFS_COPY_READONLY SharedToken4 lineFeedToken __asm__("lineFeedToken");
extern NFS_COPY_READONLY SharedToken4 nosFieldToken __asm__("nosFieldToken");
extern NFS_COPY_READONLY SharedToken8 sphereShapeToken __asm__("sphereShapeToken");
extern NFS_COPY_READONLY SharedToken8 version16p2p1Token __asm__("version16p2p1Token");
extern NFS_COPY_READONLY SharedToken8 bodyFieldToken __asm__("bodyFieldToken");
extern NFS_COPY_READONLY SharedToken8 version16p1p0Token __asm__("version16p1p0Token");
extern NFS_COPY_READONLY SharedToken8 initFieldToken __asm__("initFieldToken");
extern NFS_COPY_READONLY SharedToken12 safehouseLocationToken __asm__("safehouseLocationToken");
extern NFS_COPY_READONLY SharedToken8 e3DemoToken __asm__("e3DemoToken");
extern NFS_COPY_READONLY SharedToken8 twoLineTextFormat __asm__("twoLineTextFormat");
extern NFS_COPY_READONLY SharedToken8 numberedNameFormat __asm__("numberedNameFormat");
extern NFS_COPY_READONLY SharedToken8 joinedPathFormat __asm__("joinedPathFormat");
extern NFS_COPY_READONLY SharedToken8 namedValueFormat __asm__("namedValueFormat");
extern NFS_COPY_READONLY SharedToken8 movieFieldToken __asm__("movieFieldToken");
extern NFS_COPY_READONLY SharedToken8 doneStatusToken __asm__("doneStatusToken");
extern NFS_COPY_READONLY SharedToken8 uppercaseBinExtension __asm__("uppercaseBinExtension");
extern NFS_COPY_READONLY SharedToken12 terminateEventToken __asm__("terminateEventToken");
extern NFS_COPY_READONLY SharedToken8 introEventToken __asm__("introEventToken");
extern NFS_COPY_READONLY SharedToken8 sizeFieldToken __asm__("sizeFieldToken");
extern NFS_COPY_READONLY SharedToken8 englishLanguageName __asm__("englishLanguageName");

extern NFS_COPY_READONLY SharedToken8 unknownUppercaseText __asm__("unknownUppercaseText");

namespace raw {
extern unsigned char reflectionTextAttributeName[] __asm__("reflectionTextAttributeName");
extern unsigned char colonSeparator[] __asm__("colonSeparator");
extern unsigned char dotSeparator[] __asm__("dotSeparator");
extern unsigned char binaryReadFileMode[] __asm__("binaryReadFileMode");
extern unsigned char luaChunkSourceFormat[] __asm__("luaChunkSourceFormat");
extern unsigned char unknownLowercaseText[] __asm__("unknownLowercaseText");
extern unsigned char unknownTitlecaseText[] __asm__("unknownTitlecaseText");
extern unsigned char nameFieldToken[] __asm__("nameFieldToken");
extern unsigned char shapeFieldToken[] __asm__("shapeFieldToken");
extern unsigned char playerClassToken[] __asm__("playerClassToken");
extern unsigned char remapFieldToken[] __asm__("remapFieldToken");
extern unsigned char positionFieldToken[] __asm__("positionFieldToken");
extern unsigned char joinedNamesFormat[] __asm__("joinedNamesFormat");
extern unsigned char cinematicsResourceToken[] __asm__("cinematicsResourceToken");
extern unsigned char momentStreamEventToken[] __asm__("momentStreamEventToken");
extern unsigned char raceStartEventToken[] __asm__("raceStartEventToken");
extern unsigned char frontBarrierPartToken[] __asm__("frontBarrierPartToken");
extern unsigned char showFieldToken[] __asm__("showFieldToken");
extern unsigned char singleStringFormat[] __asm__("singleStringFormat");
extern unsigned char lineFeedToken[] __asm__("lineFeedToken");
extern unsigned char nosFieldToken[] __asm__("nosFieldToken");
extern unsigned char sphereShapeToken[] __asm__("sphereShapeToken");
extern unsigned char version16p2p1Token[] __asm__("version16p2p1Token");
extern unsigned char bodyFieldToken[] __asm__("bodyFieldToken");
extern unsigned char version16p1p0Token[] __asm__("version16p1p0Token");
extern unsigned char initFieldToken[] __asm__("initFieldToken");
extern unsigned char safehouseLocationToken[] __asm__("safehouseLocationToken");
extern unsigned char e3DemoToken[] __asm__("e3DemoToken");
extern unsigned char twoLineTextFormat[] __asm__("twoLineTextFormat");
extern unsigned char numberedNameFormat[] __asm__("numberedNameFormat");
extern unsigned char joinedPathFormat[] __asm__("joinedPathFormat");
extern unsigned char namedValueFormat[] __asm__("namedValueFormat");
extern unsigned char movieFieldToken[] __asm__("movieFieldToken");
extern unsigned char doneStatusToken[] __asm__("doneStatusToken");
extern unsigned char uppercaseBinExtension[] __asm__("uppercaseBinExtension");
extern unsigned char terminateEventToken[] __asm__("terminateEventToken");
extern unsigned char introEventToken[] __asm__("introEventToken");
extern unsigned char sizeFieldToken[] __asm__("sizeFieldToken");
extern unsigned char englishLanguageName[] __asm__("englishLanguageName");
extern unsigned char unknownUppercaseText[] __asm__("unknownUppercaseText");
}  // namespace raw

namespace at {
inline constexpr unsigned reflectionTextAttributeName = 0x00893cccu;
inline constexpr unsigned colonSeparator = 0x00893ce0u;
inline constexpr unsigned dotSeparator = 0x00893ce4u;
inline constexpr unsigned binaryReadFileMode = 0x008a4814u;
inline constexpr unsigned luaChunkSourceFormat = 0x008a4818u;
inline constexpr unsigned unknownLowercaseText = 0x008b0478u;
inline constexpr unsigned unknownTitlecaseText = 0x008b2a54u;
inline constexpr unsigned nameFieldToken = 0x008b4cbcu;
inline constexpr unsigned shapeFieldToken = 0x008b4cf4u;
inline constexpr unsigned playerClassToken = 0x008b426cu;
inline constexpr unsigned remapFieldToken = 0x008b46ecu;
inline constexpr unsigned positionFieldToken = 0x00892e94u;
inline constexpr unsigned joinedNamesFormat = 0x00893b40u;
inline constexpr unsigned cinematicsResourceToken = 0x00894940u;
inline constexpr unsigned momentStreamEventToken = 0x00894b20u;
inline constexpr unsigned raceStartEventToken = 0x00897200u;
inline constexpr unsigned frontBarrierPartToken = 0x00899654u;
inline constexpr unsigned showFieldToken = 0x0089da48u;
inline constexpr unsigned singleStringFormat = 0x008941f8u;
inline constexpr unsigned lineFeedToken = 0x00894304u;
inline constexpr unsigned nosFieldToken = 0x008953c4u;
inline constexpr unsigned sphereShapeToken = 0x00899ca8u;
inline constexpr unsigned version16p2p1Token = 0x0089b0c8u;
inline constexpr unsigned bodyFieldToken = 0x0089e2c4u;
inline constexpr unsigned version16p1p0Token = 0x008a0488u;
inline constexpr unsigned initFieldToken = 0x008a051cu;
inline constexpr unsigned safehouseLocationToken = 0x008a055cu;
inline constexpr unsigned e3DemoToken = 0x008a06fcu;
inline constexpr unsigned twoLineTextFormat = 0x008a0da4u;
inline constexpr unsigned numberedNameFormat = 0x008a0dacu;
inline constexpr unsigned joinedPathFormat = 0x008a1dc0u;
inline constexpr unsigned namedValueFormat = 0x008a26e0u;
inline constexpr unsigned movieFieldToken = 0x008a2ef0u;
inline constexpr unsigned doneStatusToken = 0x008a3878u;
inline constexpr unsigned uppercaseBinExtension = 0x008a3ae8u;
inline constexpr unsigned terminateEventToken = 0x008a7630u;
inline constexpr unsigned introEventToken = 0x008a7d78u;
inline constexpr unsigned sizeFieldToken = 0x008aeb6cu;
inline constexpr unsigned englishLanguageName = 0x00897a04u;
inline constexpr unsigned unknownUppercaseText = 0x008a06d4u;
}  // namespace at

}  // namespace nfs::copy
