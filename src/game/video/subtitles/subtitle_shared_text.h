#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::video {

struct SubtitleRightAndRoomField {
    char right[8];
    char roomFieldG[4];
};
static_assert(sizeof(SubtitleRightAndRoomField) == 12);
static_assert(offsetof(SubtitleRightAndRoomField, roomFieldG) == 8);

struct SubtitleDimensionsAndRoomFields {
    char width[8];
    char roomFieldY[4];
    char roomFieldX[4];
};
static_assert(sizeof(SubtitleDimensionsAndRoomFields) == 16);
static_assert(offsetof(SubtitleDimensionsAndRoomFields, roomFieldY) == 8);
static_assert(offsetof(SubtitleDimensionsAndRoomFields, roomFieldX) == 12);

extern NFS_COPY_READONLY SubtitleRightAndRoomField subtitleRightAndRoomField __asm__("subtitleRightAndRoomField");
extern NFS_COPY_READONLY SubtitleDimensionsAndRoomFields subtitleDimensionsAndRoomFields __asm__("subtitleDimensionsAndRoomFields");

inline const char* SubtitleRight() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C2740));
#else
    return subtitleRightAndRoomField.right;
#endif
}

inline const char* SubtitleWidth() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C276C));
#else
    return subtitleDimensionsAndRoomFields.width;
#endif
}

inline const char* RoomFieldG() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C2740, 8));
#else
    return subtitleRightAndRoomField.roomFieldG;
#endif
}

inline const char* RoomFieldY() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C276C, 8));
#else
    return subtitleDimensionsAndRoomFields.roomFieldY;
#endif
}

inline const char* RoomFieldX() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C276C, 12));
#else
    return subtitleDimensionsAndRoomFields.roomFieldX;
#endif
}

}  // namespace nfs::video
