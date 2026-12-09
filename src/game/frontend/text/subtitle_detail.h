#pragma once
#include "core/original.h"
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
unsigned FindOrFallback(unsigned);
void NFS_THISCALL MarkTutorial_517b30(void*, const char*);
namespace subtitle_detail {
int FormatPath(char*, unsigned, const char*, const char*);
unsigned MakeCurrent(void*, void*);
unsigned KnownText(unsigned);
unsigned PublishText(void*, unsigned);
void ReadCoordinates(void*, unsigned*, unsigned*);
unsigned SetSecondCoordinate(void*, unsigned);
void SetCoordinates(void*, unsigned, unsigned);
unsigned QueueClear(void*, void*);
}  // namespace subtitle_detail
}  // namespace nfs::frontend
