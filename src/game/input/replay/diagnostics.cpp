#include "game/input/replay/session.h"
#include "game/input/replay/replay_runtime_slots.h"
#include "core/hook.h"

namespace nfs::input {
void PrintNearby_659970(unsigned) { replay::CurrentSession().ScanNearby(); }
unsigned PlaybackMark_6599a0() { return replay::CurrentSession().RecordingPosition(); }
void* LoadRecordingFile_6600e0() {
    void* const block = replay::CurrentSession().LoadInputFile(&replay::PrintEnd());
    replay::PrintBuffer() = static_cast<unsigned char*>(block);
    return block;
}
float FilterJoylogFloat_6619e0(float value, int key) {
    unsigned valueBits;
    __builtin_memcpy(&valueBits, &value, sizeof(valueBits));
    return replay::CurrentSession().ExchangeFloatBits(valueBits, static_cast<unsigned>(key));
}
}

NFS_BIND_CODE(0x00659970, nfs::input::PrintNearby_659970);
NFS_DIAGNOSTIC_CODE(0x00659970, nfs::input::PrintNearby_659970);
NFS_BIND_CODE(0x006599a0, nfs::input::PlaybackMark_6599a0);
NFS_DIAGNOSTIC_CODE(0x006599a0, nfs::input::PlaybackMark_6599a0);
NFS_BIND_CODE(0x006600e0, nfs::input::LoadRecordingFile_6600e0);
NFS_DIAGNOSTIC_CODE(0x006600e0, nfs::input::LoadRecordingFile_6600e0);
NFS_BIND_CODE(0x006619e0, nfs::input::FilterJoylogFloat_6619e0);
NFS_DIAGNOSTIC_CODE(0x006619e0, nfs::input::FilterJoylogFloat_6619e0);
