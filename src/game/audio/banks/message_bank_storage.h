#pragma once
#include "core/original.h"
namespace nfs::audio {
struct ChannelSelectionEntry;
struct MessageBankResolvedSlot;
// Lifetime of resident bank entries and the per-channel working rows.
class MessageBankStorage final {
public:
    static void NFS_REGPARM3 BindChannel(unsigned channel, unsigned unusedEdx,
        ChannelSelectionEntry* descriptor, MessageBankResolvedSlot* records,
        void* shape, unsigned char selected, const unsigned* indices);
    static void InitializeResidents();
    static void ReleaseResidents();
    static void ClearChannel(unsigned channel);
    static void InitializeChannels();
    static unsigned ChannelActive(unsigned channel);
    static int PublishEntries(void* handle, void* record, unsigned* scratch);
private:
    static void ResetGroups(bool clearUnconditionally);
};
} // namespace nfs::audio
