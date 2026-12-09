#include "game/audio/mixer/mixer_lifecycle.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void SpreadFrame_823104(void* channels, int samples);
}  // namespace nfs::audio



// 0x008233BC, 329 bytes, cdecl with two incoming words and a bare `ret`. One
// caller, 0x0082049E, and it does not read eax (`pop ecx; pop ecx; call
// 0x81E228` at 0x00820573), so the body answers nothing.
//
// The first word is an array of pointers -- one per slot, 0x009C2319 of them
// -- and the second the number of frames to mix. Frames go out in blocks of
// at most 0x100 at a time, and the byte at 0x009C231A picks which of the two
// ways of putting a block out is used.
//
// The frame is 0x38 bytes and holds three arrays back to back, which is what
// the offsets say: six pointers at [ebp-0x38], six more at [ebp-0x20], and an
// eight-byte order at [ebp-0x8]. The order is set to {1,0,0,0,0,0,0,0} on the
// way in -- `mov BYTE PTR [ebp-0x8],1` and the `stos` trio at 0x008233D4,
// which clear the seven bytes after it.
//
// Interleaved output, the byte at 0x009C231A set (0x008233DE):
//   The destination starts at the FIRST pointer of the incoming array and
//   nothing else of it is read. Every block lays the slot pointers out from
//   0x009C2428 with a stride of twice the block length, mixes with
//   0x00823104, then rewrites the order from the slot count -- two slots give
//   {1,0}, four give {3,0,2,1}, six give {4,1,0,5,3,2}, and any other count
//   leaves whatever stood there -- and hands the lot to 0x00825C0B. The
//   destination then advances by slots * frames * 2 bytes.
//   The `movzx eax,al` at 0x0082347A is still the slot count read at
//   0x0082342A, so the count goes out as the second word of that call.
//
// Planar output, the byte clear (0x008234AB):
//   The incoming pointers are copied into the frame -- one `rep movs DWORD`,
//   so ::nfs::CopyWords -- and each block mixes with 0x00823104 straight into
//   them, after which every pointer advances by the word at 0x009C231C.
//
// Both loops subtract a full 0x100 from the counter whatever the block was,
// so the last, short block ends them.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00823104, ours since audio/framespread.cpp: cdecl, two words.
using SpreadFn = void(void* channels, int samples);

// 0x00825C0B, not ours: cdecl, five words.
using InterleaveFn = void(int frames, unsigned slots, const unsigned char* order,
                          void* first, void* destination);

}  // namespace

void MixFrames_8233bc(void* const* sources, int frames) {
    unsigned char* laid[6];
    unsigned char* targets[6];
    unsigned char order[8] = {1, 0, 0, 0, 0, 0, 0, 0};

    if (Global<unsigned char>(NFS_AT(bss_009C231A)) != 0) {
        targets[0] = static_cast<unsigned char*>(sources[0]);
        if (frames <= 0) {
            return;
        }

        do {
            const int block = frames > 0x100 ? 0x100 : frames;

            const int slots = NFS_OBJ(bss_009C2319);
            if (slots > 0) {
                unsigned char* cursor = Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().adaptiveBlock));
                for (int slot = 0; slot < slots; ++slot) {
                    laid[slot] = cursor;
                    cursor += block * 2;
                }
            }

            ::nfs::Named<SpreadFn>(&::nfs::audio::SpreadFrame_823104)(laid, block);

            const unsigned char kind = NFS_OBJ(bss_009C2319);
            if (kind == 2) {
                order[0] = 1;
                order[1] = 0;
            } else if (kind == 4) {
                order[0] = 3;
                order[1] = 0;
                order[2] = 2;
                order[3] = 1;
            } else if (kind == 6) {
                order[0] = 4;
                order[1] = 1;
                order[2] = 0;
                order[3] = 5;
                order[4] = 3;
                order[5] = 2;
            }

            ::nfs::CodeAt<InterleaveFn>(0x00825c0bu)(block, kind, order,
                                                         laid[0], targets[0]);

            targets[0] += NFS_OBJ(bss_009C2319) * block * 2;
            frames -= 0x100;
        } while (frames > 0);
        return;
    }

    const int slots = NFS_OBJ(bss_009C2319);
    if (slots > 0) {
        ::nfs::CopyWords(targets, sources, static_cast<unsigned>(slots));
    }

    if (frames <= 0) {
        return;
    }

    do {
        const int block = frames > 0x100 ? 0x100 : frames;
        ::nfs::Named<SpreadFn>(&::nfs::audio::SpreadFrame_823104)(targets, block);

        const int count = NFS_OBJ(bss_009C2319);
        if (count > 0) {
            const unsigned step = NFS_OBJ(bss_009C231C);
            for (int slot = 0; slot < count; ++slot) {
                targets[slot] += step;
            }
        }

        frames -= 0x100;
    } while (frames > 0);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008233bc, nfs::audio::MixFrames_8233bc);
NFS_DIAGNOSTIC_CODE(0x008233bc, nfs::audio::MixFrames_8233bc);
