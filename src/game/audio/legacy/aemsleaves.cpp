#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/nodes/audio_node_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned CallHandler_81f2f1(unsigned index, unsigned value);
}  // namespace nfs::audio



// Leaves of the EA sound library unit 19 (the AEMS player): entries of its
// function tables at 0x0090BB90..0x0090BC5C (neighbours of
// SNDAEMSI_updatedestroy, audio/aemsplayerupdate.cpp and
// audio/wordrunpullwords.cpp in the same tables), and helpers of its
// global voice list at 0x009C1B5C.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00819624, 7 bytes. Answers whether the head word at +0 of a list is
// null (`sete al`, only al written): the head the list operations
// 0x0081962E and 0x00819648 keep at +0. No caller or reference in the
// image. Thiscall, no stack words, `ret`.
unsigned NFS_THISCALL Empty_819624(void* self) {
    return At<void*>(self, 0x0) == nullptr ? 1u : 0u;
}

// 0x00819693, 17 bytes. Puts at +0x48 the float at +0x38 times the factor
// kept at 0x0090BD14 (one `fstp DWORD`). No caller or reference in the
// image; the factor is read by eight audio bodies of the same unit. Cdecl,
// one word, `ret`.
void Scale_819693(void* record) {
    At<float>(record, 0x48) =
        Global<float>(NFS_ADDR(AudioVoiceLaneState().levelScale)) * At<float>(record, 0x38);
}

// 0x008196B3, 15 bytes. Takes a node off the global voice list at
// 0x009C1B5C through 0x00819648 (thiscall, one word, `ret 0x4`). No caller
// or reference in the image; the list is the one audio/ keeps its voices
// on. Cdecl, one word, `ret`.

void Unlink_8196b3(void* node) {
    ::nfs::audio::AudioNodeList::Unlink(
        reinterpret_cast<void*>(NFS_AT(bss_009C1B5C)), node);
}

// 0x008196CE, 8 bytes. Entry +4 of the table at 0x0090BC40: answers the
// word at +0x14. Cdecl, one word, `ret`.
unsigned Field14_8196ce(void* handle) {
    return At<unsigned>(handle, 0x14);
}

// 0x008196DE, 10 bytes. Entry +0xC of the table at 0x0090BC40: answers
// the word at +0 and clears it. Cdecl, one word, `ret`.
unsigned Take_8196de(void* slot) {
    const unsigned value = At<unsigned>(slot, 0x0);
    At<unsigned>(slot, 0x0) = 0u;
    return value;
}

// 0x0081A166, 36 bytes. Entry +0x18 of the table at 0x0090BB90: clamps
// the value to 0..0xFFFF (signed compares) and hands the handle and it to
// 0x0081F2F1 (cdecl, two words), whose answer it passes back. Cdecl, two
// words, `ret`.
using Call81a166Fn = unsigned(unsigned index, unsigned value);

unsigned Set_81a166(unsigned index, int value) {
    int clamped = value;
    if (clamped < 0) {
        clamped = 0;
    } else if (clamped > 0xffff) {
        clamped = 0xffff;
    }
    return ::nfs::Named<Call81a166Fn>(&::nfs::audio::CallHandler_81f2f1)(
        index, static_cast<unsigned>(clamped));
}

// 0x0081A238, 33 bytes. Entry 1 of the parameter setters at 0x0090BBC0
// (called as (record, value) by 0x0081A330): stores the value clamped to
// 0x800..0x2000 (signed) as the half word at +0xE. eax leaves holding the
// record. Cdecl, two words, `ret`.
void* SetE_81a238(void* record, int value) {
    int clamped = value;
    if (clamped > 0x2000) {
        clamped = 0x2000;
    } else if (clamped < 0x800) {
        clamped = 0x800;
    }
    At<unsigned short>(record, 0xe) = static_cast<unsigned short>(clamped);
    return record;
}

// 0x0081A27A, 14 bytes. Entry 3 of the setters at 0x0090BBC0: stores the
// low half of the value at +8. Cdecl, two words, `ret`.
void Set8_81a27a(void* record, unsigned value) {
    At<unsigned short>(record, 0x8) = static_cast<unsigned short>(value);
}

// 0x0081A2AB, 34 bytes. Entry 5 of the setters at 0x0090BBC0: clamps the
// value to 0..0x7FFF (signed) and stores its high byte (`sar 8`) at +5.
// Cdecl, two words, `ret`.
void Set5_81a2ab(void* record, int value) {
    int clamped = 0;
    if (value >= 0) {
        clamped = 0x7fff;
        if (value <= 0x7fff) {
            clamped = value;
        }
    }
    At<unsigned char>(record, 0x5) = static_cast<unsigned char>(clamped >> 8);
}

// 0x0081A2ED, 32 bytes. Entry 7 of the setters at 0x0090BBC0: clamps the
// value to 0..0xFFFF (signed) and stores it as the half word at +0x16.
// Cdecl, two words, `ret`.
void Set16_81a2ed(void* record, int value) {
    int clamped = 0;
    if (value >= 0) {
        clamped = 0xffff;
        if (value <= 0xffff) {
            clamped = value;
        }
    }
    At<unsigned short>(record, 0x16) = static_cast<unsigned short>(clamped);
}

// 0x0081A3A2, 26 bytes. Entry +0x80 of the table at 0x0090BB90: sets the
// handle's group level to 0 (0x0081D7EF) and its group balance to 0
// (0x0081E4BE), both cdecl with two words; the second push reads
// [esp+0x10] with the first call's two words still on the stack, so both
// calls get the first argument and the second is never read. Passes the
// balance's answer back. Cdecl, two words, `ret`.

int Silence_81a3a2(int handle, int) {
    VoiceDescriptionTable::SetGroupLevel(handle, 0);
    return VoiceDescriptionTable::SetGroupBalance(handle, 0);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819624, nfs::audio::Empty_819624);
NFS_DIAGNOSTIC_CODE(0x00819624, nfs::audio::Empty_819624);
NFS_BIND_CODE(0x0081b1e0, nfs::audio::Empty_819624);
NFS_DIAGNOSTIC_CODE(0x0081b1e0, nfs::audio::Empty_819624);
NFS_BIND_CODE(0x00819693, nfs::audio::Scale_819693);
NFS_DIAGNOSTIC_CODE(0x00819693, nfs::audio::Scale_819693);
NFS_BIND_CODE(0x008196b3, nfs::audio::Unlink_8196b3);
NFS_DIAGNOSTIC_CODE(0x008196b3, nfs::audio::Unlink_8196b3);
NFS_BIND_CODE(0x008196ce, nfs::audio::Field14_8196ce);
NFS_DIAGNOSTIC_CODE(0x008196ce, nfs::audio::Field14_8196ce);
NFS_BIND_CODE(0x008196de, nfs::audio::Take_8196de);
NFS_DIAGNOSTIC_CODE(0x008196de, nfs::audio::Take_8196de);
NFS_BIND_CODE(0x0081a166, nfs::audio::Set_81a166);
NFS_DIAGNOSTIC_CODE(0x0081a166, nfs::audio::Set_81a166);
NFS_BIND_CODE(0x0081a238, nfs::audio::SetE_81a238);
NFS_DIAGNOSTIC_CODE(0x0081a238, nfs::audio::SetE_81a238);
NFS_BIND_CODE(0x0081a27a, nfs::audio::Set8_81a27a);
NFS_DIAGNOSTIC_CODE(0x0081a27a, nfs::audio::Set8_81a27a);
NFS_BIND_CODE(0x0081a2ab, nfs::audio::Set5_81a2ab);
NFS_DIAGNOSTIC_CODE(0x0081a2ab, nfs::audio::Set5_81a2ab);
NFS_BIND_CODE(0x0081a2ed, nfs::audio::Set16_81a2ed);
NFS_DIAGNOSTIC_CODE(0x0081a2ed, nfs::audio::Set16_81a2ed);
NFS_BIND_CODE(0x0081a3a2, nfs::audio::Silence_81a3a2);
NFS_DIAGNOSTIC_CODE(0x0081a3a2, nfs::audio::Silence_81a3a2);
