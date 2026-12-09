#pragma once
#include "game/audio/vehicle/native_siren_graph.h"
#include <algorithm>
#include <stdexcept>
#include <limits>
namespace nfs::audio {
// Callback27's selector-backed player, shared by Skid and Camera. The PCM
// owner remains NativeSirenPlayback; this helper only publishes graph state.
struct NativeAemsGraphPlayer final {
    static unsigned ImageWord(const NativeSirenGraph& graph,std::size_t offset) {
        if(offset>graph.image_.size()||graph.image_.size()-offset<4)
            throw std::runtime_error("truncated AEMS player selector word");
        const auto* bytes=graph.image_.data()+offset;
        return unsigned(bytes[0])|unsigned(bytes[1])<<8|
               unsigned(bytes[2])<<16|unsigned(bytes[3])<<24;
    }
    static unsigned Validate(const NativeSirenGraph& graph,unsigned node) {
        if(node>graph.data_.size()||graph.data_.size()-node<28)
            throw std::runtime_error("truncated AEMS player record");
        const unsigned parameters=graph.B(node+14);
        if(parameters>(graph.data_.size()-node-28)/12)
            throw std::runtime_error("truncated AEMS player parameter records");
        const std::size_t table=graph.U(node+4);
        const unsigned count=ImageWord(graph,table);
        if(!count||count>unsigned(std::numeric_limits<int>::max())||
           count>(graph.image_.size()-table-4)/12)
            throw std::runtime_error("invalid AEMS player selector size");
        for(unsigned index=0;index<count;++index) {
            const std::size_t row=table+4+std::size_t(index)*12;
            if(ImageWord(graph,row)!=0xff00u||ImageWord(graph,row+8))
                throw std::runtime_error("unsupported AEMS player selector row");
        }
        return count;
    }
    static unsigned Step(NativeSirenGraph& graph,unsigned node,
                         NativeSirenGraph::Player& output) {
        const int wanted=std::clamp(graph.I(node+24),0,2);
        const int current=std::int8_t(graph.B(node+12));
        const int kind=std::int8_t(graph.B(node+16));
        output.restart=false;
        if(wanted!=current) {
            if(wanted==0)graph.Byte(node+16,0xff);
            else if(wanted==1&&kind<0&&!(current==2&&graph.B(node+13)==1)) {
                output.restart=true;
                graph.Byte(node+16,0);
            }
            graph.Byte(node+13,unsigned(current));
            graph.Byte(node+12,unsigned(wanted));
        }
        output.active=wanted==1&&std::int8_t(graph.B(node+16))>=0;
        const std::size_t table=graph.U(node+4);
        // The selector table belongs to the immutable bank and was validated on load.
        const unsigned count=ImageWord(graph,table);
        const auto selected=unsigned(std::clamp(graph.I(node+20),0,int(count)-1));
        output.selector=ImageWord(graph,table+8+std::size_t(selected)*12);
        output.parameters={4096,0,32767,0,0,0,65535,0,32767};
        for(unsigned index=0;index<graph.B(node+14);++index) {
            const unsigned field=node+28+index*12;
            const unsigned type=graph.B(field);
            if(type<output.parameters.size())output.parameters[type]=graph.I(field+8);
            if(output.active)graph.W(field+4,graph.U(field+8));
        }
        return std::int8_t(graph.B(node+16))<0?0:unsigned(wanted);
    }
};
}
