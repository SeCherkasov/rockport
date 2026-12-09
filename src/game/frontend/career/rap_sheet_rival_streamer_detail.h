#pragma once


#include "game/frontend/career/rap_sheet_rival_streamer.h"
#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void MarkSubtree(void* node);
void ClearSubtree(void* node);

namespace rival_streamer_detail {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
inline volatile RapSheetRivalStreamer& Fields(RapSheetRivalStreamer* reader) {
    return *reader;
}
inline void* WorldStreamer() { return &::nfs::world::TrackStreamer::Current(); }
inline volatile unsigned char& RaceReservation() {
    return static_cast<volatile ::nfs::world::TrackStreamer&>(::nfs::world::TrackStreamer::Current()).field_2b1;
}
inline const char* PackName() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089C3E4));
}

// Immediate pack/streamer boundaries retain their existing bodies and ABI.
using ReserveFn = void NFS_THISCALL(void*, unsigned, void (*)(void*), void*);
void ReserveMemory(RapSheetRivalStreamer* reader);
void OpenPack(RapSheetRivalStreamer* reader);
void ReleasePack(RapSheetRivalStreamer* reader);
void SubmitTextures(RapSheetRivalStreamer* reader, int index);
unsigned BindWidgets(RapSheetRivalStreamer* reader, unsigned index, void* portrait,
                     void* description, void* extra);
}
int NFS_THISCALL CalculateRivalTextures(RapSheetRivalStreamer*, unsigned*, int);
}  // namespace nfs::frontend

namespace nfs::str { unsigned HashFormatted(const char* format, ...); }
