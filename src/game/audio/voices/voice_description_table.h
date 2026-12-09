#pragma once
namespace nfs::audio {
class VoiceDescriptionTable final {
public:
    // Preserves the branch-dependent native EAX word, without a status meaning.
    static unsigned SetChannelLevelRaw(unsigned channel, int level);
    static int SetScaleWord(int index, int value);
    static int SetSignedWord1e(int index, int value);
    // Full native record/callback word, without an inferred status meaning.
    static unsigned SetSingleFollowerWordRaw(int index, int value);
    static unsigned NotifyClamped(int index, int value);
    static void SpreadGroupLevel(int index, int value);
    static int RetuneMembers(int index);
    // Physical provider/callback words; no inferred status meaning.
    static int ReloadBackingLevelsRaw(int index);
    static unsigned NotifyBackingVoiceRaw(int index, unsigned argument);
    static int SetGroupSlotLevel(int handle, int slot, int count);
    static int PushScaledSlot(int index, int slot);
    static void PublishSlots(int index);
    static int LargestMemberPosition(int row, int count);
    static int SetGroupMemberByte(int handle, int value);
    static int DispatchGroupArgument(int handle, int argument);
    static int SetGroupSingleFollowerWords(int handle, int offset, int value);
    static int StopGroup(int handle);
    static int SetGroupLevel(int handle, int amount);
    static int SetGroupRate(int handle, int rate);
    static int SetGroupBalance(int handle, int value);
    static int CentsToPitchRatio(int cents);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static unsigned LookupVolumeWord(signed char index);
#else
    static unsigned LookupVolumeWord(int index);
#endif
    static void RecomputePitch(int index);
    static int ApplyIndexedGroupValue(int handle, int value);
    static int ApplyGroupValue(int handle, int value);
    static int DispatchIndexedMembers(int index, int value);
    static int DispatchMembers(int index, int value);
    static void ApplyMemberWordRow(void* record);
    static void SettleGroupClaim(int index);
    static int AcquireGroup(int count, int priority, int* handle, int first, int limit);
    static int CountActiveInRange(int key);
    static int PositionInParent(int index);
    static int DataBytes(int index);
    static int NextInGroup(int index, int* cursor);
    static int LinkedOrSelf(int index);
};
}
