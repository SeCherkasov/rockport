#pragma once

#include "game/attrib/images/native_attribute_image.h"

namespace nfs::attrib {
// Bounded serialized Collection::FindEntry/Array::ElementPointer access.
struct NativeAttributeAccess {
    using Image=NativeAttributeImage;
    using Collection=Image::Collection;
    Image image;
    // A gameplay vault imports its parents from gpcore. Keep one relocatable
    // byte arena so inherited fields and collection keys share a native owner.
    void Append(Image source) {
        const auto shift=image.bytes.size();
        image.bytes.insert(image.bytes.end(),source.bytes.begin(),source.bytes.end());
        for(auto c:source.collections) {
            c.header+=shift;
            if(c.base!=Image::Missing) c.base+=shift;
            image.collections.push_back(c);
        }
        for(auto c:source.classes) {
            c.header+=shift;
            if(c.fields!=Image::Missing) c.fields+=shift;
            image.classes.push_back(c);
        }
        for(const auto& [from,to]:source.pointers)
            image.pointers.emplace(from+shift,to==Image::Missing?to:to+shift);
    }
    std::size_t Value(const Collection& receiver,std::uint32_t key,unsigned index=0,
                      unsigned* length=nullptr) const {
        const Collection* collection=&receiver;
        for(unsigned depth=0;collection && depth<1024;++depth) {
            const auto h=collection->header;
            const auto first=h+32+std::size_t(image.Word(h+24))*4;
            const auto count=image.Word(h+20);
            if(!image.Range(first,std::size_t(count)*12)) return Image::Missing;
            for(unsigned i=0;i<count;++i) {
                const auto p=first+i*12;
                if(image.Word(p)!=key) continue;
                const auto flags=image.bytes[p+10];
                if((flags&0x10) && !(flags&0x20) && collection->base==Image::Missing)
                    return Image::Missing;
                auto value=(flags&0x20)?p+4:(flags&0x10)?
                    collection->base+image.Word(p+4):image.Pointer(p+4);
                if(flags&2) {
                    if(!image.Range(value,8)) return Image::Missing;
                    const auto size=image.Word(value)>>16;
                    if(length) *length=size;
                    if(index>=size) return Image::Missing;
                    const auto stride=image.Word(value+4)&0xffffu;
                    const auto data=value+8+((image.Word(value+4)>>28)&8);
                    value=stride?data+std::size_t(index)*stride:image.Pointer(data+index*4);
                } else {
                    if(length) *length=1;
                    if(index) return Image::Missing;
                }
                return image.Range(value,1)?value:Image::Missing;
            }
            collection=image.Find(collection->owner,collection->parent);
        }
        if(index) return Image::Missing;
        for(const auto& type:image.classes) {
            if(type.key!=receiver.owner) continue;
            const unsigned count=image.Word(type.header+8)&0xffffu;
            if(!image.Range(type.fields,std::size_t(count)*16)) return Image::Missing;
            for(unsigned i=0;i<count;++i) {
                const auto p=type.fields+i*16;
                if(image.Word(p)!=key || (image.bytes[p+14]&0xau)!=2) continue;
                if(receiver.base==Image::Missing) return Image::Missing;
                const auto value=receiver.base+(image.Word(p+8)&0xffffu);
                if(length) *length=1;
                return image.Range(value,1)?value:Image::Missing;
            }
        }
        return Image::Missing;
    }
    std::uint32_t Number(const Collection& c,std::uint32_t key,unsigned index=0) const {
        return image.Word(Value(c,key,index));
    }
    bool Flag(const Collection& c,std::uint32_t key) const {
        const auto p=Value(c,key);
        return image.Range(p,1) && image.bytes[p]!=0;
    }
    std::string Text(const Collection& c,std::uint32_t key) const {
        return image.String(image.Pointer(Value(c,key)));
    }
};
}
