#include "game/audio/effects/native_camera_sound_graph.h"
#include "game/audio/vehicle/native_aems_graph_player.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
namespace nfs::audio {
namespace {
bool Range(std::span<const std::uint8_t> bytes,std::size_t offset,std::size_t count) {
    return offset<=bytes.size()&&count<=bytes.size()-offset;
}
unsigned Word(std::span<const std::uint8_t> bytes,std::size_t offset) {
    if(!Range(bytes,offset,4))throw std::runtime_error("truncated camera sound module word");
    return unsigned(bytes[offset])|unsigned(bytes[offset+1])<<8|
           unsigned(bytes[offset+2])<<16|unsigned(bytes[offset+3])<<24;
}
}
bool NativeCameraSoundGraph::Load(const std::filesystem::path& path,std::string& error) {
    try {
        std::ifstream input(path,std::ios::binary);
        if(!input)throw std::runtime_error("cannot open camera sound module");
        std::vector<std::uint8_t> image{std::istreambuf_iterator<char>(input),{}};
        if(!Range(image,0,0x5c)||std::memcmp(image.data(),"ABKC",4))
            throw std::runtime_error("invalid camera sound module");
        const std::size_t section=Word(image,0x1c);
        if(!Range(image,section,0x3c+3*4))
            throw std::runtime_error("truncated camera sound section");
        const std::size_t source=Word(image,section+0x2c);
        const unsigned bytes=Word(image,section+0x30);
        if(image[section+0x24]!=3||bytes!=0x180||!Range(image,source,bytes))
            throw std::runtime_error("unsupported FX_Camera template");

        NativeCameraSoundGraph next;
        next.core_.data_.assign(image.begin()+source+24,image.begin()+source+bytes);
        next.core_.image_=std::move(image);
        if(next.core_.U(0x24)!=8)
            throw std::runtime_error("invalid camera sound input directory");
        for(unsigned index=0;index<next.players_.size();++index) {
            const unsigned relative=Word(next.core_.image_,section+0x3c+index*4);
            if(relative<24||relative>=bytes)
                throw std::runtime_error("invalid camera sound player address");
            const unsigned node=relative-24;
            if(node!=0x80+index*0x40)
                throw std::runtime_error("unsupported camera sound player placement");
            next.playerNodes_[index]=node;
            const unsigned count=NativeAemsGraphPlayer::Validate(next.core_,node);
            const std::size_t table=next.core_.U(node+4);
            for(unsigned row=0;row<count;++row) {
                const unsigned sample=Word(next.core_.image_,table+8+std::size_t(row)*12);
                if(std::find(next.samples_.begin(),next.samples_.end(),sample)==next.samples_.end())
                    next.samples_.push_back(sample);
            }
        }
        next.initial_=next.core_.data_;
        next.Restart();
        *this=std::move(next);
        error.clear();
        return true;
    } catch(const std::exception& failure) {
        // A failed replacement must not leave the preceding executable graph.
        *this={};
        error=failure.what();
        return false;
    }
}
void NativeCameraSoundGraph::Restart() {
    if(initial_.empty())throw std::runtime_error("camera sound graph is not loaded");
    core_.data_=initial_;
    players_={};
    finished_=false;
}
void NativeCameraSoundGraph::RequestRelease() {
    if(!initial_.empty())core_.W(0x10,1);
}
unsigned NativeCameraSoundGraph::PlayerStep(unsigned node,unsigned index) {
    if(node!=playerNodes_.at(index))
        throw std::runtime_error("camera sound player placement mismatch");
    return NativeAemsGraphPlayer::Step(core_,node,players_.at(index));
}
void NativeCameraSoundGraph::PlayerFinished(unsigned index) {
    if(index>=players_.size()||!players_[index].active)return;
    core_.Byte(playerNodes_[index]+16,0xff);
    players_[index].active=false;
}
unsigned NativeCameraSoundGraph::Destroy(unsigned node) {
    if(core_.U(node+12)) {
        finished_=true;
        for(auto& player:players_)player.active=false;
    }
    return 0;
}
std::span<const NativeCameraSoundGraph::Player> NativeCameraSoundGraph::Update(
        std::span<const int,8> input,float milliseconds) {
    if(initial_.empty()||!std::isfinite(milliseconds)||milliseconds<=0)
        throw std::runtime_error("invalid camera sound update");
    struct Restore {
        platform::NativeFpMode previous=platform::NativeFpMode::Capture();
        ~Restore(){previous.Apply();}
    } restore;
    platform::NativeFpMode::ApplyDeviceMode();
    if(!finished_) {
        core_.elapsed_=milliseconds;
        for(unsigned index=0;index<input.size();++index)
            core_.W(0x28+index*4,std::bit_cast<unsigned>(input[index]));
        Step();
    }
    return players_;
}
void NativeCameraSoundGraph::Step() {
    auto& graph=core_;
    unsigned node=0;
    const auto publish=[&](unsigned value,std::initializer_list<unsigned> destinations) {
        for(unsigned offset:destinations)graph.W(node+offset,value);
    };
    // Installed FX_Camera module calls/connections, bank offsets A4..168.
    publish(graph.Take(node),{0x150});node+=0x14;
    publish(graph.U(node+0x18),{0x64});
    publish(graph.U(node+0x1c),{0x4c,0x5c});
    publish(graph.U(node+0x20),{0x34});node+=0x34;
    publish(graph.U(node)+graph.U(node+4),{0x5c,0x8});node+=8;
    publish(graph.U(node)+graph.U(node+4),{0x94});node+=8;
    publish(graph.Sum(node),{0x64});node+=0x10;
    publish(graph.Room(node),{0x94});node+=0xc;
    publish(graph.Triple(node),{0x3c,0x7c,0xbc});node+=0xc;
    PlayerStep(node,0);node+=0x40;
    PlayerStep(node,1);node+=0x40;
    publish(PlayerStep(node,2),{0x48});node+=0x34;
    publish(graph.Latch(node),{0x20});node+=0x18;
    publish(graph.Any(node),{0x18});node+=0xc;
    Destroy(node);
}
}
