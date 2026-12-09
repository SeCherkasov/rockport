#include "game/audio/music/native_pursuit_music_graph.h"

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <cstring>

namespace nfs::audio {
namespace {
int SignedHalf(unsigned value) { return static_cast<std::int16_t>(value); }
int SignedByte(unsigned value) { return static_cast<std::int8_t>(value); }
bool Reject(std::string& error,const char* message) {error=message;return false;}
}
bool NativePursuitMusicGraph::Range(std::size_t p,std::size_t count) const {
    return p<=map_.size() && count<=map_.size()-p;
}
unsigned NativePursuitMusicGraph::Word(std::size_t p) const {
    return unsigned(map_[p]) | (unsigned(map_[p+1])<<8) |
        (unsigned(map_[p+2])<<16) | (unsigned(map_[p+3])<<24);
}
unsigned NativePursuitMusicGraph::Half(std::size_t p) const {
    return unsigned(map_[p]) | (unsigned(map_[p+1])<<8);
}
bool NativePursuitMusicGraph::Load(std::span<const std::uint8_t> map,std::string& error) {
    *this={};map_=map;
    if(!Range(0,0x48) || Word(0)!=0x50464478u || Word(4)!=0x01b00105u)
        return Reject(error,"unsupported interactive PFData map revision");
    if(!Range(Word(0x14),(Half(0x12)+1u)*2u) || !Range(Word(0x1c),map_[15]*2u) ||
       !Range(Word(0x24),map_[17]*20u))
        return Reject(error,"invalid interactive PFData map tables");
    for(unsigned i=0;i<map_[17];++i)named_.push_back(std::bit_cast<int>(Word(Word(0x24)+i*20+16)));
    loaded_=true;error.clear();return true;
}
bool NativePursuitMusicGraph::Node(int id,std::size_t& p,std::string& error) const {
    if(id<0 || unsigned(id)>Half(0x12))return Reject(error,"interactive PFData node out of range");
    p=Half(Word(0x14)+unsigned(id)*2)*4u;
    if(!Range(p,16) || !Range(p+16,((Word(p+4)>>12)&31u)*4u))
        return Reject(error,"truncated interactive PFData node");
    return true;
}
bool NativePursuitMusicGraph::Begin(unsigned arrangement,std::string& error) {
    if(!loaded_ || arrangement>=4)return Reject(error,"invalid pursuit arrangement");
    signals_.clear();pendingEvents_.clear();
    bool found=false;
    for(unsigned i=0;i<named_.size();++i) {
        const auto p=Word(0x24)+i*20;
        // Named values are sixteen-byte, case-insensitive PFData names.
        constexpr char name[]="pursuitid";
        bool equal=true;
        for(unsigned j=0;j<sizeof(name);++j) {
            unsigned c=map_[p+j];if(c>='A' && c<='Z')c+='a'-'A';
            if(c!=unsigned(name[j])){equal=false;break;}
        }
        if(equal){named_[i]=int(arrangement+1);found=true;break;}
    }
    if(!found)return Reject(error,"PFData has no PursuitID value");
    // SFXObj_PFEATrax::BeginPursuit4DFAA0, Start4E7500.
    return Event(0x016e7282u,error);
}
void NativePursuitMusicGraph::SetControl(std::int8_t value) {
    // ReceiveControl4DFB80 compares against the previous received signed byte.
    // SetEntryByte828F90 rejects negative signed values after the receiver
    // has already remembered them. CreateSlotRecord82C880 initializes byte1=0.
    if(value!=receivedControl_){receivedControl_=value;if(value>=0)control_=static_cast<std::uint8_t>(value);}
}
bool NativePursuitMusicGraph::Property(int property,unsigned kind,int& value,std::string& error) const {
    // GetVoiceProperty82EA50; only properties used by the pursuit event scripts.
    if(kind==2) {
        if(property<0 || unsigned(property)>=named_.size())return Reject(error,"PFData named property out of range");
        value=named_[property];return true;
    }
    if(kind!=1){value=property;return true;}
    if(property==1){value=control_;return true;}
    if(property==2){value=node_;return true;}
    if(property==3 || property==4) {
        if(node_<0){value=-1;return true;}
        std::size_t p;if(!Node(node_,p,error))return false;
        value=property==3?int(Word(p+8)&0xffffu):int((Word(p)>>21)&63u);return true;
    }
    return Reject(error,"unsupported interactive PFData voice property");
}
bool NativePursuitMusicGraph::Lookup(int id,int control,int& result,std::string& error) {
    // LookupRange82FE00 and Nearest82FD90, including signed boundaries and
    // the first candidate on equal distances.
    std::size_t p;if(!Node(id,p,error))return false;
    const unsigned first=Word(p);
    if(((first>>16)&31u)!=0)return Reject(error,"interactive PFData uses another voice slot");
    int value=control;
    if(id==repeatNode_) {
        const int extracted=std::bit_cast<int>(packed_<<12)>>27;
        value=int(unsigned(extracted)&127u);
        if(std::bit_cast<int>(first&0xf8000000u)>0) {
            unsigned lowered=packed_&0xffff8000u;
            lowered=unsigned(std::bit_cast<int>(lowered<<12)>>12)-1u;
            packed_^=(lowered^packed_)&0xf8000u;
            if(extracted==0)repeatNode_=-1;
        }
    }
    const unsigned count=(Word(p+4)>>12)&31u;
    if(!count){result=-1;return true;}
    int nearest=Half(p+18),distance=127;
    for(unsigned i=0;i<count;++i) {
        const auto q=p+16+i*4;
        const int low=SignedByte(map_[q]),high=SignedByte(map_[q+1]);
        if(value>=low && value<=high) {
            const int answer=SignedHalf(Half(q+2));
            if(answer>=0){result=answer;return true;}
            break;
        }
    }
    for(unsigned i=0;i<count;++i) {
        const auto q=p+16+i*4;
        const int d=std::min(std::abs(SignedByte(map_[q])-value),std::abs(SignedByte(map_[q+1])-value));
        if(d<distance){distance=d;nearest=Half(q+2);}
    }
    result=nearest;return true;
}
bool NativePursuitMusicGraph::Remap(int previous,int wanted,int& result,std::string& error) const {
    result=wanted;if(previous<0)return true;
    std::size_t p;if(!Node(previous,p,error))return false;
    const unsigned code=Word(p+4)&0xfffu;
    if(!code)return true;
    const auto table=Word(0x28);
    if(!Range(table+(code-1)*4,8))return Reject(error,"truncated PFData remap span");
    const unsigned first=Word(table+(code-1)*4),end=Word(table+code*4);
    if(end<first || !Range(std::size_t(first)*4,std::size_t(end-first)*4))return Reject(error,"invalid PFData remap extent");
    for(unsigned i=first;i<end;++i) {
        const unsigned pair=Word(std::size_t(i)*4);
        if(result==(std::bit_cast<int>(pair)>>16))result=pair&0xffffu;
    }
    return true;
}
bool NativePursuitMusicGraph::Walk(int previous,int wanted,int& result,std::string& error) {
    // StepPastMarkers830260. Marker walks may revisit nodes for finite repeat
    // counts; the bound catches malformed maps without altering valid repeats.
    if(wanted<0){result=-1;return true;}
    int id;if(!Remap(previous,wanted,id,error))return false;
    id=SignedHalf(unsigned(id));
    for(unsigned walked=0;walked<65536;++walked) {
        if(id<0){result=-1;return true;}
        std::size_t p;if(!Node(id,p,error))return false;
        if(((Word(p)>>16)&31u)!=0)return Reject(error,"interactive PFData uses another voice slot");
        const int sample=SignedHalf(Half(p));
        if(sample>0) {
            if((Word(p+4)>>20)!=0x14u)return Reject(error,"unsupported interactive PFData playable node");
            if(!Remap(previous,id,result,error))return false;
            result=SignedHalf(unsigned(result));return true;
        }
        if(sample==0 && (Word(p+4)&0xe0000u)==0x20000u)
            return Reject(error,"interactive PFData random bank requires the audio generator owner");
        if(sample==-1 && (Word(p)&0xf8000000u) && id!=repeatNode_) {
            packed_^=(unsigned(std::bit_cast<int>(Word(p))>>12)^packed_)&0xf8000u;repeatNode_=id;
        } else if(sample==-2)
            return Reject(error,"interactive PFData random marker requires the audio generator owner");
        else if(sample==-3) {
            // Marker scripts enqueue their event on the same graph owner.
            pendingEvents_.push_back(Word(p+12)&0xffffffu);
        } else if(sample< -3)return Reject(error,"unsupported interactive PFData marker");
        int next;if(!Lookup(id,control_,next,error))return false;
        if(next<0){result=-1;return true;}
        if(!Remap(previous,next,id,error))return false;
        id=SignedHalf(unsigned(id));
    }
    return Reject(error,"interactive PFData marker walk does not terminate");
}
float NativePursuitMusicGraph::VolumeAt(double ms) const {
    // StepVolume82D820, linear (curve 1). The authored channel is seven-bit.
    if(!volumeDuration_ || ms>=volumeDuration_)return volumeTarget_/127.f;
    // The device clock counts whole milliseconds. StepVolume spills progress
    // and the rising curve's complement to float before scaling the level.
    const unsigned elapsed=static_cast<unsigned>(std::max(ms,0.0));
    const float progress=static_cast<float>(double(elapsed)/volumeDuration_);
    const float t=volumeTarget_>=volumeStart_?1.f-progress:progress;
    const double level=(1.0-t)*std::abs(volumeTarget_-volumeStart_)+
        std::min(volumeStart_,volumeTarget_);
    return static_cast<int>(level*100.0*0.01f)/127.f;
}
bool NativePursuitMusicGraph::Dispatch(unsigned key,std::string& error) {
    std::size_t event=0;
    for(unsigned i=0;i<map_[15];++i) {
        const auto p=Half(Word(0x1c)+i*2)*4u;
        if(!Range(p,20))return Reject(error,"truncated interactive PFData event");
        if((Word(p+12)&0xffffffu)==(key&0xffffffu)){event=p;break;}
    }
    if(!event)return Reject(error,"interactive PFData event not found");
    const unsigned count=map_[event+15];
    if(!Range(event+20,count*12u))return Reject(error,"truncated interactive PFData commands");
    struct Block {bool parent,taken,active;};
    std::vector<Block> blocks;
    bool active=true;
    for(unsigned i=0;i<count;++i) {
        const auto p=event+20+i*12;
        const unsigned target=Word(p),command=Word(p+4),operand=Word(p+8);
        const unsigned opcode=((command>>8)&127u)-1u;
        const int low=SignedHalf(operand);
        if(opcode==0) {
            const unsigned block=(command>>20)&7u;
            if(block==4) {
                if(blocks.empty())return Reject(error,"unbalanced interactive PFData block");
                active=blocks.back().parent;blocks.pop_back();continue;
            }
            if(block!=1 && block!=2)return Reject(error,"unsupported interactive PFData conditional");
            if(block==2 && blocks.empty())return Reject(error,"orphan interactive PFData alternate");
            const bool parent=block==1?active:blocks.back().parent;
            const bool taken=block==1?false:blocks.back().taken;
            bool result=false;
            if(parent && !taken) {
                int left,right;
                if(!Property(low,(command>>16)&3u,left,error) ||
                   !Property(std::bit_cast<int>(operand)>>16,(command>>18)&3u,right,error))return false;
                switch((command>>23)&7u) {
                    case 0:result=true;break;case 1:result=left==right;break;
                    case 2:result=left!=right;break;case 3:result=left>right;break;
                    case 4:result=left<right;break;case 5:result=left>=right;break;
                    case 6:result=left<=right;break;
                    default:return Reject(error,"invalid interactive PFData comparison");
                }
            }
            Block next{parent,taken||result,parent&&!taken&&result};
            if(block==1)blocks.push_back(next);else blocks.back()=next;
            active=next.active;continue;
        }
        if(!active)continue;
        if(target!=0x11000001u)return Reject(error,"unsupported interactive PFData command target");
        if(opcode==3) {
            int index,group;
            if(!Property(low,(command>>16)&3u,index,error) ||
               !Property(SignedByte(operand>>16),(command>>18)&3u,group,error))return false;
            if(group>=0)return Reject(error,"interactive PFData group start is unsupported");
            if(operand&0x1000000u)packed_|=0x01f00000u; // Reset829260.
            int next;if(!Walk(node_,index,next,error))return false;
            node_=next;firstSegment_=true;++revision_;
        } else if(opcode==4) {
            // Stamp82D6C0 receives signed target, duration and curve tag.
            int duration;
            if(!Property(int(operand>>16),(command>>18)&3u,duration,error))return false;
            if(((operand>>8)&127u)!=1u || duration<0)return Reject(error,"unsupported PFData volume ramp");
            volumeStart_=volumeTarget_;volumeTarget_=SignedByte(operand);volumeDuration_=unsigned(duration);
        } else if(opcode==7) {
            int value;if(!Property(low,(command>>18)&3u,value,error))return false;
            const unsigned property=(operand>>16)&255u,kind=(command>>16)&3u;
            if(kind==2) {
                if(property>=named_.size())return Reject(error,"PFData named property out of range");
                named_[property]=value;
            } else if(kind==1 && property==1)control_=std::uint8_t(value);
            else if(kind==1 && property==23) {
                // SetVoiceProperty82ED40 -> SetLevel82D650 retires the ramp.
                volumeStart_=volumeTarget_=std::clamp(value,0,127);volumeDuration_=0;
            } else if(kind==1)return Reject(error,"unsupported interactive PFData property assignment");
        } else if(opcode==12) {
            int first,second;
            if(!Property(int(operand>>16),(command>>18)&3u,first,error) ||
               !Property(low,(command>>16)&3u,second,error))return false;
            signals_.push_back({key,first,second});
        } else return Reject(error,"unsupported interactive PFData opcode");
    }
    if(!blocks.empty())return Reject(error,"unterminated interactive PFData block");
    return true;
}
bool NativePursuitMusicGraph::Event(unsigned key,std::string& error) {
    if(!loaded_)return Reject(error,"interactive PFData map is not loaded");
    error.clear();return Dispatch(key,error) && FlushEvents(error);
}
bool NativePursuitMusicGraph::FlushEvents(std::string& error) {
    // StepPastMarkers830260 submits records to the arena; they run after the
    // current traversal has published its voice position, never recursively.
    for(unsigned i=0;i<pendingEvents_.size();++i) {
        if(i>=64)return Reject(error,"interactive PFData event queue does not settle");
        if(!Dispatch(pendingEvents_[i],error))return false;
    }
    pendingEvents_.clear();return true;
}
bool NativePursuitMusicGraph::NextSegment(int& segment,std::string& error) {
    error.clear();segment=-1;
    if(node_<0)return true;
    std::size_t p;if(!Node(node_,p,error))return false;
    if(!firstSegment_) {
        int next=node_;
        int sign=(packed_&0x08000000u)?1:-1;
        const int count=std::bit_cast<int>(packed_<<7)>>27;
        const int room=int((Word(p+4)>>20)&15u)*int(map_[p+7]);
        if(count>0 && (map_[p+12]&2u) && count<=room)sign=count;
        else if(!Lookup(node_,control_,next,error))return false;
        if(next>=0 && !Walk(node_,next,next,error))return false;
        node_=SignedHalf(unsigned(next));
        const int narrowed=node_<0?-1:SignedByte(unsigned(sign));
        packed_^=((unsigned(narrowed)<<20)^packed_)&0x01f00000u;
        if(!FlushEvents(error))return false;
        if(node_<0)return true;
        if(!Node(node_,p,error))return false;
    }
    firstSegment_=false;
    const unsigned sample=Half(p);
    const unsigned table=Word(0x34),end=Word(0x38);
    if(end<table || !Range(table,end-table) || (end-table)%8 || sample==0 || sample>(end-table)/8)
        return Reject(error,"interactive PFData sample out of range");
    segment=int(sample-1);return true;
}
std::vector<NativePursuitMusicGraph::Signal> NativePursuitMusicGraph::TakeSignals() {
    std::vector<Signal> result;result.swap(signals_);return result;
}
} // namespace nfs::audio
