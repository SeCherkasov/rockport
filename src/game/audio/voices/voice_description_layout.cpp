#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/voices/voice_description_detail.h"
namespace nfs::audio {
using namespace description_detail;
void VoiceDescription::Refresh() {
    auto& state=*static_cast<volatile VoiceDescription*>(this);
    if(state.changed!=0) {
        using RefreshFn=void NFS_THISCALL(void*);
        Slot<RefreshFn>(this,0x14)(this);
    }
}
unsigned VoiceDescription::Update() {
    auto& state=*static_cast<volatile VoiceDescription*>(this);
    Refresh();
    return state.complete;
}
int VoiceDescription::Describe(volatile unsigned* words) {
    auto& state=*static_cast<volatile VoiceDescription*>(this);
    Refresh();
    const unsigned heldLength=state.length;
    unsigned channelLength=heldLength,blockLength=heldLength;
    const int kind=state.format;
    unsigned char* record=nullptr;
    if(kind>=0) {
        void* const formats=Global<void*>(::nfs::audio::ActiveBankAddress());
        auto* const base=At<unsigned char*>(formats,0x18);
        if(kind<=At<volatile unsigned short>(base,0x12)) {
            auto* const indices=At<unsigned short*>(formats,0x1c);
            const unsigned index=static_cast<volatile unsigned short*>(indices)[kind];
            record=base+index*4u;
        }
    }
    if(record!=nullptr) {
        const unsigned firstChannels=At<volatile unsigned char>(record,7);
        if(firstChannels!=0) {
            state.perChannel=Quotient(heldLength,firstChannels);
            // These reads follow the publications even if record aliases this.
            channelLength=Quotient(heldLength,At<volatile unsigned char>(record,7));
            const unsigned formatWord=At<volatile unsigned>(record,4);
            if((formatWord&0xf00000u)!=0) {
                const unsigned channels=At<volatile unsigned char>(record,7);
                state.perBlock=Quotient(heldLength,((formatWord>>20)&15)*channels);
                const unsigned freshFormat=At<volatile unsigned>(record,4);
                const unsigned freshChannels=At<volatile unsigned char>(record,7);
                blockLength=Quotient(heldLength,((freshFormat>>20)&15)*freshChannels);
            }
        }
    }
    const unsigned blocks=state.perBlock;
    const unsigned count=blocks?Quotient(heldLength-state.offset,blocks)+1u:0;
    state.blockCount=count;
    const unsigned channelRest=static_cast<int>(channelLength)>0?
        Remainder(state.offset,channelLength):0;
    state.channelRemainder=channelRest;
    const unsigned blockRest=static_cast<int>(blockLength)>0?
        Remainder(state.offset,blockLength):0;
    state.blockRemainder=blockRest;
    // Native loads the actual output word only after publishing both remainders.
    auto* output=reinterpret_cast<volatile unsigned*>(words[0]);
    auto* source=reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned char*>(this)+0x28);
    for(unsigned i=0;i<14;++i) output[i]=source[i];
    return 1;
}
}
