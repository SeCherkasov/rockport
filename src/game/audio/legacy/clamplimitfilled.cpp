#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"

// Six bodies out of one database entry. The entry runs 0x0081A7E0..0x0081A97F
// and is called a single 416-byte function there, but it is not one: it is six
// small functions laid end to end with no padding between them, followed by
// the one that uses them. The last of the seven -- 0x0081A86B -- is the real
// work, and it says plainly what the six are. It writes their addresses into
// the objects it builds:
//
//   mov DWORD PTR [edi+0x8], 0x81A80F
//   mov DWORD PTR [edi+0x10],0x81A801
//   mov DWORD PTR [edi+0x8], 0x81A81B
//   mov DWORD PTR [edi+0x10],0x81A841
//
// each followed by the object's own address in the next word. So four of the
// six are callbacks stored beside the thing they act on, of the shape
// `f(value, target)`, and they are reached only through those slots. Replacing
// them is safe for exactly that reason: the slot keeps holding the original
// address and the jump we write there sends the call on to us, which is what
// the game would have done anyway.
//
// The remaining two -- 0x0081A7E0 and 0x0081A7F4 -- are not written into any
// slot in this entry and are reached from elsewhere. They are taken here on
// the same footing: whole functions, entered at their first instruction, ended
// by their own `ret`.
//
// None of the six calls anything, none reads a register it did not write, and
// every one of them ends in a plain `ret` -- so all six are cdecl and all six
// leave their arguments to the caller. The seventh body is not taken; the note
// at the foot of this file says why.
//
// What the six share is a shape: a small record with a count held in one byte
// and a run of words after it. 0x0081A81B fills the run at +0x14 behind the
// count at +0x10; 0x0081A841 fills the run at +0x1C behind the count at +0x18
// and then raises the byte at +0x19; and 0x0081A7F4 takes that same byte at
// +0x19 away again. The two are a pair: one marks the record as filled, the
// other asks whether it was and clears the mark in the asking.

namespace nfs::audio {

namespace {

// The multiplication the original does with `imul`, on the bits rather than on
// the values. Two counts whose product does not fit are not this function's
// business -- it clamps afterwards -- but a signed `*` that overflows is
// undefined, and the clamp would then be free to disappear along with it.
inline int Product(int value, int factor) {
    return static_cast<int>(static_cast<unsigned>(value) *
                            static_cast<unsigned>(factor));
}

}  // namespace

// 0x0081A7E0. How many entries can actually be asked for: the stride at +0x08
// times the count at +0x04, held down to the limit at +0x00.
//
// Both the multiplication and the clamp are signed in the original -- `imul`
// and `jle` -- so a negative limit wins over any product, and that is kept.
int SNDAEMSI_updatemultiplymax(const int* record) {
    const int wanted = Product(record[2], record[1]);
    const int limit = record[0];
    return wanted <= limit ? wanted : limit;
}

// 0x0081A7F4. Reads the byte at +0x19 and clears it in the same breath: the
// answer is what the flag was, and after the call it is not set any more.
//
// The original answers with `movzx`, so the whole of eax is the byte with
// nothing above it. Returning `unsigned char` says the same thing and GCC
// writes the same `movzx`.
unsigned char UpdateFunction(unsigned char* record) {
    const unsigned char held = record[0x19];
    record[0x19] = 0;
    return held;
}

// 0x0081A801. Callback: takes the word `value` points at and puts it at +0x18
// of the target. Written into a slot at +0x10 of the target by 0x0081A86B,
// with the target itself in the word after it.
void StoreWordAt18_81a801(const int* value, void* target) {
    *reinterpret_cast<int*>(static_cast<unsigned char*>(target) + 0x18) =
        *value;
}

// 0x0081A80F. Callback: puts one at +0x10 of the target and does not look at
// its first argument at all. The original reads only [esp+8]; the first slot
// is there because every callback in this entry is called the same way, not
// because this one has any use for it.
void RaiseWordAt10_81a80f(const void* /*value*/, void* target) {
    *reinterpret_cast<int*>(static_cast<unsigned char*>(target) + 0x10) = 1;
}

// 0x0081A81B. Callback: copies as many words out of `values` as the byte at
// +0x10 of the target says, into the run starting at +0x14.
//
// The count is read again on every turn and not once into a bound. That is the
// original's doing -- `movzx esi,BYTE PTR [eax+0x10]` sits inside the loop --
// and it matters, because the run being written and the count being read are
// four bytes apart in the same record: a count of five or more has the copy
// walking over the count's own neighbours, and whether the loop then ends
// early is decided by what was copied. Written with the count hoisted, that
// would stop being true.
//
// A count of zero copies nothing, and the original tests it as an unsigned
// byte against zero before entering the loop rather than falling into it.
void CopyWordsAt14_81a81b(const int* values, unsigned char* target) {
    if (target[0x10] == 0) {
        return;
    }

    int* out = reinterpret_cast<int*>(target + 0x14);
    int index = 0;
    do {
        *out = values[index];
        const int count = target[0x10];
        ++index;
        ++out;
        if (index >= count) {
            break;
        }
    } while (true);
}

// 0x0081A841. The same as 0x0081A81B one field along -- the count at +0x18 and
// the run at +0x1C -- and then it sets the byte at +0x19, which is the flag
// 0x0081A7F4 takes away.
//
// The flag is raised whether or not anything was copied: the original's
// `jbe` on a count of zero jumps past the loop and lands on the store, not on
// the `ret`. So "filled" here means "asked to fill", not "filled with
// something".
void CopyWordsAt1c_81a841(const int* values, unsigned char* target) {
    if (target[0x18] != 0) {
        int* out = reinterpret_cast<int*>(target + 0x1c);
        int index = 0;
        do {
            *out = values[index];
            const int count = target[0x18];
            ++index;
            ++out;
            if (index >= count) {
                break;
            }
        } while (true);
    }

    target[0x19] = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081a7e0, nfs::audio::SNDAEMSI_updatemultiplymax);
NFS_DIAGNOSTIC_CODE(0x0081a7e0, nfs::audio::SNDAEMSI_updatemultiplymax);
NFS_BIND_CODE(0x0081a7f4, nfs::audio::UpdateFunction);
NFS_DIAGNOSTIC_CODE(0x0081a7f4, nfs::audio::UpdateFunction);
NFS_BIND_CODE(0x0081a801, nfs::audio::StoreWordAt18_81a801);
NFS_DIAGNOSTIC_CODE(0x0081a801, nfs::audio::StoreWordAt18_81a801);
NFS_BIND_CODE(0x0081a80f, nfs::audio::RaiseWordAt10_81a80f);
NFS_DIAGNOSTIC_CODE(0x0081a80f, nfs::audio::RaiseWordAt10_81a80f);
NFS_BIND_CODE(0x0081a81b, nfs::audio::CopyWordsAt14_81a81b);
NFS_DIAGNOSTIC_CODE(0x0081a81b, nfs::audio::CopyWordsAt14_81a81b);
NFS_BIND_CODE(0x0081a841, nfs::audio::CopyWordsAt1c_81a841);
NFS_DIAGNOSTIC_CODE(0x0081a841, nfs::audio::CopyWordsAt1c_81a841);
