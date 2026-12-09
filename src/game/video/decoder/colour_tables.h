#pragma once

namespace nfs::video {

struct VideoColourEntry { short lane[4]; };
static_assert(sizeof(VideoColourEntry) == 8);

void BuildColourTables(VideoColourEntry* luma, VideoColourEntry* blue,
                       VideoColourEntry* red, unsigned& swapped);
void Pack_7f9173(const unsigned char* luma, const unsigned char* blue,
                 const unsigned char* red, unsigned* destination,
                 const unsigned* end);
}
