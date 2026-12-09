#pragma once
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/text/milestone_description.h"
#include "game/frontend/career/milestone_icons.h"
#include "game/memory/formatting/game_format.h"
#include <algorithm>
#include <bit>
#include <cstdio>

namespace nfs::frontend::native {
inline void PublishNativePursuitChallengeHud(NativePackage& package,const NativeTextResources& text,
        unsigned name,unsigned ordinal,float value,float target,float remaining,bool reached){
    const auto hash=[](std::string_view s){return NativePackageRegistry::NameHash(s);};
    const auto show=[&](unsigned key,bool visible,unsigned script=0){
        if(auto* object=package.FindHash(key)){
            object->flags=(object->flags&~1u)|(visible?0u:1u)|0x02400000u;
            if(script&&object->currentScriptHash!=script)object->SelectScript(script);
            if(visible)for(auto parent=object->parent;parent<package.Objects().size();parent=package.Objects()[parent].parent)
                package.Objects()[parent].flags=(package.Objects()[parent].flags&~1u)|0x02400000u;
        }
    };
    const auto label=[&](unsigned key,std::string_view bytes){
        std::string source(bytes);std::vector<unsigned short> wide(source.size()+1);text.Widen(source.c_str(),wide);
        if(auto* object=package.FindHash(key)){
            object->text.assign(wide.begin(),std::find(wide.begin(),wide.end(),0));
            object->textHash=0;object->flags|=0x00400002u;
        }
    };
    // PlayerHudUpdate6F1A22 installs one real challenge milestone. Keep the
    // ordinary four-slot artwork and the shared numeric/text algorithm.
    show(hash("MILESTONE_INFO_GROUP"),true,0x5079c8f8u);
    show(hash("MILESTONE_ICON_GROUP"),true,0x5079c8f8u);
    label(0x894662c5u,reached?"1":"0");show(0x894662c5u,true);
    for(unsigned i=1;i<=4;++i){
        const auto key=hash("MILSTONE_ICON_"+std::to_string(i));show(key,i==1,0x001ca7c0u);
        if(i==1)if(auto* object=package.FindHash(key)){
            object->resourceHash=MilestoneIconHash(name,1);if(object->slots.size()>=4)object->slots[3]=reached?63:255;
        }
    }
    char caption[64];std::snprintf(caption,sizeof caption,"CHALLENGE_SERIES_DESC_%02u_HEADER",ordinal);
    if(auto* group=package.FindHash(0x5c697702u)){
        const auto publish=[&](auto&& self,NativeObject& object)->void{
            if(object.kind==2){object.textHash=hash(caption);object.text.clear();object.flags&=~2u;}
            for(auto child:object.children)self(self,package.Objects()[child]);
        };publish(publish,*group);
    }
    show(0x5c697702u,!reached,0x001ca7c0u);show(0xf4405ec0u,!reached,0x001ca7c0u);
    struct Wording final:MilestoneWording{
        float remaining;
        explicit Wording(float value):remaining(value){}
        bool Headroom(math::Calculation& value)override{value=remaining;return true;}
        void Numbers(char* out,double value,double target,bool open)override{
            const memory::GameFormatArgument args[]{memory::GameFormatArgument::Number(open?value:target),memory::GameFormatArgument::Number(target)};
            memory::GameFormatArguments values(args);memory::GameFormatSink sink{out,31,0,{},0};
            memory::FormatGameText(sink,open?"%$0.0f/%$0.0f":"%$0.0f",values,
                memory::GameFormattingEnvironment([](const void* p){return p!=nullptr;}));
        }
        void Words(char* out,const char* value,const char* target,bool open)override{
            std::snprintf(out,32,open?"%s/%s":"%s",open?value:target,target);
        }
    } wording(remaining);
    char description[32]{};DescribeMilestone(wording,description,name,std::bit_cast<unsigned>(value),std::bit_cast<unsigned>(target),1);
    label(0xc3e48fbfu,description);show(0xc3e48fbfu,!reached);
}
}
