#include "game/frontend/career/rap_sheet_rival_streamer_detail.h"

namespace nfs::frontend {
namespace {
RapSheetRivalStreamer* NFS_THISCALL InitializeRivalStreamer(
    RapSheetRivalStreamer* reader, void* package, unsigned char racing) {
    return reader->Initialize(package, racing);
}
void NFS_THISCALL DestroyRivalStreamer(RapSheetRivalStreamer* reader) {
    reader->Destroy();
}
__attribute__((noipa)) RapSheetRivalStreamer* NFS_THISCALL DeleteRivalStreamer(
    RapSheetRivalStreamer* reader, unsigned flags) {
    return reader->Delete(flags);
}
void NFS_THISCALL BindRivalWidgets(RapSheetRivalStreamer* reader, unsigned index,
                                  void* portrait, void* description, void* extra) {
    reader->SetRival(index, portrait, description, extra);
}
void NFS_THISCALL LoadRivalTextures(RapSheetRivalStreamer* reader) {
    reader->LoadTextures();
}
void NFS_THISCALL ReloadRivalTextures(RapSheetRivalStreamer* reader) {
    reader->ReloadTextures();
}
void NFS_THISCALL CompleteRivalTextures(RapSheetRivalStreamer* reader) {
    reader->CompleteTextures();
}
}
int NFS_THISCALL CalculateRivalTextures(RapSheetRivalStreamer* reader,
                                      unsigned* output, int index) {
    return reader->CalculateTextures(output, index);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0055afa0, nfs::frontend::InitializeRivalStreamer);
NFS_DIAGNOSTIC_CODE(0x0055afa0, nfs::frontend::InitializeRivalStreamer);
NFS_BIND_CODE(0x0051f4b0, nfs::frontend::DestroyRivalStreamer);
NFS_DIAGNOSTIC_CODE(0x0051f4b0, nfs::frontend::DestroyRivalStreamer);
NFS_BIND_CODE(0x00530220, nfs::frontend::DeleteRivalStreamer);
NFS_DIAGNOSTIC_CODE(0x00530220, nfs::frontend::DeleteRivalStreamer);
NFS_BIND_CODE(0x00548440, nfs::frontend::BindRivalWidgets);
NFS_DIAGNOSTIC_CODE(0x00548440, nfs::frontend::BindRivalWidgets);
NFS_BIND_CODE(0x005119d0, nfs::frontend::CalculateRivalTextures);
NFS_DIAGNOSTIC_CODE(0x005119d0, nfs::frontend::CalculateRivalTextures);
NFS_BIND_CODE(0x00530240, nfs::frontend::LoadRivalTextures);
NFS_DIAGNOSTIC_CODE(0x00530240, nfs::frontend::LoadRivalTextures);
NFS_BIND_CODE(0x00548430, nfs::frontend::ReloadRivalTextures);
NFS_DIAGNOSTIC_CODE(0x00548430, nfs::frontend::ReloadRivalTextures);
NFS_BIND_CODE(0x0051f520, nfs::frontend::CompleteRivalTextures);
NFS_DIAGNOSTIC_CODE(0x0051f520, nfs::frontend::CompleteRivalTextures);
NFS_BIND_CODE(0x00551040, nfs::frontend::RapSheetRivalStreamer::PackReady);
NFS_DIAGNOSTIC_CODE(0x00551040, nfs::frontend::RapSheetRivalStreamer::PackReady);
NFS_BIND_CODE(0x0055a4b0, nfs::frontend::RapSheetRivalStreamer::MemoryReady);
NFS_DIAGNOSTIC_CODE(0x0055a4b0, nfs::frontend::RapSheetRivalStreamer::MemoryReady);
NFS_BIND_CODE(0x0052edb0, nfs::frontend::RapSheetRivalStreamer::TextureReady);
NFS_DIAGNOSTIC_CODE(0x0052edb0, nfs::frontend::RapSheetRivalStreamer::TextureReady);
