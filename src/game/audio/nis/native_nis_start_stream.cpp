#include "game/audio/nis/native_nis_start_stream.h"
#include "game/audio/speech/cell_call_range.h"
#include "game/audio/codec/word_block_transform.h"
#include "game/audio/codec/codec_decoder.h"
#include "core/log.h"
#include "platform/game_directory.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <deque>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#else
#include <SDL2/SDL.h>
#endif

namespace nfs::audio {
namespace {
struct Image {
    std::vector<std::uint8_t> b;
    bool Range(std::size_t p,std::size_t n) const{return p<=b.size()&&n<=b.size()-p;}
    unsigned H(std::size_t p) const{return b[p]|unsigned(b[p+1])<<8;}
    unsigned W(std::size_t p) const{return H(p)|H(p+2)<<16;}
    bool Read(const std::filesystem::path& path,std::string& error){
        std::ifstream f(path,std::ios::binary);
        if(!f){error="cannot open NIS audio resource: "+path.string();return false;}
        b.assign(std::istreambuf_iterator<char>(f),{});return true;
    }
};
bool ReadBankSelection(const std::filesystem::path& root,const std::string& bank,
    std::string_view wanted,const std::array<unsigned,4>& masks,unsigned terms,
    unsigned descriptor,unsigned variantMask,unsigned mode,NativeNisStreamSelection& out,
    std::string& error,bool allowNoMatch=false) {
    auto fail=[&](const char* why){error=why;return false;};
    Image csi,evt,idx;
    if(!csi.Read(root/(bank+".csi"),error)||!evt.Read(root/(bank+".evt"),error)||
       !idx.Read(root/(bank+".idx"),error))return false;
    if(!csi.Range(0,0x28)||std::memcmp(csi.b.data(),"MOIR",4)!=0||
       !csi.Range(0x28,csi.H(0xa)*12u))return fail("invalid NIS CSI export directory");
    unsigned tag=0;
    for(unsigned i=0;i<csi.H(0xa);++i){
        const auto p=0x28+i*12u,name=csi.W(p+4);

        if(csi.Range(name,wanted.size()+1)&&std::memcmp(csi.b.data()+name,wanted.data(),wanted.size())==0&&csi.b[name+wanted.size()]==0)
            tag=csi.H(p+8);
    }
    if(!tag||!evt.Range(0,0x18))return fail("missing NIS_Select_Start export");
    const auto count=evt.H(0x10),exports=evt.W(4);
    if(!count||!evt.Range(0x18,count*2u)||!evt.Range(exports,count*0x20u))
        return fail("invalid NIS event directory");
    unsigned record=0;
    // Resident export rows are paired with the serialized event offset table.
    // 831D15 resolves the event key; no identifier is fabricated from its name.
    for(unsigned i=0;i<count;++i)
        if(evt.W(exports+i*0x20u+4)==(tag<<16|csi.H(0x10)))record=evt.H(0x18+i*2u)*4u;
    if(!record||!evt.Range(record,0xc+count*2u))return fail("missing NIS start event");
    const auto shape=record+evt.H(record+0xc)*4u;
    if(!evt.Range(shape,12)||(evt.b[shape+2]>>2)!=1)return fail("unsupported NIS start shape");
    const auto group=shape+evt.b[shape+8]*4u;
    if(!evt.Range(group,12)||evt.b[group+3]!=0||evt.b[group+4]!=terms||
       !evt.Range(group+8,terms*8u))return fail("unsupported NIS start conditions");
    const auto key=evt.H(group);
    if(!idx.Range(0,0x58)||!idx.Range(0x58,idx.W(0x54)*16u))return fail("invalid NIS index directory");
    for(unsigned i=0;i<idx.W(0x54);++i){
        const auto d=0x58+i*16u,p=idx.W(d+8),size=idx.W(d+4);
        if(!idx.Range(p,size)||size<14)return fail("invalid NIS index record");
        if(idx.H(p)!=key)continue;
        const auto stride=(idx.b[p+4]&0x7f)+2u,rows=unsigned(idx.b[p+5]);
        const auto scale=(unsigned(idx.b[p+7])+1u)<<8;
        if(stride!=terms+2||!idx.Range(p+12,rows*stride))return fail("unsupported NIS index row shape");
        bool found=false;NativeNisStreamSelection result;
        for(unsigned row=0;row<rows;++row){
            const auto entry=p+12+row*stride;bool match=true;
            // MessageBankConditionEvaluation::Evaluate833087: authored bits
            // and the incoming descriptor/variant/mode all admit each row.
            for(unsigned j=0;j<terms;++j){
                const unsigned term=group+8+j*8u,index=idx.b[entry+2+j],selector=evt.b[term+4];
                if(index>=32||selector==0||selector>=masks.size()||
                   !(evt.W(term)&(1u<<index))||!(masks[selector]&(1u<<index)))match=false;
            }
            if(!match)continue;
            if(found)return fail("ambiguous NIS start stream selection");
            const auto span=[&](unsigned at){return unsigned(idx.b[at])<<8|idx.b[at+1];};
            const auto begin=std::uint64_t(span(entry))*scale;
            const auto end=row+1<rows?std::uint64_t(span(entry+stride))*scale:std::uint64_t(idx.H(p+8))*scale;
            result={root/(bank+".big"),descriptor,variantMask,mode,key,row,
                std::uint64_t(idx.W(d+12))+begin,std::uint64_t(idx.W(d+12))+end};
            found=true;
        }
        if(!found){
            if(!allowNoMatch)return fail("NIS start conditions select no installed stream");
            out={};error.clear();return true;
        }
        if(result.offset>=result.end)return fail("invalid NIS selected stream span");
        out=std::move(result);error.clear();return true;
    }
    return fail("NIS start index bank is absent");
}

short Quantize(float n){return short(std::clamp(std::nearbyint(n),-32768.f,32767.f));}
}

bool ReadNativeNisStartSelection(const std::filesystem::path& root,
    std::string_view scene,unsigned variant,unsigned mode,NativeNisStreamSelection& out,
    std::string& error){
    auto fail=[&](const char* why){error=why;return false;};
    std::ifstream manifest(platform::BundledAssetPath("manifests/nis-start-audio.txt"));
    if(!manifest)return fail("cannot open nis-start-audio.txt");
    std::string bank,line;unsigned descriptor=0;bool generic=false;std::string_view event="NIS_Select_Start";
    while(std::getline(manifest,line)){
        std::istringstream row(line);std::string kind,name,extra;
        if(!(row>>kind)||kind.starts_with('#'))continue;
        if(kind=="bank") {if(!(row>>bank)||row>>extra)return fail("invalid NIS bank manifest row");}
        else if(kind=="scene"||kind=="blacklist_scene"||kind=="end_scene"){
            unsigned flags=0,key=0;
            if(!(row>>name>>std::hex>>key>>std::dec>>flags)||row>>extra)return fail("invalid NIS scene manifest row");
            if(name==scene){descriptor=key;generic=flags!=0;event=kind=="blacklist_scene"?"NIS_Select_Blacklist":
                kind=="end_scene"?"NIS_Select_End":"NIS_Select_Start";}
        }else return fail("unknown nis-start-audio.txt record");
    }
    if(bank.empty()||!descriptor)return fail("selected NIS scene has no audio descriptor");
    const unsigned variantMask=generic&&variant>=1&&variant<=13?1u<<(variant-1):0x2000u;
    // RequestIncoming selects End(descriptor,1,0x2000) independently of the caller selector.
    if(event=="NIS_Select_End")mode=1;
    const std::array<unsigned,4> masks=event=="NIS_Select_Blacklist"?std::array<unsigned,4>{0,variantMask,mode,descriptor}:
        std::array<unsigned,4>{0,descriptor,variantMask,mode};
    return ReadBankSelection(root,bank,event,masks,3,descriptor,variantMask,mode,out,error,true);
}

bool ReadNativeSoundEffectSelection(const std::filesystem::path& root,unsigned first,unsigned second,
    NativeNisStreamSelection& out,std::string& error) {
    std::ifstream manifest(platform::BundledAssetPath("manifests/nis-start-audio.txt"));
    std::string bank,line;
    while(std::getline(manifest,line)) {
        std::istringstream row(line);std::string kind;
        if(row>>kind && kind=="bank") {row>>bank;break;}
    }
    if(bank.empty()){error="missing installed streamed audio bank";return false;}
    return ReadBankSelection(root,bank,"SoundFX_Select",{0,first,second,0},2,first,second,5,out,error);
}

bool ReadNativeCellCallSelection(const std::filesystem::path& root,unsigned call,
        NativeNisStreamSelection& out,std::string& error){
    unsigned masks[2];
    if(!DecodeCellCallRange(int(call),masks)){error="cell call number has no speech band";return false;}
    std::ifstream manifest(platform::BundledAssetPath("manifests/cell-call-audio.txt"));
    std::string kind,bank;
    while(manifest>>kind){if(kind.starts_with('#')){std::getline(manifest,bank);continue;}
        if(kind!="bank"||!(manifest>>bank)){error="invalid cell call audio manifest";return false;}break;}
    if(bank.empty()){error="missing installed cell call bank";return false;}
    // MiscSpeech71D860 schedules8 payload bytes, selected by CellCall's
    // original speech CSI export. This does not deliver a mailbox message.
    return ReadBankSelection(root,bank,"CellCall",{0,masks[0],masks[1],0},2,call,masks[0],1,out,error);
}
bool DecodeNativeNisStream(const NativeNisStreamSelection& selection,NativeNisPcm& out,
                          std::string& error){
    auto fail=[&](const char* why){error=why;return false;};
    std::ifstream input(selection.file,std::ios::binary|std::ios::ate);
    if(!input||input.tellg()<0||std::uint64_t(input.tellg())<selection.end)
        return fail("invalid NIS audio stream file extent");
    input.seekg(std::streamoff(selection.offset));NativeNisPcm next;
    // ReadHeader825069 defaults an omitted channel patch to mono.
    next.channels=1;
    std::array<float,6> current{},previous{};unsigned expected=0,codec=0;bool header=false,ended=false,continued=false;
    std::array<CodecDecoder,6> mt{};for(auto& d:mt)CodecDecoder::Reset(&d);
    while(std::uint64_t(input.tellg())+8<=selection.end){
        Image chunk;chunk.b.resize(8);
        if(!input.read(reinterpret_cast<char*>(chunk.b.data()),8))return fail("truncated NIS audio chunk");
        const auto tag=chunk.W(0),size=chunk.W(4);
        if(size<8||size>8u*1024u*1024u||std::uint64_t(input.tellg())+size-8>selection.end)
            return fail("invalid NIS audio chunk extent");
        chunk.b.resize(size-8);
        if(!input.read(reinterpret_cast<char*>(chunk.b.data()),chunk.b.size()))return fail("truncated NIS audio payload");
        if(tag==0x6c484353u){
            if(header||!chunk.Range(0,4)||std::memcmp(chunk.b.data(),"PT",2)!=0)return fail("invalid NIS SCHl patch");
            unsigned revision=0;std::size_t p=4;bool done=false;
            while(p<chunk.b.size()){
                auto op=chunk.b[p++];if(op==0xff){done=true;break;}if(op==0xfd)continue;
                if(p==chunk.b.size())return fail("truncated NIS patch tag");
                auto length=chunk.b[p++];if(!chunk.Range(p,length))return fail("truncated NIS patch value");
                unsigned value=0;if(length<=4)for(unsigned n=0;n<length;++n)value=value<<8|chunk.b[p+n];p+=length;
                if(op==0x80)revision=value;else if(op==0x82)next.channels=value;
                else if(op==0x84)next.rate=value;else if(op==0x85)expected=value;
                else if(op==0xa0)codec=value;
                else if(op==0x83)return fail("unsupported NIS audio codec patch");
            }
            if((codec!=0&&codec!=4)||!done||revision!=2||!next.channels||next.channels>6||next.rate<1000||next.rate>192000||
               !expected||expected>next.rate*120u)return fail("unsupported NIS EA-XA stream header");
            if(codec==4)SetCodecNativeCopy(+[](void* destination,const void* source,unsigned bytes){return std::memcpy(destination,source,bytes);});
            header=true;next.samples.reserve(std::size_t(expected)*next.channels);
        }else if(tag==0x6c444353u){
            if(!header||!chunk.Range(0,4+next.channels*4u))return fail("invalid NIS SCDl packet");
            const auto frames=chunk.W(0),base=4+next.channels*4u;
            if(!frames||frames>next.rate||next.samples.size()/next.channels+frames>expected)
                return fail("invalid NIS decoded packet length");
            const auto first=next.samples.size();next.samples.resize(first+std::size_t(frames)*next.channels);
            for(unsigned channel=0;channel<next.channels;++channel){
                std::size_t at=std::size_t(base)+chunk.W(4+channel*4u);
                const auto end=channel+1<next.channels?std::size_t(base)+chunk.W(8+channel*4u):chunk.b.size();
                if(at>end||end>chunk.b.size())return fail("invalid NIS channel packet offsets");
                if(codec==4){
                    if(end-at<2)return fail("truncated CellCall EA-MT packet");
                    // Queue81C675 marks every packet after the first continued.
                    // BindEntry8269BF keeps the synthesis history, restores
                    // detailed=0 for continuation, and skips its leading tag.
                    auto& decoder=mt[channel];unsigned snapshot[3];
                    CodecDecoder::Snapshot(&decoder,snapshot);
                    if(!continued)snapshot[1]=0;
                    snapshot[2]=continued?0:1;
                    CodecDecoder::Restore(&decoder,snapshot,0);
                    CodecDecoder::SetTagged(&decoder,1);
                    // The native codec prefetches into padding beyond a block.
                    std::vector<unsigned char> packed(end-at+64,0);
                    std::copy_n(chunk.b.data()+at,end-at,packed.data());
                    if(CodecDecoder::Begin(&decoder,packed.data()+1,frames*4,frames)!=0)
                        return fail("invalid CellCall EA-MT decoder state");
                    std::vector<float> decoded(frames);auto* cursor=reinterpret_cast<unsigned*>(decoded.data());
                    if(CodecDecoder::TakeSamples(&decoder,&cursor,frames)!=int(frames))
                        return fail("incomplete CellCall EA-MT packet");
                    for(unsigned n=0;n<frames;++n){
                        if(!std::isfinite(decoded[n]))return fail("invalid CellCall EA-MT sample");
                        next.samples[first+std::size_t(n)*next.channels+channel]=Quantize(decoded[n]);
                    }
                    continue;
                }
                unsigned written=0;
                while(written<frames){
                    if(at==end)return fail("truncated NIS EA-XA block");
                    const unsigned bytes=chunk.b[at]==0xee?61:15;
                    if(end-at<bytes)return fail("truncated NIS EA-XA block");
                    if(bytes==15&&(chunk.b[at]>>4)>3)return fail("unsupported NIS EA-XA predictor");
                    // Use the accepted decoder's native SSE path (828ED3).
                    // x64 provides SSE; its F32 history is independent of the
                    // simulation's PC24/PC53 selection. The extra source byte
                    // is the native prefetch;
                    // two leading output floats hold its predictor history.
                    std::array<std::uint8_t,62> packed{};
                    std::copy_n(chunk.b.data()+at,std::min<std::size_t>(bytes+1,end-at),packed.data());
                    std::array<float,30> decoded{};
                    WordBlockTransform state{28,std::bit_cast<unsigned>(current[channel]),
                        std::bit_cast<unsigned>(previous[channel]),
                        reinterpret_cast<std::uintptr_t>(packed.data()),
                        reinterpret_cast<std::uintptr_t>(decoded.data()+2)};
                    WordBlockTransform::DecodeSingle(&state);
                    current[channel]=std::bit_cast<float>(state.last);
                    previous[channel]=std::bit_cast<float>(state.previous);
                    for(unsigned n=0;n<28&&written<frames;++n){
                        if(!std::isfinite(decoded[n+2]))return fail("invalid NIS EA-XA predictor");
                        next.samples[first+std::size_t(written++)*next.channels+channel]=Quantize(decoded[n+2]);
                    }
                    at+=bytes;
                }
            }
            continued=true;
        }else if(tag==0x6c454353u){ended=true;break;}
        else if(tag!=0x6c434353u)return fail("unsupported NIS stream chunk");
    }
    if(!ended||next.samples.size()!=std::size_t(expected)*next.channels)return fail("incomplete NIS audio stream");
    out=std::move(next);error.clear();return true;
}

struct NativeNisCountdownAudio::State {
    NativeNisStreamSelection selection;
    NativeNisPcm pcm;
    std::size_t cursor=0;
    float gain=1;
    bool spatial=false;
    float left=1,right=1;
    unsigned Channels() const {return spatial?2:pcm.channels;}
    bool started=false,paused=false;
#ifdef _WIN32
    struct Block {WAVEHDR header{};std::vector<short> pcm;};
    HWAVEOUT device=nullptr;
    std::deque<std::unique_ptr<Block>> blocks;
    void Collect(){while(!blocks.empty()&&(blocks.front()->header.dwFlags&WHDR_DONE)){
        waveOutUnprepareHeader(device,&blocks.front()->header,sizeof(WAVEHDR));blocks.pop_front();}}
#else
    SDL_AudioDeviceID device=0;
    bool initialized=false;
#endif
    ~State(){
#ifdef _WIN32
        if(device){waveOutReset(device);for(auto& b:blocks)waveOutUnprepareHeader(device,&b->header,sizeof(WAVEHDR));waveOutClose(device);}
#else
        if(device)SDL_CloseAudioDevice(device);
        if(initialized)SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
    }
    bool Open(std::string& error){
        if(device)return true;
        if(pcm.channels!=1 && pcm.channels!=2 && pcm.channels!=6){error="unsupported streamed PCM speaker layout";return false;}
        const unsigned channels=Channels();
        // SoundPlaybackDevice81E510 uses PCM16/0x3f for six channels. Preserve
        // the speaker lanes at the native device boundary rather than invent
        // a stereo sum of the authored centre, rear and low-frequency tracks.
#ifdef _WIN32
        WAVEFORMATEXTENSIBLE format{};
        format.Format.wFormatTag=WAVE_FORMAT_EXTENSIBLE;format.Format.nChannels=WORD(channels);
        format.Format.nSamplesPerSec=pcm.rate;format.Format.wBitsPerSample=16;
        format.Format.nBlockAlign=WORD(channels*2);format.Format.nAvgBytesPerSec=pcm.rate*channels*2;
        format.Format.cbSize=22;format.Samples.wValidBitsPerSample=16;
        format.dwChannelMask=channels==1?4:channels==2?3:0x3f;
        format.SubFormat={1,0,0x10,{0x80,0,0,0xaa,0,0x38,0x9b,0x71}};
        if(waveOutOpen(&device,WAVE_MAPPER,&format.Format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){
            error="cannot open NIS six-channel PCM output";return false;}
#else
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0){error=SDL_GetError();return false;}initialized=true;
        SDL_AudioSpec format{};format.freq=int(pcm.rate);format.format=AUDIO_S16SYS;
        format.channels=Uint8(channels);format.samples=512;
        device=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
        if(!device){error=std::string("cannot open NIS PCM output: ")+SDL_GetError();return false;}
        SDL_PauseAudioDevice(device,0);
#endif
        return true;
    }
    unsigned Queued(){
#ifdef _WIN32
        Collect();unsigned bytes=0;for(auto& b:blocks)bytes+=b->header.dwBufferLength;return bytes/(Channels()*2);
#else
        return SDL_GetQueuedAudioSize(device)/(Channels()*2);
#endif
    }
    bool Submit(std::vector<short> values,std::string& error){
#ifdef _WIN32
        auto b=std::make_unique<Block>();b->pcm=std::move(values);
        b->header.lpData=reinterpret_cast<char*>(b->pcm.data());b->header.dwBufferLength=DWORD(b->pcm.size()*2);
        if(waveOutPrepareHeader(device,&b->header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){error="cannot prepare NIS PCM output";return false;}
        if(waveOutWrite(device,&b->header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){
            waveOutUnprepareHeader(device,&b->header,sizeof(WAVEHDR));error="cannot queue NIS PCM output";return false;}
        blocks.push_back(std::move(b));return true;
#else
        if(SDL_QueueAudio(device,values.data(),Uint32(values.size()*2))==0)return true;
        error=SDL_GetError();return false;
#endif
    }
};
NativeNisCountdownAudio::NativeNisCountdownAudio():state_(std::make_unique<State>()){}
NativeNisCountdownAudio::~NativeNisCountdownAudio()=default;
bool NativeNisCountdownAudio::Load(const std::filesystem::path& root,std::string_view scene,
                                  unsigned variant,std::string& error){
    return Load(root,scene,variant,error,4);
}
bool NativeNisCountdownAudio::Load(const std::filesystem::path& root,std::string_view scene,
                                  unsigned variant,std::string& error,unsigned mode){
    auto next=std::make_unique<State>();next->gain=state_->gain;
    if(!ReadNativeNisStartSelection(root,scene,variant,mode,next->selection,error))return false;
    // Selection callbacks can return without a matching sample.
    // The animation and countdown still own their normal clocks.
    if(next->selection.file.empty()){state_=std::move(next);return true;}
    if(!DecodeNativeNisStream(next->selection,next->pcm,error))return false;
    LogInfo("Native NIS audio selected: scene=%.*s mode=%u row=%u offset=%llu frames=%zu rate=%u channels=%u",
        int(scene.size()),scene.data(),mode,next->selection.row,
        static_cast<unsigned long long>(next->selection.offset),
        next->pcm.samples.size()/next->pcm.channels,next->pcm.rate,next->pcm.channels);
    state_=std::move(next);return true;
}
bool NativeNisCountdownAudio::LoadSelection(const NativeNisStreamSelection& selection,std::string& error) {
    auto next=std::make_unique<State>();
    next->gain=state_->gain;
    next->selection=selection;
    if(!DecodeNativeNisStream(selection,next->pcm,error))return false;
    state_=std::move(next);
    return true;
}
bool NativeNisCountdownAudio::LoadPlaylist(std::span<const NativeNisStreamSelection> samples,std::string& error) {
    auto next=std::make_unique<State>();next->gain=state_->gain;
    for(const auto& selected:samples) {
        NativeNisPcm pcm;if(!DecodeNativeNisStream(selected,pcm,error))return false;
        if(next->pcm.samples.empty()){next->pcm.rate=pcm.rate;next->pcm.channels=pcm.channels;next->selection=selected;}
        if(pcm.rate!=next->pcm.rate||pcm.channels!=next->pcm.channels){error="speech fragments use incompatible PCM formats";return false;}
        next->pcm.samples.insert(next->pcm.samples.end(),pcm.samples.begin(),pcm.samples.end());
    }
    if(next->pcm.samples.empty()){error="speech request has no playable PCM";return false;}
    state_=std::move(next);error.clear();return true;
}
void NativeNisCountdownAudio::Stop() {
    const float gain=state_->gain;
    state_=std::make_unique<State>();
    state_->gain=gain;
}
bool NativeNisCountdownAudio::IsPlaying() const {
    return state_->started&&!Finished();
}
bool NativeNisCountdownAudio::Finished() const {
    return state_->started && state_->cursor==state_->pcm.samples.size() && state_->Queued()==0;
}
bool NativeNisCountdownAudio::Start(std::string& error){
    if(state_->started||state_->pcm.samples.empty())return true;
    if(!state_->Open(error))return false;
    LogInfo("Native NIS audio started: mode=%u",state_->selection.mode);
    state_->started=true;return Pump(false,error);
}
bool NativeNisCountdownAudio::Pump(bool paused,std::string& error){
    auto& s=*state_;if(!s.started)return true;
    if(s.paused!=paused){s.paused=paused;
#ifdef _WIN32
        if(paused)waveOutPause(s.device);else waveOutRestart(s.device);
#else
        SDL_PauseAudioDevice(s.device,paused?1:0);
#endif
    }
    if(paused)return true;
    while(s.cursor<s.pcm.samples.size()&&s.Queued()<s.pcm.rate/12){
        const auto count=std::min<std::size_t>(s.pcm.rate/100*s.pcm.channels,s.pcm.samples.size()-s.cursor);
        std::vector<short> values(count/s.pcm.channels*s.Channels());
        if(s.spatial) {
            for(std::size_t frame=0;frame<count;++frame) {
                const float sample=s.pcm.samples[s.cursor+frame]*s.gain;
                values[frame*2]=Quantize(sample*s.left);
                values[frame*2+1]=Quantize(sample*s.right);
            }
        } else {
            // EA: FL,C,FR,BL,BR,LFE; WAVE/SDL: FL,FR,C,LFE,BL,BR.
            constexpr unsigned lanes[]{0,2,1,5,3,4};
            for(std::size_t frame=0;frame<count;frame+=s.pcm.channels)
                for(unsigned lane=0;lane<s.pcm.channels;++lane)
                    values[frame+lane]=Quantize(s.pcm.samples[s.cursor+frame+
                        (s.pcm.channels==6?lanes[lane]:lane)]*s.gain);
        }
        if(!s.Submit(std::move(values),error))return false;
        s.cursor+=count;
    }
    return true;
}
void NativeNisCountdownAudio::SetStereoLevels(float left,float right) {
    if(state_->pcm.channels!=1)return;
    state_->spatial=true;
    state_->left=std::clamp(left,0.f,1.f);
    state_->right=std::clamp(right,0.f,1.f);
}
void NativeNisCountdownAudio::SetVolume(float gain){state_->gain=std::isfinite(gain)?std::clamp(gain,0.f,1.f):0;}
const NativeNisStreamSelection& NativeNisCountdownAudio::Selection()const{return state_->selection;}
} // namespace nfs::audio
