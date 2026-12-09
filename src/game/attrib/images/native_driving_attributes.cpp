#include "game/attrib/images/native_driving_attributes.h"
#include "core/hash.h"
#include "game/file/archives/shared_immutable_resource.h"
#include <cstring>
#include <bit>
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::attrib {
namespace {
// ScaleInteger 676210 and InterpolateInteger 676320 retain signed DWORDs
// through the x87 products and convert the result directly with _ftol.
int UpgradeInteger(int low,int high,float amount,bool scale) {
    return math::WithPrecision([&]<class Real>() {
        if(scale)return math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(low,amount));
        const auto complement=math::RoundCalculation<Real>(math::Calculation(1)-amount);
        const auto left=math::IntegerCalculationProduct<Real>(low,complement);
        const auto right=math::IntegerFloatProduct<Real>(high,amount);
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(left+right));
    });
}
constexpr const char* names[]{"pvehicle","chopperspecs","damagespecs","tires","chassis","brakes","engine","transmission","induction","nos","rigidbodyspecs"};
const NativeAttributeImage::Class* Class(const NativeAttributeImage& image,unsigned key) {
    for(const auto& item:image.classes) if(item.key==key) return &item;
    return nullptr;
}
std::span<const std::uint8_t> Slice(const NativeAttributeImage& image,std::size_t offset,std::size_t size) {
    return image.Range(offset,size)?std::span<const std::uint8_t>(image.bytes).subspan(offset,size):std::span<const std::uint8_t>{};
}
std::span<const std::uint8_t> ArrayElement(const NativeAttributeImage& image,std::size_t at,unsigned index) {
    if(!image.Range(at,8)) return {};
    const auto first=image.Word(at),second=image.Word(at+4);
    const unsigned count=first>>16,capacity=first&65535,stride=second&65535;
    if(index>=count || count>capacity || !stride) return {};
    const std::size_t data=at+8+((second&0x80000000u)?8:0);
    if(!image.Range(data,std::size_t(count)*stride)) return {};
    return Slice(image,data+std::size_t(index)*stride,stride);
}
}
std::span<const std::uint8_t> NativeDrivingAttributes::RawValue(unsigned owner,unsigned collection,unsigned key,unsigned index) const {
    const auto* current=Image().Find(owner,collection);
    for(std::size_t depth=0;current && depth<=Image().collections.size();++depth) {
        const auto count=Image().Word(current->header+20),keys=Image().Word(current->header+24);
        const auto start=current->header+32+std::size_t(keys)*4;
        if(!Image().Range(start,std::size_t(count)*12)) return {};
        for(unsigned i=0;i<count;++i) {
            const auto row=start+std::size_t(i)*12;
            if(Image().Word(row)!=key) continue;
            const auto flags=(Image().Word(row+8)>>16)&255;
            const auto at=(flags&0x20)?row+4:(flags&0x10)?current->base+Image().Word(row+4):Image().Pointer(row+4);
            if(flags&2) return ArrayElement(Image(),at,index);
            if(index) return {};
            // Fixed reference records are 12 bytes. Other dynamic entries get
            // their type size from the class schema rather than guessed data.
            const auto* description=Class(Image(),owner);
            if(!description) return {};
            const auto fields=Image().Word(description->header+8)&65535;
            for(unsigned n=0;n<fields;++n) {
                auto field=description->fields+std::size_t(n)*16;
                if(Image().Word(field)==key) return Slice(Image(),at,Image().Word(field+8)>>16);
            }
            return {};
        }
        current=current->parent?Image().Find(owner,current->parent):nullptr;
    }
    current=Image().Find(owner,collection);
    const auto* description=Class(Image(),owner);
    if(!current || !description) return {};
    const auto count=Image().Word(description->header+8)&65535;
    if(!Image().Range(description->fields,std::size_t(count)*16)) return {};
    for(unsigned n=0;n<count;++n) {
        const auto field=description->fields+std::size_t(n)*16;
        if(Image().Word(field)!=key) continue;
        const auto flags=Image().Word(field+12)>>16;
        if(!(flags&2)) return {};
        const auto at=current->base+(Image().Word(field+8)&65535);
        if(flags&1) return ArrayElement(Image(),at,index);
        return index?std::span<const std::uint8_t>{}:Slice(Image(),at,Image().Word(field+8)>>16);
    }
    return {};
}
std::span<const std::uint8_t> NativeDrivingAttributes::Value(unsigned owner,unsigned collection,unsigned key,unsigned index) const {
    for(const auto& record:records_) if(record.owner==owner && record.key==collection) {
        if(owner==records_[0].owner && collection==records_[0].key && index==0) {
            constexpr unsigned levelKeys[]{0x34e73f83,0x552c3d22,0x7845f9bc,0x170d5554,0xb12ccb69,0x7f440672,0x8f37beae};
            for(unsigned n=0;n<7;++n)if(key==levelKeys[n])return {reinterpret_cast<const std::uint8_t*>(&levels_[n]),4};
            if(key==0xcdc136e8u)return {reinterpret_cast<const std::uint8_t*>(&mask_),4};
        }
        const auto found=upgradedValues_.find((std::uint64_t(owner)<<32)|key);
        if(found!=upgradedValues_.end())return index<found->second.size()?std::span<const std::uint8_t>(found->second[index]):std::span<const std::uint8_t>{};
        break;
    }
    return RawValue(owner,collection,key,index);
}
const NativeDrivingRecord& NativeDrivingAttributes::Record(ReferenceKey key) const {
    static const NativeDrivingRecord empty;
    const auto index=static_cast<unsigned>(key);
    return index<records_.size()?records_[index]:empty;
}
std::array<unsigned,7> NativeDrivingAttributes::MaximumUpgradeLevels() const {
    constexpr unsigned keys[]{0x75b0f76b,0x4e168120,0xf62a062d,0x860e4531,0x7708db25,0x7202e66e,0x9dc66e81};
    std::array<unsigned,7> result{};
    const auto& vehicle=stockRecords_[0];
    for(unsigned i=0;i<7;++i){auto value=RawValue(vehicle.owner,vehicle.key,keys[i],0);if(value.size()>=4)std::memcpy(&result[i],value.data(),4);if(static_cast<int>(result[i])<0)result[i]=0;}
    return result;
}
bool NativeDrivingAttributes::ApplyUpgradeLevels(std::span<const unsigned> levels,std::string& error) {
    return ApplyUpgradeLevels(levels,error,{});
}
bool NativeDrivingAttributes::ApplyUpgradeLevels(std::span<const unsigned> levels,std::string& error,
        std::span<const float> startupShares) {
    if(!startupShares.empty() && (startupShares.size()!=7 ||
       std::any_of(startupShares.begin(),startupShares.end(),[](float share){return !(share>=0 && share<=1);}))){
        error="invalid vehicle startup upgrade shares";return false;
    }
    // Host-owned counterpart of Apply67F800 / SetLevel678AD0. Serialized
    // collection references stay in the image; native consumers bind copies
    // only after the complete numeric transaction has succeeded.
    if(levels.empty()) return true;
    if(levels.size()!=7 && levels.size()!=8){error="native driving upgrades require seven levels and optional mask";return false;}
    struct Slot {ReferenceKey record;unsigned refs,factors;};
    constexpr Slot slots[]{
        {ReferenceKey::Tires,0xbd38d1ca,0xc5860f58},{ReferenceKey::Brakes,0x36350867,0x56c63b6f},
        {ReferenceKey::Chassis,0xafa210f0,0xb6495c9e},{ReferenceKey::Transmission,0x07a7a3e5,0x25ae629a},
        {ReferenceKey::Engine,0xf1f5fbc7,0x9206efd2},{ReferenceKey::Induction,0xc92a0142,0x7546359e},
        {ReferenceKey::Nitrous,0xb1669f64,0x452d2634}};
    const auto caps=MaximumUpgradeLevels();
    const unsigned mask=levels.size()==8?levels[7]:0;
    if(mask&~127u){error="invalid native driving Junkman mask";return false;}
    for(unsigned n=0;n<7;++n)if(levels[n]>caps[n]){error="native driving upgrade exceeds authored ceiling for slot "+std::to_string(n);return false;}
    auto next=stockRecords_;
    decltype(upgradedValues_) values;
    const auto& vehicle=stockRecords_[0];
    const auto ref=[&](unsigned attribute,unsigned index,unsigned& owner,unsigned& key) {
        const auto source=RawValue(vehicle.owner,vehicle.key,attribute,index);
        if(source.size()<8)return false;
        std::memcpy(&owner,source.data(),4);std::memcpy(&key,source.data()+4,4);
        return owner && key && Image().Find(owner,key);
    };
    const auto list=[&](unsigned owner,unsigned key,unsigned attribute) {
        Values result;
        for(unsigned n=0;;++n){auto item=RawValue(owner,key,attribute,n);if(item.empty())break;result.emplace_back(item.begin(),item.end());}
        return result;
    };
    const auto copyBase=[&](NativeDrivingRecord& target,unsigned owner,unsigned key) {
        const auto* collection=Image().Find(owner,key);const auto* description=Class(Image(),owner);
        if(!collection||!description)return false;
        const unsigned size=Image().Word(description->header+16)&65535;
        if(!Image().Range(collection->base,size))return false;
        target={owner,key,{}};target.bytes.assign(Image().bytes.begin()+collection->base,Image().bytes.begin()+collection->base+size);return true;
    };
    const auto store=[&](NativeDrivingRecord& target,std::size_t field,const Values& data) {
        const auto flags=Image().Word(field+12)>>16;
        if(!(flags&2))return true; // Dynamic numeric values live in the owned override table.
        std::size_t offset=Image().Word(field+8)&65535;
        const auto stride=Image().Word(field+8)>>16;
        if(flags&1) {
            if(offset+8>target.bytes.size())return false;
            unsigned header[2];std::memcpy(header,target.bytes.data()+offset,8);
            if(data.size()>(header[0]&65535))return false;
            header[0]=(header[0]&65535)|(unsigned(data.size())<<16);std::memcpy(target.bytes.data()+offset,header,4);
            offset+=8+((header[1]&0x80000000u)?8:0);
        }
        if(stride && data.size()>(target.bytes.size()-std::min(offset,target.bytes.size()))/stride)return false;
        for(unsigned n=0;n<data.size();++n){if(data[n].size()!=stride||offset+stride>target.bytes.size())return false;std::memcpy(target.bytes.data()+offset,data[n].data(),stride);offset+=stride;}
        return true;
    };
    const auto arithmetic=[&](Values& into,const Values& low,const Values& high,unsigned type,float amount,bool scale) {
        const bool integer=type==0x5763da41u;
        const unsigned width=type==0x4cb36381u?8:4;
        if(!integer && type!=0x3c16ec5eu && type!=0x4cb36381u)return false;
        const unsigned count=scale?low.size():std::max(low.size(),high.size());
        into.assign(count,std::vector<std::uint8_t>(width));
        for(unsigned n=0;n<count;++n) for(unsigned component=0;component<width;component+=4) {
            unsigned a=0,b=0;
            if(n<low.size()&&component+4<=low[n].size())std::memcpy(&a,low[n].data()+component,4);
            if(n<high.size()&&component+4<=high[n].size())std::memcpy(&b,high[n].data()+component,4);
            unsigned word;
            if(integer){
                word=std::bit_cast<unsigned>(UpgradeInteger(std::bit_cast<int>(a),std::bit_cast<int>(b),amount,scale));
            }else{
                const float left=std::bit_cast<float>(a),right=std::bit_cast<float>(b);
                const float blended=math::WithPrecision([&]<class Real>() {
                    return float(scale?Real(left)*amount:(Real(1)-amount)*left+Real(right)*amount);
                });
                word=std::bit_cast<unsigned>(blended);
            }
            std::memcpy(into[n].data()+component,&word,4);
        }
        return true;
    };
    for(unsigned slot=0;slot<7;++slot) {
        auto& target=next[static_cast<unsigned>(slots[slot].record)];
        if(levels[slot]) {
            unsigned lowOwner=0,lowKey=0,highOwner=0,highKey=0,dummyOwner=0,dummyKey=0;
            const bool three=ref(slots[slot].refs,2,dummyOwner,dummyKey) &&
                             !ref(slots[slot].refs,3,dummyOwner,dummyKey);
            if(!ref(slots[slot].refs,three?1:0,lowOwner,lowKey)||!ref(slots[slot].refs,three?2:1,highOwner,highKey)||lowOwner!=highOwner) {
                error="missing native driving upgrade endpoints for slot "+std::to_string(slot);return false;
            }
            const float share=!startupShares.empty() && startupShares[slot]>0 ? startupShares[slot] :
                float(levels[slot])/float(caps[slot]);
            if(!copyBase(target,share>=1?highOwner:lowOwner,share>=1?highKey:lowKey)){error="invalid native driving upgrade base";return false;}
            if(share<1) {
                const auto* description=Class(Image(),highOwner);const unsigned count=Image().Word(description->header+8)&65535;
                if(!Image().Range(description->fields,std::size_t(count)*16)){error="truncated driving upgrade schema";return false;}
                for(unsigned n=0;n<count;++n) {
                    const auto field=description->fields+std::size_t(n)*16;const unsigned key=Image().Word(field);
                    const auto high=list(highOwner,highKey,key);if(high.empty())continue;
                    const auto low=list(lowOwner,lowKey,key);if(low.empty())continue;Values blended;
                    if(!arithmetic(blended,low,high,Image().Word(field+4),share,false)||!store(target,field,blended)){error="unsupported native driving upgrade field "+std::to_string(key);return false;}
                    values[(std::uint64_t(target.owner)<<32)|key]=std::move(blended);
                }
            }
        }
        if(mask&(1u<<slot)) {
            // HasPart677FE0 also checks the active induction/NOS record.
            // Read the staged upgrade so an installed performance package is
            // tested exactly as it will be published to the driving owners.
            const auto positive=[&](unsigned offset) {
                float value=0;
                if(offset+4<=target.bytes.size())std::memcpy(&value,target.bytes.data()+offset,4);
                return value>0.0f;
            };
            if((slot==5 && !positive(0x18) && !positive(0)) ||
               (slot==6 && (!positive(4) || !positive(0x10)))) {
                error="unavailable driving Junkman slot "+std::to_string(slot);return false;
            }
            unsigned junkmanOwner=0,junkmanKey=0;
            if(!ref(0x171737e9u,0,junkmanOwner,junkmanKey)){error="missing driving Junkman reference";return false;}
            const auto factors=list(junkmanOwner,junkmanKey,slots[slot].factors);
            if(factors.empty()){error="unavailable driving Junkman slot "+std::to_string(slot);return false;}
            const auto* description=Class(Image(),target.owner);if(!description){error="missing driving Junkman schema";return false;}
            for(const auto& factor:factors) {
                if(factor.size()<12){error="truncated driving Junkman factor";return false;}
                unsigned key;float amount;std::memcpy(&key,factor.data()+4,4);std::memcpy(&amount,factor.data()+8,4);
                const auto id=(std::uint64_t(target.owner)<<32)|key;
                const auto found=values.find(id);const auto current=found==values.end()?list(target.owner,target.key,key):found->second;
                if(current.empty())continue;
                const unsigned count=Image().Word(description->header+8)&65535;
                for(unsigned n=0;n<count;++n) {
                    const auto field=description->fields+std::size_t(n)*16;if(Image().Word(field)!=key)continue;
                    Values scaled;if(!arithmetic(scaled,current,{},Image().Word(field+4),amount,true)||!store(target,field,scaled)){error="unsupported driving Junkman field";return false;}
                    values[id]=std::move(scaled);break;
                }
            }
        }
    }
    records_=std::move(next);upgradedValues_=std::move(values);std::copy_n(levels.begin(),7,levels_.begin());mask_=mask;error.clear();return true;
}
bool NativeDrivingAttributes::Load(const std::filesystem::path& root,unsigned key,std::string& error) {
    root_=root;
    auto image=file::ShareImmutableResource<NativeAttributeImage>(root/"GLOBAL/attributes.bin",
        [&](auto& value,std::string& why){return value.Load(root/"GLOBAL/attributes.bin","db",why);},error);
    if(!image)return false;
    image_=std::move(image);
    return SelectVehicle(key,error);
}
bool NativeDrivingAttributes::SelectVehicle(unsigned key,std::string& error) {
    records_={};stockRecords_={};levels_={};mask_=0;upgradedValues_.clear();
    const auto pvehicle=::nfs::HashString("pvehicle");
    if(!Image().Find(pvehicle,key)) {error="missing native driving pvehicle collection";return false;}
    for(unsigned i=0;i<records_.size();++i) {
        auto& output=records_[i];
        if(i==0) {output.owner=pvehicle;output.key=key;}
        else {
            const auto value=RawValue(pvehicle,key,::nfs::HashString(names[i]),0);
            if(value.size()<8) continue;
            std::memcpy(&output.owner,value.data(),4);std::memcpy(&output.key,value.data()+4,4);
        }
        const auto* source=Image().Find(output.owner,output.key);
        const auto* description=Class(Image(),output.owner);
        if(!source || !description) {output={};continue;}
        const auto size=Image().Word(description->header+16)&65535;
        if(!Image().Range(source->base,size)) {error="truncated native driving attribute base";return false;}
        output.bytes.assign(Image().bytes.begin()+source->base,Image().bytes.begin()+source->base+size);
    }
    for(auto required:{ReferenceKey::Engine,ReferenceKey::Transmission,ReferenceKey::Tires,ReferenceKey::Chassis,ReferenceKey::Brakes,ReferenceKey::RigidBody})
        if(Record(required).bytes.empty()) {error=std::string("missing native driving reference: ")+names[static_cast<unsigned>(required)];return false;}
    stockRecords_=records_;
    constexpr unsigned levelKeys[]{0x34e73f83,0x552c3d22,0x7845f9bc,0x170d5554,0xb12ccb69,0x7f440672,0x8f37beae};
    for(unsigned slot=0;slot<7;++slot){auto value=RawValue(pvehicle,key,levelKeys[slot],0);if(value.size()>=4)std::memcpy(&levels_[slot],value.data(),4);}
    const auto value=RawValue(pvehicle,key,0xcdc136e8u,0);if(value.size()>=4)std::memcpy(&mask_,value.data(),4);
    return true;
}
}
