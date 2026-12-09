#include "game/audio/music/native_menu_music.h"
#include "game/audio/music/native_music_stereo.h"
#include "game/audio/music/native_music_part_publication.h"
#include "game/audio/music/native_music_service_timer.h"

#include "game/attrib/images/native_attribute_access.h"
#include "game/video/streams/native_movie_decoder.h"
#include "game/math/scalar/random.h"
#include "game/audio/music/pursuit_music_bank_identifiers.h"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <deque>
#include <fstream>
#include <limits>
#include <unordered_set>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#else
#include <SDL2/SDL.h>
#endif

namespace nfs::audio {
namespace {
using Clock = std::chrono::steady_clock;
using Image = attrib::NativeAttributeImage;

std::uint32_t MusicServiceTick() {
    static const auto started=Clock::now();
    using Tick=std::chrono::duration<std::uint64_t,std::ratio<1,100>>;
    return static_cast<std::uint32_t>(std::chrono::duration_cast<Tick>(
        Clock::now()-started).count());
}

// Frontend output calibration at unity device volume, measured on i686 with
// both the splash cue and licensed music against the decoded PFData samples.
constexpr float kFrontendMusicOutputGain = 0.215f;

std::uint32_t Word(const std::uint8_t* bytes) {
    return unsigned(bytes[0]) | (unsigned(bytes[1])<<8) |
           (unsigned(bytes[2])<<16) | (unsigned(bytes[3])<<24);
}
unsigned Half(const Image& image, std::size_t p) {
    return unsigned(image.bytes[p]) | (unsigned(image.bytes[p+1])<<8);
}

// Windows installed resource names are case insensitive. Resolve the actual
// spelling component by component on the native Linux filesystem as well.
std::filesystem::path ResourcePath(std::filesystem::path root, const char* name) {
    for (const auto& component : std::filesystem::path(name)) {
        auto exact = root/component;
        std::error_code ec;
        if (!std::filesystem::exists(exact,ec)) {
            auto fold=[](std::string s) {
                for (char& c:s) if(c>='A' && c<='Z') c+='a'-'A';
                return s;
            };
            const auto wanted=fold(component.string());
            for (std::filesystem::directory_iterator it(root,ec),end; !ec && it!=end; it.increment(ec)) {
                if (fold(it->path().filename().string())==wanted) { exact=it->path(); break; }
            }
        }
        root=std::move(exact);
    }
    return root;
}

class PcmQueue {
public:
    ~PcmQueue() { Close(); }
    bool Submit(video::DecodedMovieAudio&& audio, std::string& error) {
        if (audio.pcm.empty()) return true;
        if (!audio.sampleRate || audio.channels!=2 || audio.pcm.size()%audio.channels) {
            error="invalid licensed music PCM format"; return false;
        }
        if (!rate_ && !Open(audio.sampleRate,error)) return false;
        if (rate_!=audio.sampleRate) { error="licensed music sample rate changed";return false; }
        const auto bytes=audio.pcm.size()*sizeof(std::int16_t);
        if(bytes>std::numeric_limits<unsigned>::max()) { error="licensed music packet too large";return false; }
#ifdef _WIN32
        Collect();
        auto block=std::make_unique<Block>();
        block->pcm=std::move(audio.pcm);
        block->header.lpData=reinterpret_cast<char*>(block->pcm.data());
        block->header.dwBufferLength=static_cast<DWORD>(bytes);
        if(waveOutPrepareHeader(device_,&block->header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR) {
            error="cannot prepare licensed music output";return false;
        }
        if(waveOutWrite(device_,&block->header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR) {
            waveOutUnprepareHeader(device_,&block->header,sizeof(WAVEHDR));
            error="cannot queue licensed music output";return false;
        }
        blocks_.push_back(std::move(block));
#else
        if(SDL_QueueAudio(device_,audio.pcm.data(),static_cast<Uint32>(bytes))!=0) {
            error=std::string("cannot queue licensed music: ")+SDL_GetError();return false;
        }
        emptySince_={};
#endif
        submittedFrames_+=bytes/4u;
        submitted_=true;
        return true;
    }
    bool Start(std::string& error) {
        if(!rate_ || started_) return true;
#ifdef _WIN32
        if(waveOutRestart(device_)!=MMSYSERR_NOERROR) {error="cannot start licensed music output";return false;}
#else
        (void)error;
        SDL_PauseAudioDevice(device_,0);
#endif
        started_=true;return true;
    }
    bool Submitted() const {return submitted_;}
    std::uint64_t SubmittedFrames()const{return submittedFrames_;}
    std::uint64_t ConsumedFrames()const {
        const auto queued=QueuedFramesSnapshot();
        return submittedFrames_>=queued?submittedFrames_-queued:0;
    }
    bool Started() const {return started_;}
    unsigned SampleRate() const {return rate_;}
    unsigned QueuedFramesSnapshot() const {
        if(!rate_)return 0;
        std::uint64_t bytes=0;
#ifdef _WIN32
        for(const auto& block:blocks_)
            if(!(block->header.dwFlags&WHDR_DONE))bytes+=block->header.dwBufferLength;
#else
        bytes=SDL_GetQueuedAudioSize(device_);
#endif
        return unsigned(bytes/4u);
    }
    double QueuedSeconds() {
        if(!rate_) return 0;
#ifdef _WIN32
        Collect();std::uint64_t bytes=0;
        for(const auto& block:blocks_) bytes+=block->header.dwBufferLength;
#else
        const std::uint64_t bytes=SDL_GetQueuedAudioSize(device_);
#endif
        return double(bytes)/(rate_*4u);
    }
    bool Drained() {
        if(!rate_) return true;
#ifdef _WIN32
        Collect();return blocks_.empty();
#else
        if(SDL_GetQueuedAudioSize(device_)!=0) {emptySince_={};return false;}
        const auto now=Clock::now();
        if(emptySince_==Clock::time_point{}) emptySince_=now;
        return std::chrono::duration<double>(now-emptySince_).count()>=period_;
#endif
    }
    void Close() {
#ifdef _WIN32
        if(device_) {
            waveOutReset(device_);
            for(auto& block:blocks_) waveOutUnprepareHeader(device_,&block->header,sizeof(WAVEHDR));
            blocks_.clear();waveOutClose(device_);device_=nullptr;
        }
#else
        if(device_) {SDL_ClearQueuedAudio(device_);SDL_CloseAudioDevice(device_);device_=0;}
        if(audioInitialized_) {SDL_QuitSubSystem(SDL_INIT_AUDIO);audioInitialized_=false;}
        emptySince_={};
#endif
        rate_=0;started_=submitted_=false;submittedFrames_=0;
    }
private:
    bool Open(unsigned rate,std::string& error) {
#ifdef _WIN32
        WAVEFORMATEX format{};
        format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=2;format.nSamplesPerSec=rate;
        format.wBitsPerSample=16;format.nBlockAlign=4;format.nAvgBytesPerSec=rate*4;
        if(waveOutOpen(&device_,WAVE_MAPPER,&format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) {
            error="cannot open licensed music output";return false;
        }
        if(waveOutPause(device_)!=MMSYSERR_NOERROR) {
            waveOutClose(device_);device_=nullptr;error="cannot pause licensed music output";return false;
        }
#else
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0) {error=SDL_GetError();return false;}
        audioInitialized_=true;
        SDL_AudioSpec desired{},obtained{};
        desired.freq=static_cast<int>(rate);desired.channels=2;desired.format=AUDIO_S16SYS;desired.samples=1024;
        device_=SDL_OpenAudioDevice(nullptr,0,&desired,&obtained,0);
        if(!device_) {error=std::string("cannot open licensed music output: ")+SDL_GetError();return false;}
        period_=double(obtained.samples)/obtained.freq;
#endif
        rate_=rate;return true;
    }
#ifdef _WIN32
    struct Block {WAVEHDR header{};std::vector<std::int16_t> pcm;};
    void Collect() {
        while(!blocks_.empty() && (blocks_.front()->header.dwFlags&WHDR_DONE)) {
            if(waveOutUnprepareHeader(device_,&blocks_.front()->header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR) break;
            blocks_.pop_front();
        }
    }
    HWAVEOUT device_=nullptr;
    std::deque<std::unique_ptr<Block>> blocks_;
#else
    SDL_AudioDeviceID device_=0;
    bool audioInitialized_=false;
    double period_=0;
    Clock::time_point emptySince_{};
#endif
    unsigned rate_=0;
    bool started_=false,submitted_=false;
    std::uint64_t submittedFrames_=0;
};

bool ResolveSegments(const Image& map,unsigned event,std::vector<unsigned>& segments,std::string& error,
                     NativeMusicPartEntry* part=nullptr) {
    const auto events=map.Word(0x1c),nodes=map.Word(0x14),table=map.Word(0x34),end=map.Word(0x38);
    const unsigned nodeCount=Half(map,0x12);
    if(!map.Range(events,unsigned(map.bytes[0xf])*2) || !map.Range(nodes,(nodeCount+1u)*2) ||
       end<table || !map.Range(table,end-table) || (end-table)%8) {
        error="invalid PFData music map tables";return false;
    }
    unsigned node=~0u;
    // PFData event identifiers occupy the low 24 bits; the high byte is
    // the script command count. Licensed previewValue includes request flags.
    for(unsigned i=0;i<map.bytes[0xf];++i) {
        const auto p=Half(map,events+i*2)*4u;
        if(!map.Range(p,20)) {error="truncated PFData music event";return false;}
        if((map.Word(p+12)&0xffffffu)!=(event&0xffffffu)) continue;
        const unsigned count=map.bytes[p+15];
        if(!map.Range(p+20,count*12)) {error="truncated PFData music event commands";return false;}
        for(unsigned j=0;j<count;++j) {
            const auto command=p+20+j*12;
            if(map.Word(command)==0x11000001u && map.Word(command+4)==0x00030400u)
                node=map.Word(command+8)&0xffffu;
        }
        break;
    }
    std::unordered_set<unsigned> visited;
    while(node<=nodeCount && visited.insert(node).second) {
        const auto p=Half(map,nodes+node*2)*4u;
        if(!map.Range(p,16)) break;
        const unsigned sample=Half(map,p),kind=map.Word(p+4)>>20;
        if(sample==0xffffu) {
            if(!segments.empty()) return true;
            break;
        }
        // StepPastMarkers830260 announces a zero-marker with side effects
        // only in the live playback turn. Load records its place without acting.
        const bool partMarker=NativeMusicPartMarker(map.Word(p));
        if(part && part->node==~0u && partMarker)
            *part={node,static_cast<unsigned>(segments.size())};
        if(!partMarker && kind==0x14u) {
            // PFData nodes number samples from one; the stream-offset table starts at zero.
            if(!sample || sample>(end-table)/8) break;
            segments.push_back(sample-1);
        } else if(!partMarker && kind!=0x11u) break;
        // The licensed frontend branch is an authored unconditional chain.
        // Interactive pursuit graphs use the separate graph owner below and
        // must not silently degrade to sequential samples here.
        if(((map.Word(p+4)>>12)&31u)!=1 || !map.Range(p+16,4) ||
           (map.Word(p+16)&0xffffu)!=0x7f00u) break;
        node=map.Word(p+16)>>16;
    }
    error="unsupported licensed PFData node chain for event "+std::to_string(event);
    return false;
}
} // namespace

struct NativeMenuMusic::State {
    std::vector<MenuMusicTrack> tracks;
    std::vector<NativeMusicPartEntry> partEntries;
    NativeMusicPartPublication partPublication;
    NativeMusicServiceTimer serviceTimer;
    bool pursuitBeginPending=false,ambienceEventPending=false;
    std::vector<unsigned> pendingPursuitEvents;
    std::vector<unsigned> titleSegments;
    bool titleActive=false,pursuitActive=false,ambienceActive=false;
    unsigned ambienceBank=0;
    NativePursuitMusicGraph ambience;
    NativeMusicStereo musicStereo;
    double ambienceSeconds=0;
    unsigned pursuitArrangement=0,initialPursuitArrangement=0;
    NativePursuitMusicGraph pursuit;
    Image map;
    std::ifstream music;
    std::uint64_t fileBytes=0,segmentEnd=0;
    std::vector<std::uint8_t> packet;
    video::NativeEaAudioDecoder decoder;
    PcmQueue output;
    struct Selection {
        unsigned enabled=0,pending=0;
        int previous=-1;
    };
    std::array<Selection,2> selection{};
    std::size_t currentTrack=0,nextSegment=0;
    unsigned licensedContext=0;
    float gain=1;
    bool playing=false,decoderOpen=false,draining=false,trackEnded=false,preview=false;
    bool trace=[] {
        const char* value=std::getenv("ROCKPORT_WORLD_TRACE");
        return sizeof(void*)==8 && value && value[0] && std::strcmp(value,"0")!=0;
    }();
    unsigned traceSegment=0,traceDecodedChannels=0;
    std::uint64_t traceFrames=0,traceUnequal=0,traceNonzero=0;

    bool DispatchPendingEvents(std::string& error) {
        if(ambienceEventPending) {
            if(!ambience.Event(PursuitMusicBankIdentifiers::Read(ambienceBank),error))return false;
            ambienceEventPending=false;
        }
        if(pursuitBeginPending) {
            if(!pursuit.Begin(pursuitArrangement,error))return false;
            pursuitBeginPending=false;
        }
        for(unsigned event:pendingPursuitEvents) {
            const auto revision=pursuit.Revision();
            if(!pursuit.Event(event,error))return false;
            if(revision!=pursuit.Revision()) {
                // Retain already queued PCM; the new live plan selects the
                // following segment after its event actually executes.
                decoder.Close();decoderOpen=draining=trackEnded=false;playing=true;
            }
        }
        pendingPursuitEvents.clear();
        return true;
    }

    bool ReadChunk(unsigned& tag,std::string& error) {
        std::array<std::uint8_t,8> header;
        const auto position=music.tellg();
        if(position<0 || std::uint64_t(position)>segmentEnd || segmentEnd-std::uint64_t(position)<8 ||
           !music.read(reinterpret_cast<char*>(header.data()),header.size())) {
            error="truncated licensed music chunk";return false;
        }
        tag=Word(header.data());const auto length=Word(header.data()+4);
        if(length<8 || length>8u*1024u*1024u || length>segmentEnd-std::uint64_t(position)) {
            error="invalid licensed music chunk size";return false;
        }
        packet.resize(length-8);
        if(!music.read(reinterpret_cast<char*>(packet.data()),packet.size())) {
            error="cannot read licensed music chunk";return false;
        }
        return true;
    }
    bool OpenSegment(unsigned index,std::string& error) {
        const auto table=map.Word(0x34),count=(map.Word(0x38)-table)/8;
        if(index>=count) {error="licensed music segment index out of range";return false;}
        const auto offset=std::uint64_t(map.Word(table+index*8))*128;
        segmentEnd=index+1<count ? std::uint64_t(map.Word(table+(index+1)*8))*128 : fileBytes;
        if(offset>=segmentEnd || segmentEnd>fileBytes) {error="invalid licensed music segment extent";return false;}
        music.clear();music.seekg(static_cast<std::streamoff>(offset));
        unsigned tag;
        if(!ReadChunk(tag,error)) return false;
        if(tag!=0x6c484353u) {error="licensed music segment has no SCHl header";return false;}
        if(!decoder.Open(packet,error)) return false;
        if(trace)traceSegment=index;
        decoderOpen=true;draining=false;return true;
    }
    bool Submit(video::DecodedMovieAudio&& pcm,std::string& error) {
        if(trace && !pcm.pcm.empty())traceDecodedChannels=pcm.channels;
        if(pcm.channels==4){
            if(!pcm.sampleRate||pcm.pcm.size()%4){error="invalid quad music PCM format";return false;}
            std::vector<std::int16_t> stereo(pcm.pcm.size()/2);
            for(std::size_t frame=0;frame<pcm.pcm.size()/4;++frame){
                const float level=gain*(ambienceActive?ambience.VolumeAt(ambienceSeconds*1000.0):1.f);
                const auto mixed=musicStereo.Quad(std::span<const std::int16_t,4>(pcm.pcm.data()+frame*4,4),level);
                stereo[frame*2]=mixed[0];stereo[frame*2+1]=mixed[1];
                if(ambienceActive)ambienceSeconds+=1.0/pcm.sampleRate;
            }
            pcm.pcm=std::move(stereo);pcm.channels=2;
        } else if(ambienceActive && pcm.sampleRate && pcm.channels) {
            for(std::size_t i=0;i<pcm.pcm.size();i+=pcm.channels) {
                const float level=gain*ambience.VolumeAt(ambienceSeconds*1000.0);
                for(unsigned channel=0;channel<pcm.channels;++channel)
                    pcm.pcm[i+channel]=static_cast<std::int16_t>(pcm.pcm[i+channel]*level);
                ambienceSeconds+=1.0/pcm.sampleRate;
            }
        } else if(gain!=1)for(auto& sample:pcm.pcm)sample=static_cast<std::int16_t>(sample*gain);
        const auto frames=pcm.pcm.size()/2;
        std::uint64_t unequal=0,nonzero=0;
        if(trace && pcm.channels==2)for(std::size_t i=0;i+1<pcm.pcm.size();i+=2) {
            unequal+=pcm.pcm[i]!=pcm.pcm[i+1];
            nonzero+=pcm.pcm[i]!=0 || pcm.pcm[i+1]!=0;
        }
        if(!output.Submit(std::move(pcm),error) || !output.Start(error)) return false;
        if(trace){traceFrames+=frames;traceUnequal+=unequal;traceNonzero+=nonzero;}

        return true;
    }
};

NativeMenuMusic::NativeMenuMusic():state_(std::make_unique<State>()) {}
NativeMenuMusic::~NativeMenuMusic()=default;

bool ReadNativeMusicRoster(const std::filesystem::path& root,std::vector<MenuMusicTrack>& tracks,std::string& error) {
    tracks.clear();
    attrib::NativeAttributeAccess access;
    auto& attributes=access.image;
    if(!attributes.Load(ResourcePath(root,"GLOBAL/attributes.bin"),"db",error))return false;
    // Serialized licensed_music records, not native pointer-shaped i686
    // LicensedTrack objects. Their resource strings follow stringkey triples.
    const auto reference=[&](const auto& collection,unsigned key,unsigned index) {
        const auto offset=access.Value(collection,key,index);
        return attributes.Range(offset,12)?attributes.Find(attributes.Word(offset),attributes.Word(offset+4)):nullptr;
    };
    const auto* source=attributes.Find(0xd3c18f03u,0x7e4b0ed2u);
    const auto* roster=source?reference(*source,0x5611db83u,0):nullptr;
    if(!roster){error="missing licensed music roster";return false;}
    unsigned count=0;
    access.Value(*roster,0x737714deu,0,&count);
    if(!count||count>30){error="invalid licensed music roster size";return false;}
    for(unsigned index=0;index<count;++index) {
        const auto* selected=reference(*roster,0x737714deu,index);
        if(!selected||!attributes.Range(selected->base,0x48)){error="missing licensed track";return false;}
        const auto& record=*selected;
        const auto context=attributes.String(attributes.Pointer(record.base+0x44));
        MenuMusicTrack track;
        track.defaultContexts=context=="FE"?1:context=="IG"?2:context=="AL"?3:0;
        track.artist=attributes.String(attributes.Pointer(record.base+0xc));
        track.title=attributes.String(attributes.Pointer(record.base+0x1c));
        track.album=attributes.String(attributes.Pointer(record.base+0x2c));
        track.event=attributes.Word(record.base+0x30);
        if(track.artist.empty() || track.title.empty() || !track.event) {
            error="invalid licensed music record";
            return false;
        }
        tracks.push_back(std::move(track));
    }
    return true;
}

bool NativeMenuMusic::Load(const std::filesystem::path& root,std::string& error) {
    auto state=std::make_unique<State>();
    std::ifstream map(ResourcePath(root,"SOUND/PFDATA/MW_Music.mpf"),std::ios::binary);
    if(!map) {error="cannot open PFData music map";return false;}
    state->map.bytes.assign(std::istreambuf_iterator<char>(map),{});
    if(!state->map.Range(0,0x48) || state->map.Word(0)!=0x50464478u || state->map.Word(4)!=0x01b00105u) {
        error="unsupported PFData music map revision";return false;
    }
    if(!state->pursuit.Load(state->map.bytes,error))return false;
    // SplashScreen posts kind 0x10; ReceiveEvent (4F0770) selects this PFData event.
    if(!ResolveSegments(state->map,0x01c53fc7u,state->titleSegments,error))return false;
    if(!ReadNativeMusicRoster(root,state->tracks,error))return false;
    state->partEntries.resize(state->tracks.size());
    for(unsigned index=0;index<state->tracks.size();++index) {
        auto& track=state->tracks[index];
        if(!ResolveSegments(state->map,track.event,track.segments,error,&state->partEntries[index]))return false;
    }
    state->music.open(ResourcePath(root,"SOUND/PFDATA/MW_Music.mus"),std::ios::binary|std::ios::ate);
    if(!state->music || state->music.tellg()<0) {error="cannot open licensed music stream";return false;}
    state->fileBytes=static_cast<std::uint64_t>(state->music.tellg());
    // SFXObj_PFEATrax construction4F8830 initializes the resident owner once.
    state->initialPursuitArrangement=(math::RandomBelow(4)+1u)&3u;
    state_=std::move(state);InstallOwner();error.clear();return true;
}

void NativeMenuMusic::InstallOwner() {
    Stop();
    state_->serviceTimer.Install(MusicServiceTick());
}

bool NativeMenuMusic::PumpTitle(float gain,std::string& error) {
    auto& s=*state_;
    if(!s.titleActive) {
        Stop();
        s.titleActive=true;
        s.playing=true;
        s.nextSegment=0;
        s.serviceTimer.Request();
    }
    s.gain=std::clamp(gain,0.f,1.f)*kFrontendMusicOutputGain;
    return PumpSegments(s.titleSegments,error);
}
bool NativeMenuMusic::Pump(bool active,std::string& error) {
    if(!active){
        if(state_->playing || state_->pursuitActive || state_->ambienceActive)Stop();
        state_->serviceTimer.Service(MusicServiceTick());
        error.clear();return true;
    }
    return PumpLicensed(false,{},1,error);
}
bool NativeMenuMusic::PumpLicensed(bool driving,std::span<const std::uint8_t> profile,float gain,std::string& error) {
    error.clear();auto& s=*state_;
    if(s.titleActive || s.pursuitActive || s.ambienceActive)Stop();
    if(s.tracks.empty()) {error="licensed menu music is not loaded";return false;}
    s.gain=std::clamp(gain,0.f,1.f)*(driving ? 1.f : kFrontendMusicOutputGain);
    const unsigned context=driving?2:1;
    constexpr unsigned slots=0x10+0x59f9+4+32;
    constexpr unsigned shuffle=slots+0xf0+0x7c-0x24;
    if(!profile.empty()&&profile.size()<shuffle+4){error="truncated music profile";return false;}
    const auto indexAt=[&](unsigned slot){
        return profile.empty()?slot:Word(profile.data()+slots+8*slot);
    };
    unsigned enabled=0;
    for(unsigned slot=0;slot<s.tracks.size();++slot){
        const unsigned index=indexAt(slot);
        const unsigned kind=profile.empty()?s.tracks[slot].defaultContexts:profile[slots+8*slot+4];
        if(index<s.tracks.size()&&kind<=3&&(kind&context))enabled|=1u<<index;
    }
    enabled&=0x0fffffffu;
    auto& selection=s.selection[driving?1:0];
    if(enabled!=selection.enabled){selection={enabled,enabled,-1};}
    if(s.playing&&!s.preview&&!(enabled&(1u<<s.currentTrack)))Stop();
    if(!enabled&&!s.preview){s.serviceTimer.Service(MusicServiceTick());return true;}
    // ConfigureStream4DF9F0 selects a distinct FE/IG request slot. A song
    // allowed in both contexts still needs the destination slot's selection.
    const bool contextChanged=!s.preview && s.licensedContext!=context;
    if(!s.playing || contextChanged) {
        // AdvanceVoiceRequest 4F4CD0 selects separately for FE and IG,
        // walks the profile order, and excludes played bits until refill.
        unsigned chosen=0;
        if(!profile.empty()&&Word(profile.data()+shuffle)){
            if(!selection.pending)selection.pending=enabled;
            const unsigned live=std::popcount(selection.pending);
            // 4AECF0 returns the previous ticker word modulo live before
            // stirring it. The next pick seeds its word from the timer again.
            unsigned ordinal=static_cast<unsigned>(Clock::now().time_since_epoch().count())%live;
            unsigned bits=selection.pending;
            while(ordinal--){bits&=bits-1;}
            chosen=std::countr_zero(bits);
        }else{
            bool found=false;
            for(unsigned pass=0;pass<2&&!found;++pass){
                for(unsigned slot=unsigned(selection.previous+1);slot<s.tracks.size();++slot){
                    const unsigned index=indexAt(slot);
                    if(index<s.tracks.size()&&(selection.pending&(1u<<index))){
                        chosen=index;selection.previous=slot;found=true;break;
                    }
                }
                if(!found){selection.pending=enabled;selection.previous=-1;}
            }
            if(!found)return true;
        }
        selection.pending&=~(1u<<chosen);
        if(!selection.pending)selection.pending=enabled&~(1u<<chosen);
        // SelectTarget4F6C80/SendPathEvent4F0660 retain an equal event.
        // Preserve that stream's position and publication on a same-song pick.
        if(!s.playing || s.currentTrack!=chosen) {
            Stop();
            s.currentTrack=chosen;
            s.nextSegment=0;s.playing=true;
            s.partPublication.Request(s.tracks[chosen].event,s.partEntries[chosen]);
            s.serviceTimer.Request();
        }
        s.licensedContext=context;
    }
    return PumpSegments(s.tracks[s.currentTrack].segments,error);
}
bool NativeMenuMusic::PumpAmbience(unsigned bank,float gain,std::string& error) {
    auto& s=*state_;
    if(bank>=14)bank=s.ambienceActive?s.ambienceBank:0;
    if(!s.ambienceActive || bank!=s.ambienceBank) {
        Stop();
        if(!s.ambience.Load(s.map.bytes,error))return false;
        s.ambienceBank=bank;s.ambienceActive=s.playing=true;s.ambienceSeconds=0;
        s.ambienceEventPending=true;
        s.serviceTimer.Request();
    }
    s.gain=std::clamp(gain,0.f,1.f);
    return PumpSegments({},error);
}
bool NativeMenuMusic::PumpPursuit(std::int8_t control,float gain,std::string& error) {
    return PumpPursuit(state_->initialPursuitArrangement,control,gain,error);
}
bool NativeMenuMusic::PumpPursuit(unsigned arrangement,std::int8_t control,float gain,std::string& error) {
    error.clear();auto& s=*state_;
    if(arrangement>=4){error="invalid pursuit arrangement";return false;}
    if(!s.pursuitActive || s.pursuitArrangement!=arrangement) {
        Stop();
        s.pursuitActive=s.playing=true;s.pursuitArrangement=arrangement;
        s.pursuitBeginPending=true;
        s.serviceTimer.Request();
    }
    s.pursuit.SetControl(control);
    s.gain=std::clamp(gain,0.f,1.f);
    return PumpSegments({},error);
}
bool NativeMenuMusic::PursuitEvent(unsigned event,std::string& error) {
    auto& s=*state_;
    if(!s.pursuitActive){error="pursuit music is not active";return false;}
    s.pendingPursuitEvents.push_back(event);
    error.clear();return true;
}
bool NativeMenuMusic::PursuitStarted() const {return state_->pursuitActive && state_->output.Submitted();}
bool NativeMenuMusic::PursuitFinished() const {return state_->pursuitActive && !state_->playing;}
std::vector<NativePursuitMusicGraph::Signal> NativeMenuMusic::TakePursuitSignals() {
    return state_->pursuit.TakeSignals();
}
bool NativeMenuMusic::PumpSegments(std::span<const unsigned> segments,std::string& error) {
    auto& s=*state_;
    const bool service=s.serviceTimer.Service(MusicServiceTick());
    if(service && !s.DispatchPendingEvents(error))return false;
    // Only this owner's pending PFData event waits for a service turn.
    // Existing PCM continues to refill on every ordinary frontend pump.
    if(!s.serviceTimer.Active())return true;
    if(service && !s.titleActive && !s.pursuitActive && !s.ambienceActive && s.playing) {
        // The initial part marker is a control event before audio starts.
        s.partPublication.QueueMarker(s.tracks[s.currentTrack].event,0,0);
        if(s.partPublication.NeedsProgress())
            s.partPublication.Advance(s.output.ConsumedFrames());
    }
    if(service)s.serviceTimer.Finish(MusicServiceTick());
    if(s.trackEnded) {
        if(!s.titleActive && s.output.Drained()) {
            if(s.pursuitActive||s.ambienceActive){s.output.Close();s.playing=false;}
            else Stop();
        }
        return true;
    }
    // Decode only enough to cover a short device queue, on the existing FE
    // pump. No worker survives the frontend owner or reads the whole .mus.
    while(s.output.QueuedSeconds()<0.35) {
        if(!s.decoderOpen) {
            int segment;
            if(s.pursuitActive||s.ambienceActive) {
                if(!(s.ambienceActive?s.ambience:s.pursuit).NextSegment(segment,error))return false;
                if(segment<0){s.trackEnded=true;return true;}
            } else {
                if(s.nextSegment==segments.size()){s.trackEnded=true;return true;}
                if(!s.titleActive && s.playing) {
                    // Prefill only stages a later marker. The player's next
                    // control turn waits for its actual consumed-frame boundary.
                    s.partPublication.QueueMarker(s.tracks[s.currentTrack].event,
                        static_cast<unsigned>(s.nextSegment),s.output.SubmittedFrames());
                }
                segment=static_cast<int>(segments[s.nextSegment++]);
            }
            if(!s.OpenSegment(static_cast<unsigned>(segment),error))return false;
        }
        video::DecodedMovieAudio pcm;
        if(s.draining) {
            const auto result=s.decoder.Drain(pcm,error);
            if(result==video::MovieDecodeResult::Error) return false;
            if(result==video::MovieDecodeResult::EndOfStream) {s.decoder.Close();s.decoderOpen=false;continue;}
            if(!s.Submit(std::move(pcm),error)) return false;
            continue;
        }
        unsigned tag;
        if(!s.ReadChunk(tag,error)) return false;
        if(tag==0x6c444353u) { // SCDl.
            if(!s.decoder.Decode(s.packet,pcm,error) || !s.Submit(std::move(pcm),error)) return false;
        } else if(tag==0x6c454353u) s.draining=true; // SCEl, drain before next segment.
        else if(tag!=0x6c434353u) {error="unsupported licensed music chunk";return false;} // SCCl.
    }
    return true;
}
const MenuMusicTrack* NativeMenuMusic::TakeStartedTrack() {
    auto& s=*state_;
    if(!s.partPublication.Take())return nullptr;
    return &s.tracks[s.currentTrack];
}
const std::vector<MenuMusicTrack>& NativeMenuMusic::Tracks() const {return state_->tracks;}
NativeMusicPlaybackSnapshot NativeMenuMusic::PlaybackSnapshot() const {
    const auto& s=*state_;
    return {s.playing,s.titleActive,s.pursuitActive,s.ambienceActive,s.preview,
        s.decoderOpen,s.trackEnded,s.output.Started(),s.output.SampleRate(),s.output.QueuedFramesSnapshot(),
        s.pursuitArrangement,s.traceSegment,s.traceDecodedChannels,
        s.pursuitActive?s.pursuit.CurrentNode():s.ambienceActive?s.ambience.CurrentNode():-1,
        s.gain,s.traceFrames,s.traceUnequal,s.traceNonzero};
}
bool NativeMenuMusic::Preview(unsigned track,std::string& error) {
    auto& s=*state_;
    if(track>=s.tracks.size()){error="EA Trax preview track is outside the roster";return false;}
    // UIEATraxScreen550B80 sends the selected song's previewValue even when
    // its playlist playability is Off. Reuse the same decoded PFData stream.
    Stop();s.currentTrack=track;s.nextSegment=0;s.playing=s.preview=true;
    s.partPublication.Request(s.tracks[track].event,s.partEntries[track]);
    s.serviceTimer.Request();
    error.clear();return true;
}
void NativeMenuMusic::CancelPreview(){if(state_->preview)Stop();}
void NativeMenuMusic::Stop() {
    auto& s=*state_;s.output.Close();s.decoder.Close();
    s.licensedContext=0;s.partPublication.Reset();
    s.serviceTimer.Cancel();
    s.pursuitBeginPending=s.ambienceEventPending=false;s.pendingPursuitEvents.clear();
    s.pursuit.TakeSignals();s.ambience.TakeSignals();
    s.ambienceActive=s.pursuitActive=s.titleActive=s.playing=s.decoderOpen=s.draining=s.trackEnded=s.preview=false;
}
} // namespace nfs::audio
