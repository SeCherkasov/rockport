#include "game/video/decoder/vp6_macroblock_decoder.h"
#include "game/video/vp6/vp6_frame_decoder.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::sweep44 {
void RebuildOrder_8001d8(void* decoder, const unsigned char* ranks);
unsigned ReadRawField_801332(void* coder, int count);
void ResetBlockRecords_800899(void* decoder);
void ResetRecords_800825(void* decoder);
void ReadHeader_800650(void* decoder, unsigned char keyframe);
void UpdateMvProbabilities_80891b(void* decoder);
}  // namespace nfs::sweep44

namespace nfs::video {
void BuildScreenPanels_800478(void* decoder);
void ReadColours_808cd4(unsigned char* decoder);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Field800ecc(void* decoder, unsigned offset) {
    return static_cast<unsigned char*>(decoder) + offset;
}

}  // namespace

// 0x00800ECC, 468 bytes. Decodes one frame of the video decoder. The row
// and column counts at +0x22C and +0x230 are taken before anything else.
// With the key flag byte +0x1AC set, 0x00808CD4 and 0x0080891B run and
// +0x3A0 is cleared; otherwise the frame tables are reset from .rdata --
// 0x50 bytes at +0x730 from 0x008C5908, the words +0x70A and +0x708 from
// 0x008C553C and 0x008C5540, 14 bytes at +0x70C from 0x008C551C, 16 at
// +0x720 from 0x008C552C, eleven 0x80 bytes at +0x680 and at +0x68B, the
// map [+0x6F4] filled with 1 over [+0x228] bytes, and 0x40 bytes at +0x640
// from 0x008C4D10 when +0x1DC is 1, else 0x008C4CD0, handed to 0x008001D8.
// Then the header (0x00800650), the 64 bytes at +0x580 looked up from +0x5C0
// in the dword table [[+0x13C]+0x13C], 0x00800478 when +0x4524 is set, and
// with +0x1DC equal to 1 an eight-bit field into +0x6EC. 0x00800899 runs,
// the 0xC0 words at [+0x04] and +0x4528..+0x4534 are cleared, and every
// inner macroblock (rows and columns 3 up to the count less 3, unsigned)
// is decoded by 0x00807DC3 after a per-row reset (0x00800825). Called by
// 0x007FC3B4, which does not read eax. Cdecl, one stack word, bare `ret`.
void Vp6FrameDecoder::DecodeFrameBlocks(void* decoder) {
    const unsigned rows = At<unsigned>(decoder, 0x22c);
    const unsigned columns = At<unsigned>(decoder, 0x230);
    if (At<unsigned char>(decoder, 0x1ac) != 0) {
        ReadColours_808cd4(static_cast<unsigned char*>(decoder));
        // The original pushes the keyframe byte as a second word; this
        // routine only reads the decoder pointer.
        sweep44::UpdateMvProbabilities_80891b(decoder);
        At<int>(decoder, 0x3a0) = 0;
    } else {
        ::nfs::CopyWords(Field800ecc(decoder, 0x730),
                         reinterpret_cast<const void*>(NFS_AT(rdata_008C559D, 0x36b)), 0x14);
        At<unsigned short>(decoder, 0x70a) =
            Global<unsigned short>(NFS_AT(rdata_008C553C));
        ::nfs::CopyBlock(Field800ecc(decoder, 0x70c),
                         reinterpret_cast<const void*>(NFS_AT(rdata_008C52B8, 0x264)), 14);
        At<unsigned short>(decoder, 0x708) =
            Global<unsigned short>(NFS_AT(rdata_008C5540));
        ::nfs::CopyWords(Field800ecc(decoder, 0x720),
                         reinterpret_cast<const void*>(NFS_AT(rdata_008C52B8, 0x274)), 4);
        ::nfs::FillBlock(Field800ecc(decoder, 0x680), 0x80808080u, 11);
        ::nfs::FillBlock(Field800ecc(decoder, 0x68b), 0x80808080u, 11);
        ::nfs::FillBlock(At<unsigned char*>(decoder, 0x6f4), 0x01010101u,
                         At<unsigned>(decoder, 0x228));
        const unsigned ranks =
            At<int>(decoder, 0x1dc) == 1 ? NFS_AT(rdata_008C4BC8, 0x148) : NFS_AT(rdata_008C4BC8, 0x108);
        unsigned char* const order = Field800ecc(decoder, 0x640);
        ::nfs::CopyWords(order, reinterpret_cast<const void*>(ranks), 0x10);
        sweep44::RebuildOrder_8001d8(decoder, order);
    }
    sweep44::ReadHeader_800650(decoder, At<unsigned char>(decoder, 0x1ac));
    for (unsigned index = 0; index < 0x40; ++index) {
        const unsigned char* const table = At<const unsigned char*>(
            At<void*>(decoder, 0x13c), 0x13c);
        At<unsigned char>(decoder, 0x580 + index) =
            table[At<unsigned char>(decoder, 0x5c0 + index) * 4u];
    }
    if (At<int>(decoder, 0x4524) != 0) {
        BuildScreenPanels_800478(decoder);
    }
    if (At<int>(decoder, 0x1dc) == 1) {
        At<unsigned>(decoder, 0x6ec) = static_cast<unsigned char>(
            sweep44::ReadRawField_801332(Field800ecc(decoder, 0x150), 8));
    }
    sweep44::ResetBlockRecords_800899(decoder);
    ::nfs::FillWords(At<void*>(decoder, 0x4), 0u, 0xc0);
    At<int>(decoder, 0x4528) = 0;
    At<int>(decoder, 0x452c) = 0;
    At<int>(decoder, 0x4530) = 0;
    At<int>(decoder, 0x4534) = 0;
    const unsigned lastRow = rows - 3u;
    if (lastRow <= 3u) {
        return;
    }
    const unsigned lastColumn = columns - 3u;
    for (unsigned row = 3; row < lastRow; ++row) {
        sweep44::ResetRecords_800825(decoder);
        for (unsigned column = 3; column < lastColumn; ++column) {
            Vp6MacroblockDecoder::DecodePasses(decoder, static_cast<int>(row),
                                               static_cast<int>(column));
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00800ecc, nfs::video::Vp6FrameDecoder::DecodeFrameBlocks);
NFS_DIAGNOSTIC_CODE(0x00800ecc, nfs::video::Vp6FrameDecoder::DecodeFrameBlocks);
