#pragma once

#include <vulkan/vulkan_core.h>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

namespace nfs::platform::render::gpu::detail {

// A completed draw owns no legacy pointers. Its handles and uniform slices
// remain immutable until the enclosing frame fence completes.
// The common single-stream snapshot is inline. A queued multi-stream draw
// borrows one immutable tail from its device's flush-scoped stable storage.
struct VulkanDrawStreamTail {
    std::array<VkBuffer,16> vertices{};
    std::array<VkDeviceSize,16> vertexOffsets{};
    std::array<std::uint32_t,16> vertexStrides{};
};
struct VulkanDrawStreams {
    VkBuffer firstBuffer = VK_NULL_HANDLE;
    VkDeviceSize firstOffset = 0;
    std::uint32_t firstStride = 0;
    const VulkanDrawStreamTail* tail = nullptr;
    const VkBuffer& Buffer(unsigned stream) const {
        static constexpr VkBuffer zero{};
        return stream==0?firstBuffer:tail?tail->vertices[stream]:zero;
    }
    const VkDeviceSize& Offset(unsigned stream) const {
        static constexpr VkDeviceSize zero{};
        return stream==0?firstOffset:tail?tail->vertexOffsets[stream]:zero;
    }
    const std::uint32_t& Stride(unsigned stream) const {
        static constexpr std::uint32_t zero{};
        return stream==0?firstStride:tail?tail->vertexStrides[stream]:zero;
    }
    bool SameBuffers(const VulkanDrawStreams& other) const {
        if(firstBuffer!=other.firstBuffer)return false;
        if(tail==other.tail)return true;
        for(unsigned i=1;i<16;++i)if(Buffer(i)!=other.Buffer(i))return false;
        return true;
    }
    bool SameOffsets(const VulkanDrawStreams& other) const {
        if(firstOffset!=other.firstOffset)return false;
        if(tail==other.tail)return true;
        for(unsigned i=1;i<16;++i)if(Offset(i)!=other.Offset(i))return false;
        return true;
    }
    bool SameStrides(const VulkanDrawStreams& other) const {
        if(firstStride!=other.firstStride)return false;
        if(tail==other.tail)return true;
        for(unsigned i=1;i<16;++i)if(Stride(i)!=other.Stride(i))return false;
        return true;
    }
};

struct VulkanDrawState {
    VkPipeline pipeline = VK_NULL_HANDLE;
    std::array<VkDescriptorSet,2> descriptors{};
    std::array<std::uint32_t,3> dynamicOffsets{};
    VulkanDrawStreams streams;
    std::uint32_t vertexMask = 0;
    VkBuffer index = VK_NULL_HANDLE;
    VkDeviceSize indexOffset = 0;
    VkIndexType indexType = VK_INDEX_TYPE_UINT16;
    VkViewport viewport{};
    VkRect2D scissor{};
    bool operator==(const VulkanDrawState& other) const {
        return pipeline==other.pipeline && descriptors==other.descriptors &&
            dynamicOffsets==other.dynamicOffsets && streams.SameBuffers(other.streams) &&
            streams.SameOffsets(other.streams) && vertexMask==other.vertexMask &&
            index==other.index && indexOffset==other.indexOffset && indexType==other.indexType &&
            std::memcmp(&viewport,&other.viewport,sizeof(viewport))==0 &&
            scissor.offset.x==other.scissor.offset.x && scissor.offset.y==other.scissor.offset.y &&
            scissor.extent.width==other.scissor.extent.width && scissor.extent.height==other.scissor.extent.height;
    }
};
struct VulkanPreparedDraw {
    VulkanDrawState state;
    bool indexed = false;
    bool instanceInvariant = false;
    bool objectShader = false;
    bool objectZeroCopy = false;
    std::uint32_t objectBytes = 64;
    std::array<std::uint32_t,16> objectWords{};
    std::array<VkBuffer,3> uniformBuffers{};
    std::uint32_t count = 0, first = 0;
    std::int32_t base = 0;
    bool vertexIndexIndependent = false;
};
struct VulkanDrawGroup {
    unsigned first = 0, count = 0;
    bool instanced = false;
    VkBuffer indirect = VK_NULL_HANDLE;
    VkDeviceSize indirectOffset = 0;
    bool objects = false;
    VkDescriptorSet objectDescriptor = VK_NULL_HANDLE;
    std::uint32_t objectOffset = 0;
    bool geometryRebased = false;
};

inline bool RebaseVulkanVertexOffset(const VulkanPreparedDraw& head,const VulkanPreparedDraw& item,
                                    std::int32_t& base) {
    constexpr auto maximum=std::numeric_limits<std::int32_t>::max()-65535;
    const auto& x=head.state;const auto& y=item.state;
    if(!head.indexed || !item.indexed || !head.objectZeroCopy || !item.objectZeroCopy ||
       !head.instanceInvariant || !item.instanceInvariant ||
       !head.vertexIndexIndependent || !item.vertexIndexIndependent ||
       x.indexType!=VK_INDEX_TYPE_UINT16 || y.indexType!=VK_INDEX_TYPE_UINT16 ||
       !x.streams.SameBuffers(y.streams) || x.vertexMask!=y.vertexMask || !head.state.streams.SameStrides(item.state.streams) ||
       head.base<0 || head.base>maximum || item.base<0 || item.base>maximum)return false;
    bool found=false;
    std::int64_t delta=0;
    for(unsigned stream=0;stream<16;++stream) {
        const auto a=x.streams.Offset(stream),b=y.streams.Offset(stream);
        if(!(x.vertexMask&(1u<<stream)) || !head.state.streams.Stride(stream)) {
            if(a!=b)return false;
            continue;
        }
        const auto stride=head.state.streams.Stride(stream);
        const auto magnitude=b>=a?b-a:a-b;
        if(magnitude%stride || magnitude/stride>static_cast<std::uint64_t>(maximum))return false;
        const auto amount=static_cast<std::int64_t>(magnitude/stride);
        const auto current=b>=a?amount:-amount;
        if(found && current!=delta)return false;
        delta=current;found=true;
    }
    const auto adjusted=static_cast<std::int64_t>(item.base)+delta;
    if(!found || adjusted<0 || adjusted>maximum)return false;
    base=static_cast<std::int32_t>(adjusted);
    return true;
}

inline bool SameVulkanDrawParameters(const VulkanPreparedDraw& a,const VulkanPreparedDraw& b) {
    return a.indexed==b.indexed && a.count==b.count && a.first==b.first && a.base==b.base;
}

inline bool RebaseVulkanFirstVertex(const VulkanPreparedDraw& head,const VulkanPreparedDraw& item,
                                   std::uint32_t& first) {
    constexpr auto maximum=std::numeric_limits<std::uint32_t>::max();
    const auto& x=head.state;const auto& y=item.state;
    if(head.indexed || item.indexed || !head.objectZeroCopy || !item.objectZeroCopy ||
       !head.instanceInvariant || !item.instanceInvariant ||
       !head.vertexIndexIndependent || !item.vertexIndexIndependent ||
       !x.streams.SameBuffers(y.streams) || x.vertexMask!=y.vertexMask || !head.state.streams.SameStrides(item.state.streams) ||
       !head.count || !item.count ||
       static_cast<std::uint64_t>(head.first)+head.count>maximum ||
       static_cast<std::uint64_t>(item.first)+item.count>maximum)return false;
    bool found=false;
    std::int64_t delta=0;
    for(unsigned stream=0;stream<16;++stream) {
        const auto a=x.streams.Offset(stream),b=y.streams.Offset(stream);
        if(!(x.vertexMask&(1u<<stream)) || !head.state.streams.Stride(stream)) {
            if(a!=b)return false;
            continue;
        }
        const auto stride=head.state.streams.Stride(stream);
        const auto magnitude=b>=a?b-a:a-b;
        if(magnitude%stride || magnitude/stride>static_cast<std::uint64_t>(maximum))return false;
        const auto amount=static_cast<std::int64_t>(magnitude/stride);
        const auto current=b>=a?amount:-amount;
        if(found && current!=delta)return false;
        delta=current;found=true;
    }
    const auto adjusted=static_cast<std::int64_t>(item.first)+delta;
    if(!found || adjusted<0 || static_cast<std::uint64_t>(adjusted)+item.count>maximum)return false;
    first=static_cast<std::uint32_t>(adjusted);
    return true;
}

inline bool SameVulkanObjectState(const VulkanPreparedDraw& a,const VulkanPreparedDraw& b,
                                  bool differentParameters=false) {
    if(!a.objectShader || !b.objectShader || a.indexed!=b.indexed ||
       (!differentParameters && !SameVulkanDrawParameters(a,b)) ||
       a.objectZeroCopy!=b.objectZeroCopy || (a.objectZeroCopy && a.objectBytes!=b.objectBytes))return false;
    // Only the vertex float bank belongs to these instances.
    // Images, fragment constants, render parameters and geometry buffers stay common.
    const auto& x=a.state;const auto& y=b.state;
    std::int32_t rebased;
    std::uint32_t rebasedFirst;
    return x.pipeline==y.pipeline && x.descriptors==y.descriptors &&
        x.dynamicOffsets[1]==y.dynamicOffsets[1] && x.dynamicOffsets[2]==y.dynamicOffsets[2] &&
        x.streams.SameBuffers(y.streams) && x.vertexMask==y.vertexMask &&
        (x.streams.SameOffsets(y.streams) || (differentParameters &&
            (a.indexed?RebaseVulkanVertexOffset(a,b,rebased):RebaseVulkanFirstVertex(a,b,rebasedFirst)))) &&
        x.index==y.index && x.indexOffset==y.indexOffset && x.indexType==y.indexType &&
        std::memcmp(&x.viewport,&y.viewport,sizeof(x.viewport))==0 &&
        x.scissor.offset.x==y.scissor.offset.x && x.scissor.offset.y==y.scissor.offset.y &&
        x.scissor.extent.width==y.scissor.extent.width && x.scissor.extent.height==y.scissor.extent.height &&
        a.uniformBuffers==b.uniformBuffers;
}

// Preserve primitive order: adjacent draws need common state and equivalent
// vertex addressing. No sorting across alpha/stencil/decal work.
inline void GroupVulkanDraws(const std::vector<VulkanPreparedDraw>& draws,
                            std::vector<VulkanDrawGroup>& groups,unsigned limit,
                            bool objectIndirect=false,unsigned objectBankBytes=4096) {
    groups.clear();
    for(unsigned i=0;i<draws.size();) {
        const auto& first=draws[i];
        unsigned count=1;
        if(first.objectShader && (!first.objectZeroCopy ||
           (first.objectBytes>=16 && first.objectBytes<=2048 && !(first.objectBytes%16) &&
            objectBankBytes>=4096 && objectBankBytes<=65536 && !(objectBankBytes%16)))) {
            const unsigned capacity=first.objectZeroCopy?objectBankBytes/first.objectBytes:64;
            const bool differentParameters=objectIndirect && first.objectZeroCopy && first.instanceInvariant;
            bool instanced=true;
            bool geometryRebased=false;
            while(count<limit && count<capacity && i+count<draws.size() &&
                  SameVulkanObjectState(first,draws[i+count],differentParameters) &&
                  (!differentParameters || draws[i+count].instanceInvariant) &&
                  (!first.objectZeroCopy || static_cast<std::uint64_t>(draws[i+count].state.dynamicOffsets[0])==
                      static_cast<std::uint64_t>(first.state.dynamicOffsets[0])+count*first.objectBytes)) {
                const bool rebased=!first.state.streams.SameOffsets(draws[i+count].state.streams);
                geometryRebased|=rebased;
                instanced=instanced && !rebased && SameVulkanDrawParameters(first,draws[i+count]);
                ++count;
            }
            if(count>1) {
                VulkanDrawGroup group{i,count,instanced};group.objects=true;
                group.geometryRebased=geometryRebased;
                groups.push_back(group);i+=count;continue;
            }
        }
        while(count<limit && i+count<draws.size() && first.indexed==draws[i+count].indexed &&
              first.state==draws[i+count].state)++count;
        bool instanced=first.instanceInvariant && !first.objectShader;
        for(unsigned j=1;instanced && j<count;++j)
            instanced=draws[i+j].instanceInvariant && !draws[i+j].objectShader && SameVulkanDrawParameters(first,draws[i+j]);
        groups.push_back({i,count,instanced});i+=count;
    }
}

struct VulkanDrawRecordCounts {
    std::uint64_t calls=0,indirect=0,instances=0;
    std::uint64_t offsetRebasedIndirectCalls=0,offsetRebasedIndirectDraws=0;
    std::uint64_t objectIndirectCalls=0,objectIndirectDraws=0;
};

template<class Functions>
VulkanDrawRecordCounts RecordVulkanDrawGroups(Functions& vk,VkCommandBuffer command,VkPipelineLayout layout,
        const std::vector<VulkanPreparedDraw>& draws,const std::vector<VulkanDrawGroup>& groups,
        unsigned first,unsigned last) {
    VulkanDrawRecordCounts counts;
    const VulkanDrawState* bound=nullptr;
    VkDescriptorSet boundUniformDescriptor=VK_NULL_HANDLE;
    std::uint32_t boundUniformOffset=0;
    for(unsigned i=first;i<last;++i) {
        const auto& group=groups[i];const auto& draw=draws[group.first];const auto& state=draw.state;
        const auto uniformDescriptor=group.objects?group.objectDescriptor:state.descriptors[0];
        const auto uniformOffset=group.objects?group.objectOffset:state.dynamicOffsets[0];
        if(!bound || bound->pipeline!=state.pipeline)vk.CmdBindPipeline(command,VK_PIPELINE_BIND_POINT_GRAPHICS,state.pipeline);
        const bool bindImages=!bound || bound->descriptors[1]!=state.descriptors[1];
        if(!bound || boundUniformDescriptor!=uniformDescriptor || boundUniformOffset!=uniformOffset ||
           bound->dynamicOffsets[1]!=state.dynamicOffsets[1] || bound->dynamicOffsets[2]!=state.dynamicOffsets[2]) {
            std::array<std::uint32_t,3> objectOffsets;
            const auto* offsets=state.dynamicOffsets.data();
            if(group.objects) {
                objectOffsets={uniformOffset,state.dynamicOffsets[1],state.dynamicOffsets[2]};
                offsets=objectOffsets.data();
            }
            const VkDescriptorSet descriptors[]{uniformDescriptor,state.descriptors[1]};
            vk.CmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,bindImages?2u:1u,descriptors,state.dynamicOffsets.size(),offsets);
        } else if(bindImages)
            vk.CmdBindDescriptorSets(command,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,1,1,&state.descriptors[1],0,nullptr);
        for(auto mask=state.vertexMask;mask;mask&=mask-1) {
            const auto stream=std::countr_zero(mask);
            if(!bound || !(bound->vertexMask&(1u<<stream)) || bound->streams.Buffer(stream)!=state.streams.Buffer(stream) ||
               bound->streams.Offset(stream)!=state.streams.Offset(stream))
                vk.CmdBindVertexBuffers(command,stream,1,&state.streams.Buffer(stream),&state.streams.Offset(stream));
        }
        if(draw.indexed && (!bound || bound->index!=state.index || bound->indexOffset!=state.indexOffset || bound->indexType!=state.indexType))
            vk.CmdBindIndexBuffer(command,state.index,state.indexOffset,state.indexType);
        if(!bound || std::memcmp(&bound->viewport,&state.viewport,sizeof(state.viewport)))vk.CmdSetViewport(command,0,1,&state.viewport);
        if(!bound || bound->scissor.offset.x!=state.scissor.offset.x || bound->scissor.offset.y!=state.scissor.offset.y ||
           bound->scissor.extent.width!=state.scissor.extent.width || bound->scissor.extent.height!=state.scissor.extent.height)
            vk.CmdSetScissor(command,0,1,&state.scissor);
        if(group.count>1 && group.instanced) {
            if(draw.indexed)vk.CmdDrawIndexed(command,draw.count,group.count,draw.first,draw.base,0);
            else vk.CmdDraw(command,draw.count,group.count,draw.first,0);
            ++counts.calls;counts.instances+=group.count;
        } else if(group.indirect) {
            if(draw.indexed)vk.CmdDrawIndexedIndirect(command,group.indirect,group.indirectOffset,group.count,sizeof(VkDrawIndexedIndirectCommand));
            else vk.CmdDrawIndirect(command,group.indirect,group.indirectOffset,group.count,sizeof(VkDrawIndirectCommand));
            ++counts.calls;counts.indirect+=group.count;
            if(group.geometryRebased){++counts.offsetRebasedIndirectCalls;counts.offsetRebasedIndirectDraws+=group.count;}
            if(group.objects){++counts.objectIndirectCalls;counts.objectIndirectDraws+=group.count;}
        } else for(unsigned j=0;j<group.count;++j) {
            const auto& item=draws[group.first+j];
            // An object group binds its first slice; each draw must select its
            // own slot even if the caller uses the direct recording fallback.
            const auto instance=group.objects?j:0;
            if(group.geometryRebased)for(auto mask=item.state.vertexMask;mask;mask&=mask-1) {
                const auto stream=std::countr_zero(mask);
                vk.CmdBindVertexBuffers(command,stream,1,&item.state.streams.Buffer(stream),&item.state.streams.Offset(stream));
            }
            if(item.indexed)vk.CmdDrawIndexed(command,item.count,1,item.first,item.base,instance);
            else vk.CmdDraw(command,item.count,1,item.first,instance);
            ++counts.calls;
        }
        bound=group.geometryRebased && !group.indirect?nullptr:&state;
        boundUniformDescriptor=uniformDescriptor;boundUniformOffset=uniformOffset;
    }
    return counts;
}

} // namespace nfs::platform::render::gpu::detail
