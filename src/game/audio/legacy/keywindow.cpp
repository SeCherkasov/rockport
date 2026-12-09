#include "core/hook.h"
#include "core/original.h"

// 0x0049D800 -- one step of a keyed event track: the cursor is moved to the
// window [start, end] and every key inside it is handed to its listener.
// thiscall over six stack words, `ret 0x18`, no answer, and 0x004A6750 is the
// only caller -- a one-line method that supplies the cursor and the mark out
// of its own object (`[this+0x14]` and `[this+0x10]`) and the track out of
// `[this+0xc]`. zEAXSound.obj by the reference map, and the body next door at
// 0x0049DC20 is SFXCTL_AccelTrans::ShouldBeginAccelTrans, so the band is the
// sound engine.
//
// The track is a count at +0x4 and the keys themselves from +0x8 on, sixteen
// bytes each: the listener's slot number at +0x0, the time at +0x4, and eight
// bytes the listener reads out of the key it is given. The listener is looked
// up in the caller's table by that slot number, and it is called through slot
// 0 of its own vtable with the window's end, the key and the caller's context.
//
// MSVC unrolled both search loops four ways; the unrolled copies are the same
// comparison against the same value, so they are written here as the loops
// they were. What is not cosmetic is where each comparison sends a
// not-a-number, and all five are read at their own addresses:
//
//  * 0x0049D81A `test ah,0x5` with `jp` lets only "less" fall through, so an
//    unordered mark skips the rewind entirely.
//  * 0x0049D849 and its three unrolled twins: `test ah,0x41` with `jnp` take
//    the jump on "less" and "equal", so the walk back keeps going on "greater"
//    AND on unordered -- which is why the condition is spelled `!(time <=
//    start)` and not `time > start`.
//  * 0x0049D8D9 and its twins: the same mask with `je`, which leaves on
//    "greater" alone, so the walk forward keeps going on unordered too.
//  * 0x0049D956 `test ah,0x44` after `fucompp` leaves "equal" alone on the
//    fallthrough: of the four outcomes only that one raises an odd number of
//    the two masked bits.
//  * 0x0049DA69 `test ah,0x41` with `jp` sends "greater" and unordered out of
//    the firing loop, which is what `time <= end` says by itself.
//
// The cursor is written back at every stage, not once at the end, because the
// original does that too -- 0x0049D8B3, 0x0049D952, 0x0049DA44 and 0x0049DA94
// each store it -- and the listeners called in between are free to read it.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Slot 0 of the listener's own table: thiscall, three stack words. The first
// is the bit pattern of the window's end, which is how the original hands it
// over -- `push eax` out of the argument word, not through the coprocessor.
using ListenFn = void NFS_THISCALL(void* listener, unsigned endBits,
                                   void* key, void* context);

unsigned char* KeyAt(unsigned char* keys, int index) {
    return keys + static_cast<unsigned>(index) * 16u;
}

float KeyTime(unsigned char* keys, int index) {
    return *reinterpret_cast<const float*>(KeyAt(keys, index) + 4);
}

void Fire(unsigned char* keys, int index, unsigned endBits, void** listeners,
          void* context) {
    unsigned char* const key = KeyAt(keys, index);
    void* const listener =
        listeners[*reinterpret_cast<const int*>(key)];
    if (listener == nullptr) { return; }
    void** const table = *reinterpret_cast<void***>(listener);
    reinterpret_cast<ListenFn*>(table[0])(listener, endBits, key, context);
}

}  // namespace

void NFS_THISCALL StepKeyWindow_49d800(void* self, float start, float end,
                                       int* cursor, float* mark,
                                       void** listeners, void* context) {
    const int count = At<int>(self, 0x4u);
    unsigned char* const keys = Byte(self, 0x8u);
    const unsigned endBits = __builtin_bit_cast(unsigned, end);

    if (start < *mark) {
        int back = *cursor;
        while (back >= 0 && !(KeyTime(keys, back) <= start)) { --back; }
        *cursor = back + 1;
    }

    int at = *cursor;
    while (at < count && !(KeyTime(keys, at) > start)) { ++at; }
    *cursor = at;

    if (start == end) {
        if (at >= count) { *cursor = count - 1; }
        int back = *cursor;
        while (back >= 0 && !(KeyTime(keys, back) < end)) { --back; }
        *cursor = back + 1;
    } else if (end < start) {
        if (at < count) {
            for (int index = at; index < count; ++index) {
                Fire(keys, index, endBits, listeners, context);
            }
        }
        *cursor = 0;
    }

    int firing = *cursor;
    while (firing < count && KeyTime(keys, firing) <= end) {
        Fire(keys, firing, endBits, listeners, context);
        ++firing;
    }
    *cursor = firing;
    if (firing >= count) { *cursor = count - 1; }
    *mark = end;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049d800, nfs::audio::StepKeyWindow_49d800);
NFS_DIAGNOSTIC_CODE(0x0049d800, nfs::audio::StepKeyWindow_49d800);
