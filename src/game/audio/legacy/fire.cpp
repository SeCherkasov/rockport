#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/sample_registry.h"
#include "game/audio/streams/stream_voice_status.h"
#include "game/string/byte_string.h"
#include "game/audio/controllers/sound_controller.h"
#include "game/math/sampling/average.h"
#include "game/thread/system_mutex.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "core/preserve.h"
#include "game/audio/effects/eaxsound.h"
#include "game/audio/streams/sndstrmwrapper.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

namespace nfs::audio {
int Shutdown_82a020();;
using Shutdown_82a020Fn = int();;
int NFS_THISCALL Guarded_831782(void* self);;
using Guarded_831782Fn = int NFS_THISCALL(void* self);;
int RegisterUnderMutex(void* fn);;
using RegisterUnderMutexFn = int(void* fn);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::audio {
int SpreadOverChannels_81bdb2(int recordId, int count, int amount);
void NFS_THISCALL SetCsisName_4b8db0(void* /*self*/, void* object);
void NFS_THISCALL ReleaseBucketTable_70ffa0(void* self);
}  // namespace nfs::audio
namespace nfs::math {
}  // namespace nfs::math
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::sweep24 {
}  // namespace nfs::sweep24


// Night pass, agent 1 (fourth round): bodies from 0x004AED40 on.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Makes one operand of an x87 expression wide, so GCC keeps the whole
// expression on the coprocessor stack the way the original does.
inline long double Wide4aed40(float value) { return value; }

}  // namespace


// 0x004B2650 (getfreerequest) takes the stream in edi and 0x004B26B0
// (queuerequest) the request in esi and the stream in edi; neither is
// written before it is read, and both callers below load them first.
NFS_PASS_EDI_CDECL_R(0, void*, TakeFreeRequest_4b2ed0,
                     ([[maybe_unused]] void* stream), 0x004b2650u)
NFS_PASS_ESI_EDI_CDECL_R(0, void, QueueRequest_4b2ed0,
                         ([[maybe_unused]] void* request,
                          [[maybe_unused]] void* stream),
                         0x004b26b0u)
using Request4b2ed0LockFn = void NFS_THISCALL(void* lock);
using Request4b2ed0StartFn = void(void* stream, unsigned what);
namespace {

// The tail both request bodies share: the request is queued, the busy flag
// +0x44 of the stream raised under its lock (+0x4, 0x007EC1BD/0x007EC1C8),
// and when it was clear the next request is started (0x004B2A30, cdecl).
void QueueAndKick4b2ed0(void* request, void* stream, unsigned what) {
    QueueRequest_4b2ed0(request, stream);
    void* const lock = static_cast<unsigned char*>(stream) + 0x4;
    ::nfs::thread::SystemMutex::Lock(lock);
    const int busy = At<int>(stream, 0x44);
    if (busy == 0) {
        At<int>(stream, 0x44) = 1;
    }
    ::nfs::thread::SystemMutex::Unlock(lock);
    if (busy == 0) {
        ::nfs::CodeAt<Request4b2ed0StartFn>(0x004b2a30u)(stream, what);
    }
}

}  // namespace

// 0x004B2ED0, 174 bytes. Queues a named stream request: the handle must
// point at a stream whose first word is 'STRM' (0x4D525453), else 0. A
// free request (0x004B2650) gets +0x10 = 0, the name copied to +0x14 by
// 0x007C64E0 (cdecl, 0x103 bytes), +0x11C/+0x120 = the third and fourth
// arguments; it is queued and, when the stream was idle, started with
// +0x4C when +0x54 is set, else +0x48. Answers the request's first word, or
// 0 when no request is free. Cdecl, bare `ret`.
unsigned QueueNamed_4b2ed0(void** handle, const char* name, unsigned third,
                           unsigned fourth) {
    if (handle == nullptr) {
        return 0u;
    }
    void* const stream = *handle;
    if (At<unsigned>(stream, 0x0) != 0x4d525453u) {
        return 0u;
    }
    void* const request = TakeFreeRequest_4b2ed0(stream);
    if (request == nullptr) {
        return 0u;
    }
    At<unsigned>(request, 0x10) = 0u;
    ::nfs::str::bytes::CopyPadded(
        static_cast<char*>(request) + 0x14, name, 0x103u);
    At<unsigned>(request, 0x11c) = third;
    At<unsigned>(request, 0x120) = fourth;
    QueueRequest_4b2ed0(request, stream);
    void* const lock = static_cast<unsigned char*>(stream) + 0x4;
    ::nfs::thread::SystemMutex::Lock(lock);
    const int busy = At<int>(stream, 0x44);
    if (busy == 0) {
        At<int>(stream, 0x44) = 1;
    }
    ::nfs::thread::SystemMutex::Unlock(lock);
    if (busy == 0) {
        const unsigned what = At<int>(stream, 0x54) != 0
                                  ? At<unsigned>(stream, 0x4c)
                                  : At<unsigned>(stream, 0x48);
        ::nfs::CodeAt<Request4b2ed0StartFn>(0x004b2a30u)(stream, what);
    }
    return At<unsigned>(request, 0x0);
}

// 0x004B2F80, 161 bytes. Queues an in-memory stream request, with the same
// 'STRM' check and free request as 0x004B2ED0. When the offset argument is
// 0 it is computed by walking the chunks of the data from the start (id
// word, size word +0x4) up to the one whose id is the key, adding every
// size including the found chunk's. +0x10 = 1, +0x118 = data, +0x11C =
// offset, +0x120 = key; queued and, when the stream was idle, started with
// 0. Answers the request's first word, or 0. Cdecl, bare `ret`.
unsigned QueueMemory_4b2f80(void** handle, unsigned char* data,
                            unsigned offset, unsigned key) {
    if (handle == nullptr) {
        return 0u;
    }
    void* const stream = *handle;
    if (At<unsigned>(stream, 0x0) != 0x4d525453u) {
        return 0u;
    }
    void* const request = TakeFreeRequest_4b2ed0(stream);
    if (request == nullptr) {
        return 0u;
    }
    if (offset == 0u) {
        unsigned char* chunk = data;
        while (At<unsigned>(chunk, 0x0) != key) {
            const unsigned size = At<unsigned>(chunk, 0x4);
            chunk += size;
            offset += size;
        }
        offset += At<unsigned>(chunk, 0x4);
    }
    At<unsigned>(request, 0x10) = 1u;
    At<unsigned char*>(request, 0x118) = data;
    At<unsigned>(request, 0x11c) = offset;
    At<unsigned>(request, 0x120) = key;
    QueueAndKick4b2ed0(request, stream, 0u);
    return At<unsigned>(request, 0x0);
}

// 0x004B3390, 136 bytes. Destructor body: vtable 0x00896B24, the Attrib
// instances at +0xB4, +0xA0, +0x8C and +0x78 destroyed in that order
// (0x0045A430, thiscall), then vtable 0x00896AF0 and the base
// (0x004F4A30, thiscall). The EH frame only unwinds. Thiscall, bare `ret`.





// 0x004BAC70, 112 bytes. Speech::Manager::IsCopSpeechBusy: under the
// library lock (0x0081BCCB / 0x0081BCD9, cdecl) the stream +0x14 fills a
// three-word status (0x0081CCAA, cdecl, stream, out). No stream (word 0)
// answers true; any word other than 1 answers false. Otherwise, under the
// lock again, the request in the second word fills four words (0x0081CB91,
// cdecl, request, out): state 3 answers true, states 0 and 1 false, and
// any other state true only while the third word is below 100 (signed
// `jge`). Thiscall, bare `ret`, answer in al.
using Busy4bac70LockFn = int ();
using Busy4bac70StatusFn = int(int stream, unsigned* out);
using Busy4bac70RequestFn = int(unsigned request, int* out);

bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self) {
    unsigned status[3];
    ::nfs::audio::AudioLibraryMutex::Enter();
    ::nfs::audio::StreamVoiceStatus::Query(At<int>(self, 0x14),
                                                   status);
    ::nfs::audio::AudioLibraryMutex::Leave();
    if (status[0] == 0) {
        return true;
    }
    if (status[0] != 1) {
        return false;
    }
    int request[4];
    ::nfs::audio::AudioLibraryMutex::Enter();
    ::nfs::CodeAt<Busy4bac70RequestFn>(0x0081cb91u)(status[1], request);
    ::nfs::audio::AudioLibraryMutex::Leave();
    if (request[0] == 3) {
        return true;
    }
    if (request[0] == 0 || request[0] == 1) {
        return false;
    }
    return request[2] < 100;
}


// 0x004C42F0, 137 bytes. LoaderSoundStichs: answers 0 unless the chunk id
// is 0x8003B500. Every sub-chunk 0x0003B502 in its payload (the walk stops
// at the first other id) holds a record at +0x8: when 0x00911FA8 and its
// +0x88 are present the record is registered with the bank entry +0x4 of
// the 8-byte slot chosen by the signed byte record +0x8 (0x004BFCE0,
// thiscall, `ret 0x4`, record); record +0x10 = the payload of the next
// chunk, and 0x009120D0 grows by 0x10 per unit of byte record +0x9. The
// chunk after that one is taken next. Answers 1. Cdecl, one stack word.
using Stitch4c42f0RegisterFn = void NFS_THISCALL(void* bank, void* record);

int LoadSoundStitches_4c42f0(unsigned char* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x8003b500u) {
        return 0;
    }
    unsigned char* const end = chunk + At<unsigned>(chunk, 0x4) + 8;
    for (unsigned char* sub = chunk + 8; sub < end;) {
        if (At<unsigned>(sub, 0x0) != 0x0003b502u) {
            break;
        }
        unsigned char* const record = sub + 8;
        void* const owner = NFS_OBJ(bss_00911FA8, .field_00);
        if (owner != nullptr) {
            unsigned char* const banks = At<unsigned char*>(owner, 0x88);
            if (banks != nullptr) {
                const int index = static_cast<signed char>(record[0x8]);
                if (IsSampleCategory(index)) {
                    ::nfs::CodeAt<Stitch4c42f0RegisterFn>(0x004bfce0u)(
                        banks + index * 8 + 4, record);
                }
            }
        }
        unsigned char* const next = sub + At<unsigned>(sub, 0x4) + 8;
        At<unsigned char*>(record, 0x10) = next + 8;
        for (int i = 0; i < record[0x9]; ++i) {
            NFS_OBJ(bss_009120D0, .field_00) += 0x10;
        }
        sub = next + At<unsigned>(next, 0x4) + 8;
    }
    return 1;
}


// 0x004CA090, 185 bytes. EAX_HeliState constructor: the base (0x004C0AE0,
// thiscall); +0x40..+0x48 = 0, +0x74 = 1, +0x78 = 0; the attribute handle
// at +0x7C is bound to the first argument (Attrib_HandleInit 0x00452380,
// thiscall, `ret 0xc`, collection, 0, 0); +0x98 = the second argument,
// byte +0x94 = 1; +0x50..+0x58 copy +0x40..+0x48 (the two floats through
// the coprocessor, as the original loads them); the 4x4 matrix at +0x0 is
// set to identity. The EH frame only unwinds. Thiscall, `ret 0x8`, the
// object in eax.
using Heli4ca090BaseFn = void NFS_THISCALL(void* self);

void* NFS_THISCALL ConstructHeliState_4ca090(void* self, unsigned collection,
                                             unsigned owner) {
    ::nfs::CodeAt<Heli4ca090BaseFn>(0x004c0ae0u)(self);
    At<unsigned>(self, 0x40) = 0;
    ::nfs::StoreWord<unsigned>(self, 0x44, 0);
    ::nfs::StoreWord<unsigned>(self, 0x48, 0);
    At<unsigned>(self, 0x74) = 1;
    At<unsigned>(self, 0x78) = 0;
    ::nfs::attrib::HandleInit(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(static_cast<unsigned char*>(self) + 0x7c), reinterpret_cast<::nfs::attrib::Collection*>(collection), 0, nullptr);
    At<unsigned>(self, 0x98) = owner;
    At<unsigned char>(self, 0x94) = 1;
    At<unsigned>(self, 0x50) = At<unsigned>(self, 0x40);
    const long double second = Wide4aed40(At<float>(self, 0x44));
    const long double third = Wide4aed40(At<float>(self, 0x48));
    At<float>(self, 0x54) = static_cast<float>(second);
    At<float>(self, 0x58) = static_cast<float>(third);
    for (unsigned offset = 0; offset < 0x40; offset += 4) {
        At<unsigned>(self, offset) = 0;
    }
    At<unsigned>(self, 0x0) = 0x3f800000u;
    At<unsigned>(self, 0x14) = 0x3f800000u;
    At<unsigned>(self, 0x28) = 0x3f800000u;
    At<unsigned>(self, 0x3c) = 0x3f800000u;
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b2ed0, nfs::audio::QueueNamed_4b2ed0);
NFS_DIAGNOSTIC_CODE(0x004b2ed0, nfs::audio::QueueNamed_4b2ed0);
NFS_BIND_CODE(0x004b2f80, nfs::audio::QueueMemory_4b2f80);
NFS_DIAGNOSTIC_CODE(0x004b2f80, nfs::audio::QueueMemory_4b2f80);
NFS_BIND_CODE(0x004bac70, nfs::audio::IsCopSpeechBusy_4bac70);
NFS_DIAGNOSTIC_CODE(0x004bac70, nfs::audio::IsCopSpeechBusy_4bac70);
NFS_BIND_CODE(0x004c42f0, nfs::audio::LoadSoundStitches_4c42f0);
NFS_DIAGNOSTIC_CODE(0x004c42f0, nfs::audio::LoadSoundStitches_4c42f0);
NFS_BIND_CODE(0x004ca090, nfs::audio::ConstructHeliState_4ca090);
NFS_DIAGNOSTIC_CODE(0x004ca090, nfs::audio::ConstructHeliState_4ca090);
