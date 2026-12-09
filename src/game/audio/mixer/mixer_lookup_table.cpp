#include "game/audio/mixer/mixer_lookup_table.h"

#include "core/hook.h"

namespace nfs::audio {
namespace {
template<MixerLookupEntry* MixerLookupTable::Channel::* Entries,
         int MixerLookupTable::Channel::* Count>
MixerLookupEntry* Find(const MixerLookupTable& table, unsigned key, unsigned index) {
    using Channel = MixerLookupTable::Channel;
    // The stock lookup adds the channel offset in a 32-bit register, then
    // tests the resulting address and compares the low key byte as signed.
    const unsigned address = reinterpret_cast<unsigned>(table.channels) + index * sizeof(Channel);
    const auto* const channel = reinterpret_cast<const Channel*>(address);
    const int slot = static_cast<int>(key & 0xffu);
    if (channel == nullptr || slot >= channel->*Count) return nullptr;
    return reinterpret_cast<MixerLookupEntry*>(
        reinterpret_cast<unsigned>(channel->*Entries) + static_cast<unsigned>(slot) * sizeof(MixerLookupEntry));
}
} // namespace

MixerLookupEntry* NFS_THISCALL MixerLookupTable::FindObjectFields(unsigned key, unsigned channel) const {
    return Find<&Channel::objectFields, &Channel::objectFieldCount>(*this, key, channel);
}
MixerLookupEntry* NFS_THISCALL MixerLookupTable::FindDirectObject(unsigned key, unsigned channel) const {
    return Find<&Channel::directObjects, &Channel::directObjectCount>(*this, key, channel);
}
MixerLookupEntry* NFS_THISCALL MixerLookupTable::FindExtendedFields(unsigned key, unsigned channel) const {
    return Find<&Channel::extendedFields, &Channel::extendedFieldCount>(*this, key, channel);
}
MixerLookupEntry* NFS_THISCALL MixerLookupTable::FindCommandGroup(unsigned key, unsigned channel) const {
    return Find<&Channel::commandGroups, &Channel::commandGroupCount>(*this, key, channel);
}
MixerLookupEntry* NFS_THISCALL MixerLookupTable::FindPackedCommandGroup(unsigned key, unsigned channel) const {
    return Find<&Channel::packedCommandGroups, &Channel::packedCommandGroupCount>(*this, key, channel);
}
} // namespace nfs::audio

// Keep the published thiscall entry signatures separate from their C++ owner.
namespace {
template<auto Method>
nfs::audio::MixerLookupEntry* NFS_THISCALL Lookup(
    const nfs::audio::MixerLookupTable* table, unsigned key, unsigned channel) {
    return (table->*Method)(key, channel);
}
}

using nfs::audio::MixerLookupTable;
NFS_BIND_CODE(0x004e32c0, Lookup<&MixerLookupTable::FindObjectFields>);
NFS_DIAGNOSTIC_CODE(0x004e32c0, Lookup<&MixerLookupTable::FindObjectFields>);
NFS_BIND_CODE(0x004e32f0, Lookup<&MixerLookupTable::FindDirectObject>);
NFS_DIAGNOSTIC_CODE(0x004e32f0, Lookup<&MixerLookupTable::FindDirectObject>);
NFS_BIND_CODE(0x004e3320, Lookup<&MixerLookupTable::FindExtendedFields>);
NFS_DIAGNOSTIC_CODE(0x004e3320, Lookup<&MixerLookupTable::FindExtendedFields>);
NFS_BIND_CODE(0x004e3350, Lookup<&MixerLookupTable::FindCommandGroup>);
NFS_DIAGNOSTIC_CODE(0x004e3350, Lookup<&MixerLookupTable::FindCommandGroup>);
NFS_BIND_CODE(0x004e3380, Lookup<&MixerLookupTable::FindPackedCommandGroup>);
NFS_DIAGNOSTIC_CODE(0x004e3380, Lookup<&MixerLookupTable::FindPackedCommandGroup>);
