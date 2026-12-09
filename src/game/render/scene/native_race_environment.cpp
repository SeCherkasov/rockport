#include "platform/game_directory.h"
#include "game/render/scene/native_race_environment.h"
#include "game/render/resources/texture_archive.h"
#include "game/attrib/render/fog_colour_storage.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/sim/clock_storage.h"
#include "platform/render/materials.h"
#include "platform/render/math.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>

namespace nfs::render {
namespace {
namespace graphics=platform::render;
void Vector(graphics::Material* m,const char* name,const float* v){if(auto* p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetVector(m,p,v);}
void Scalar(graphics::Material* m,const char* name,float v){if(auto* p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetFloat(m,p,v);}
void Integer(graphics::Material* m,const char* name,unsigned v){if(auto* p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetInt(m,p,v);}
unsigned TextureHash(const std::string& text){unsigned hash=0xffffffffu;for(unsigned char c:text)hash=hash*33+c;return hash;}
unsigned Word(const unsigned char* p){return unsigned(p[0])|unsigned(p[1])<<8|unsigned(p[2])<<16|unsigned(p[3])<<24;}
unsigned Crc(std::span<const unsigned char> bytes){unsigned crc=~0u;for(auto b:bytes){crc^=b;for(unsigned i=0;i<8;++i)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}return ~crc;}
}
bool NativeRaceEnvironment::LoadWeather(std::span<const unsigned char> parameters,std::string& error){
    // LoaderParameterMaps 75E910 / ValidateAndBindFields 74B420. The track
    // archive retains only these records from its existing resident-file read.
    weatherLayersReady_=false;
    using Bytes=std::span<const unsigned char>;
    const auto chunks=[&](Bytes bytes,auto&& visit){
        while(!bytes.empty()){
            if(bytes.size()<8||Word(bytes.data()+4)>bytes.size()-8){error="truncated weather parameter chunk";return false;}
            const unsigned id=Word(bytes.data()),size=Word(bytes.data()+4);
            if(!visit(id,bytes.subspan(8,size)))return false;
            bytes=bytes.subspan(8+size);
        }
        return true;
    };
    unsigned found=0;
    if(!chunks(parameters,[&](unsigned recordId,Bytes record){
        if(recordId!=0x8003b601u){error="invalid weather layer record";return false;}
        Bytes shape,planes,cells,byteNodes,wordNodes;
        if(!chunks(record,[&](unsigned tag,Bytes data){
            switch(tag){
            case 0x3b602u:shape=data;break;
            case 0x3b604u:planes=data;break;
            case 0x3b605u:cells=data;break;
            case 0x3b607u:byteNodes=data;break;
            case 0x3b608u:wordNodes=data;break;
            default:break;
            }
            return true;
        }))return false;
        if(shape.size()<4)return true;
        const unsigned key=Word(shape.data());
        // bStringHash("Rain"), bStringHash("Clouds"). The values and
        // spatial trees remain in the external parameter-map records.
        const unsigned index=key==0x001c8929u?0:key==0x573098e9u?1:key==TextureHash("Wind")?2:key==TextureHash("Ambience")?3:4;
        if(index==4||(found&(1u<<index)))return true;
        if(shape.size()<0x24){error="truncated weather layer descriptor";return false;}
        const unsigned nodes=Word(shape.data()+0x14),count=Word(shape.data()+0x18),stride=Word(shape.data()+0x1c);
        const unsigned fields=index==3?1u:2u;
        if(Word(shape.data()+0x20)!=fields||planes.size()!=fields*4||stride<fields*4||count==0||
           std::uint64_t(count)*stride!=cells.size()||
           (!byteNodes.empty()&&std::uint64_t(nodes)*4!=byteNodes.size())||
           (!wordNodes.empty()&&std::uint64_t(nodes)*8!=wordNodes.size())||
           (nodes&&byteNodes.empty()&&wordNodes.empty())){
            error="invalid weather parameter layout";return false;
        }
        const unsigned value=Word(planes.data()),ceiling=index==3?value:Word(planes.data()+4);
        if(value>stride-4||ceiling>stride-4||value%4||ceiling%4){error="invalid weather value planes";return false;}
        for(unsigned i=0;index!=3 && i<count;++i)
            if(!std::isfinite(std::bit_cast<float>(Word(cells.data()+std::size_t(i)*stride+value)))||
               !std::isfinite(std::bit_cast<float>(Word(cells.data()+std::size_t(i)*stride+ceiling)))){
                error="nonfinite weather cell value";return false;
            }
        for(unsigned offset=4;offset<=16;offset+=4)
            if(!std::isfinite(std::bit_cast<float>(Word(shape.data()+offset)))){
                error="nonfinite weather layer bounds";return false;
            }
        const auto validTree=[&](Bytes tree,unsigned width){
            if(tree.empty())return true;
            const auto node=[&](unsigned at){
                const auto* p=tree.data()+std::size_t(at)*width;
                return width==1?unsigned(*p):unsigned(p[0])|(unsigned(p[1])<<8);
            };
            std::vector<unsigned> incoming(nodes,0),ready;
            for(unsigned i=0;i<nodes;++i){
                if(node(i*4)==0){if(node(i*4+1)>=count)return false;}
                else for(unsigned j=0;j<4;++j){
                    const unsigned child=node(i*4+j);
                    if(child>=nodes)return false;
                    ++incoming[child];
                }
            }
            for(unsigned i=0;i<nodes;++i)if(incoming[i]==0)ready.push_back(i);
            for(std::size_t at=0;at<ready.size();++at){
                const unsigned i=ready[at];
                if(node(i*4))for(unsigned j=0;j<4;++j){
                    const unsigned child=node(i*4+j);
                    if(--incoming[child]==0)ready.push_back(child);
                }
            }
            return ready.size()==nodes;
        };
        if(!validTree(byteNodes,1)||!validTree(wordNodes,2)){
            error="invalid weather parameter tree";return false;
        }
        auto& stored=weatherLayers_[index];auto& layer=stored.layer;
        std::memcpy(&layer.xMin,shape.data()+4,16);layer.stride=stride;
        // Keep offset zero as the absent-cell sentinel used by WeatherField.
        // Original layer+14 instead supplies a nonzero cell-storage address.
        stored.cells.assign(4,0);stored.cells.insert(stored.cells.end(),cells.begin(),cells.end());layer.bias=4;
        layer.valuePlane=stored.cells.data()+value;layer.ceilingPlane=stored.cells.data()+ceiling;
        stored.byteNodes.assign(byteNodes.begin(),byteNodes.end());
        stored.wordNodes.resize(wordNodes.size()/2);
        if(!wordNodes.empty())std::memcpy(stored.wordNodes.data(),wordNodes.data(),wordNodes.size());
        layer.byteNodes=stored.byteNodes.empty()?nullptr:stored.byteNodes.data();
        layer.wordNodes=stored.wordNodes.empty()?nullptr:stored.wordNodes.data();
        found|=1u<<index;return true;
    }))return false;
    weatherLayersReady_=(found&3)==3;
    return true;
}
void NativeRaceEnvironment::AdvanceWeather(float seconds){
    // Offline Phase_73C980 reads the shared animation clock at 8F8308.
    world::WeatherField field{};field.offlinePhase=sim::worldClockState.seconds;
    // ScriptCareerRace::SetChanceOfRain6054A0 disables rain below .01.
    // Other chances retain the authored weather-map phase (override zero).
    field.intensityOverride=rainOverride_;
    field.intensityLayer=&weatherLayers_[0].layer;field.terrainLayer=&weatherLayers_[1].layer;
    field.pending=[](void*){return 0u;};
    // StepLevels758100 eases Rain+36A0 from the previous frame's +28C
    // before sampling the parameter maps. Wetness has its own per-frame
    // factor; cloud coverage at +290 is not the road reflection strength.
    math::WithPrecision([&]<class Real>(){
        const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        const float target=rainLevel_==0?0.f:1.f;
        const float held=roadWetness_;
        const auto eased=r(r(r(math::Calculation(target)-held)*.005f)+held);
        roadWetness_=math::StoreCalculation32(eased);
        if(!(target>held)&&eased<.05f)roadWetness_=0;
    });
    // StepLevels758100 retains its previous target until both layers exist.
    float rainTarget=rainLevel_;
    if(weatherLayersReady_){
        const float rain=world::WeatherIntensityAt(field,weatherPosition_[0],weatherPosition_[1]);
        rainTarget=rain;
        weatherTarget_=rain>0?rain:world::WeatherTerrainHeightAt(field,weatherPosition_[0],weatherPosition_[1]);
    }
    const float target=weatherTarget_;
    // StepLevels_758100: rain+290 approaches rain+3698 with a ten-second
    // time constant. This independent cloud level also advances on dry roads.
    math::WithPrecision([&]<class Real>(){
        const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        const auto inverse=r(math::Calculation(1)/seconds);
        const auto rainMoved=r(r(r(math::Calculation(rainTarget)-rainLevel_)/inverse)+rainLevel_);
        rainLevel_=math::StoreCalculation32(rainMoved);
        if(rainTarget==0&&rainMoved<.01f)rainLevel_=0;
        if(rainLevel_>1)rainLevel_=1;
        const auto moved=r(r(r(math::Calculation(target)-weatherBlend_)/r(inverse*10))+weatherBlend_);
        weatherBlend_=math::StoreCalculation32(moved);
        if(target==0&&moved<.01f)weatherBlend_=0;
        if(weatherBlend_>1)weatherBlend_=1;
    });
}
float NativeRaceEnvironment::RainIntensityAt(const float position[3])const {
    if(!weatherLayersReady_)return 0;
    world::WeatherField field{};field.offlinePhase=sim::worldClockState.seconds;
    field.intensityOverride=rainOverride_;
    field.intensityLayer=&weatherLayers_[0].layer;field.terrainLayer=&weatherLayers_[1].layer;
    field.pending=[](void*){return 0u;};
    return world::WeatherIntensityAt(field,position[0],position[1]);
}
unsigned NativeRaceEnvironment::AmbienceBankAt(const float position[3])const {
    // SelectMusicBank4DF6D0 captures field zero of the resident Ambience map.
    const auto& stored=weatherLayers_[3];
    if(stored.cells.empty())return 0;
    const auto offset=world::WeatherCellOffset(stored.layer,position[0],position[1]);
    return offset?Word(stored.layer.valuePlane+offset):0;
}
bool NativeRaceEnvironment::WindDegreesAt(const float position[3],float& degrees)const {
    if(weatherLayers_[2].cells.empty())return false;
    const auto& layer=weatherLayers_[2].layer;
    const unsigned offset=world::WeatherCellOffset(layer,position[0],position[1]);
    float ceiling=0;std::memcpy(&ceiling,layer.ceilingPlane+offset,4);
    degrees=0;
    // DragToward74B760 uses reference 50 for the wind parameter slot.
    if(offset&&50.f<=ceiling)std::memcpy(&degrees,layer.valuePlane+offset,4);
    return true;
}
const float* NativeRaceEnvironment::Block(void* self,const void* collection,unsigned offset){
    auto& owner=*static_cast<NativeRaceEnvironment*>(self);
    if(owner.xbox_)for(const auto& sky:owner.xboxSky_)if(sky.collection==collection)return sky.block.data()+offset/4;
    auto& image=owner.attributes_.image;
    const auto base=static_cast<const attrib::NativeAttributeImage::Collection*>(collection)->base;
    return reinterpret_cast<const float*>(image.bytes.data()+base+offset);
}
const float* NativeRaceEnvironment::Value(void* self,const void* collection,unsigned key,unsigned size){
    auto& owner=*static_cast<NativeRaceEnvironment*>(self);
    if(owner.xbox_)for(const auto& sky:owner.xboxSky_)if(sky.collection==collection)
        for(const auto& field:xbox360_environment::kTimeOfDayFields)if(field.key==key&&size<=field.count*4)return sky.preset.values.data()+field.valueIndex;
    const auto at=owner.attributes_.Value(*static_cast<const attrib::NativeAttributeImage::Collection*>(collection),key);
    // Attrib::DefaultValuePtr supplies the zero numeric block for absent fields.
    static const float zero[4]{};
    return owner.attributes_.image.Range(at,size)?reinterpret_cast<const float*>(owner.attributes_.image.bytes.data()+at):zero;
}
bool NativeRaceEnvironment::LoadXboxSky(std::string& error){
    using namespace xbox360_environment;
    std::ifstream file(platform::BundledAssetPath("profiles/xbox360/environment.bin"),std::ios::binary|std::ios::ate);
    if(!file||file.tellg()!=kEnvironmentPackBytes){error="invalid race Xbox environment resource size";return false;}
    std::vector<unsigned char> bytes(kEnvironmentPackBytes);file.seekg(0);file.read(reinterpret_cast<char*>(bytes.data()),bytes.size());
    const unsigned counts[]{4,5,8,7,102,16,78,16,4,52,40};
    bool valid=bool(file)&&std::memcmp(bytes.data(),"XEP4",4)==0;
    for(unsigned i=0;i<std::size(counts);++i)valid=valid&&Word(bytes.data()+4+i*4)==counts[i];
    if(!valid||Crc(std::span(bytes).first(bytes.size()-4))!=Word(bytes.data()+bytes.size()-4)){error="invalid race Xbox environment header/CRC";return false;}
    const auto* data=bytes.data()+48+5*(8+56*4);
    xboxSky_.clear();
    for(unsigned i=0;i<8;++i){
        XboxSky sky;sky.preset.key=Word(data);sky.preset.fieldMask=Word(data+4);data+=8;
        if(sky.preset.fieldMask!=~0u){error="incomplete race Xbox time-of-day record";return false;}
        for(float& f:sky.preset.values){f=std::bit_cast<float>(Word(data));data+=4;if(!std::isfinite(f)){error="nonfinite race Xbox time-of-day value";return false;}}
        for(const auto* source:sky_.sources){const auto* c=static_cast<const attrib::NativeAttributeImage::Collection*>(source);if(c->key==sky.preset.key){sky.collection=c;break;}}
        if(!sky.collection){error="race Xbox time-of-day record has no sky source";return false;}
        if(std::any_of(xboxSky_.begin(),xboxSky_.end(),[&](const XboxSky& prior){return prior.collection==sky.collection;})){error="duplicate race Xbox time-of-day record";return false;}
        std::memcpy(sky.block.data(),attributes_.image.bytes.data()+sky.collection->base,sizeof sky.block);
        // Match OverrideAtOffset's schema-owned inline fields. In particular,
        // FogSkyColour is external and is served by Value, never a guessed offset.
        for(const auto& field:kTimeOfDayFields){
            if(!attributes_.image.Range(attributes_.Value(*sky.collection,field.key),field.count*4)){error="race Xbox sky lacks an authored schema field";return false;}
            for(const auto& type:attributes_.image.classes)if(type.key==sky.collection->owner){
                const unsigned count=attributes_.image.Word(type.header+8)&65535;
                if(!attributes_.image.Range(type.fields,std::size_t(count)*16)){error="invalid race sky field table";return false;}
                for(unsigned n=0;n<count;++n){const auto p=type.fields+n*16;if(attributes_.image.Word(p)!=field.key)continue;
                    const auto layout=attributes_.image.Word(p+8),offset=layout&65535;
                    if((layout>>16)!=field.count*4){error="race Xbox sky schema field has the wrong size";return false;}
                    if((attributes_.image.bytes[p+14]&0xau)==2&&offset+field.count*4<=sizeof sky.block)
                        std::memcpy(reinterpret_cast<unsigned char*>(sky.block.data())+offset,sky.preset.values.data()+field.valueIndex,field.count*4);
                    break;
                }
            }
        }
        xboxSky_.push_back(std::move(sky));
    }
    data+=7*(8+22*4);
    ambientScales_.clear();
    for(unsigned i=0;i<102;++i){
        xbox360_environment::AmbientScale scale{Word(data),Word(data+4)};data+=8;
        if(!std::isfinite(std::bit_cast<float>(scale.word))){error="nonfinite race Xbox ambient scale";return false;}
        ambientScales_.push_back(scale);
    }
    environmentBloomTextures_.clear();
    for(unsigned i=0;i<16;++i) {
        const unsigned key=Word(data);data+=4;
        if(!key){error="invalid race Xbox environment bloom texture key";return false;}
        environmentBloomTextures_.push_back(key);
    }
    parallaxNormals_.clear();
    for(unsigned i=0;i<78;++i) {
        const unsigned normal=Word(data);data+=4;
        if(!normal){error="invalid race Xbox parallax normal key";return false;}
        parallaxNormals_.push_back(normal);
    }
    std::sort(parallaxNormals_.begin(),parallaxNormals_.end());
    // ASI10038624/10034F30 publishes the four words following grassmap16.
    data+=16*4;
    for(float& value:treeParameters_){
        value=std::bit_cast<float>(Word(data));data+=4;
        if(!std::isfinite(value)){error="invalid native Xbox treeleaves parameter";return false;}
    }
    std::sort(ambientScales_.begin(),ambientScales_.end(),[](const auto& a,const auto& b){return a.solidKey<b.solidKey;});
    return true;
}
bool NativeRaceEnvironment::Load(const std::filesystem::path& root,std::string& error,std::span<const unsigned char> weatherParameters){
    if(!attributes_.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
    std::ifstream file(::nfs::platform::BundledAssetPath("manifests/race-environment.txt"));
    if(!file){error="cannot open race-environment.txt";return false;}
    std::string line;unsigned count=0,textures=0;
    while(std::getline(file,line)){
        std::istringstream row(line);std::string kind;row>>kind;
        if(kind.empty()||kind[0]=='#')continue;
        if(kind=="sky-source"){
            unsigned owner,key;if(count==8||!(row>>std::hex>>owner>>key)){error="invalid race sky source";return false;}
            const auto* source=attributes_.image.Find(owner,key);
            if(!source||!attributes_.image.Range(source->base,0x64)){error="missing race sky collection";return false;}
            sky_.sources[count++]=source;
        }else if(kind=="sky-model"||kind=="environment-model"){
            std::string name;if(!(row>>name)){error="invalid race environment model";return false;}
            const auto key=TextureHash(name);environmentModels_.push_back(key);
            if(kind=="sky-model")skyModel_=key;
        }else if(kind=="sky-texture"){
            unsigned slot;std::string name;if(!(row>>slot>>name)||slot>=3){error="invalid race sky texture";return false;}
            skyTextures_[slot]=TextureHash(name);textures|=1<<slot;
        }else if(kind=="visual-treatment"){unsigned flag;if(!(row>>flag)){error="invalid race visual treatment";return false;}treatment_=flag!=0;}
        else{error="unknown race environment record: "+kind;return false;}
    }
    if(count!=8||textures!=7||!skyModel_){error="incomplete race environment manifest";return false;}
    if(!LoadXboxSky(error)||!LoadWeather(weatherParameters,error))return false;
    // ConstructTuning 770D70 initializes the alpha components before the RGB blends.
    sky_.result[3]=sky_.result[11]=1;Advance(0,0);return true;
}
void NativeRaceEnvironment::SetXboxProfile(bool xbox){if(xbox_!=xbox){xbox_=xbox;Advance(0,0);}}
bool NativeRaceEnvironment::IsEnvironmentModel(unsigned key)const{
    return std::find(environmentModels_.begin(),environmentModels_.end(),key)!=environmentModels_.end();
}
unsigned NativeRaceEnvironment::EnvironmentColourMask(bool dynamicEnvironment,unsigned key)const{
    // ASI100316A5..100316C6: ordinary cube draws preserve destination
    // alpha, while the sixteen authored bloom textures may write it.
    if(!xbox_||!dynamicEnvironment)return 15u;
    return std::find(environmentBloomTextures_.begin(),environmentBloomTextures_.end(),key)
        !=environmentBloomTextures_.end()?15u:7u;
}
void NativeRaceEnvironment::Advance(float frameSeconds,float worldSeconds,bool weatherActive){
    // Sky shader 6C60F0 advances UVs once per world frame (rate = 1).
    scroll_=float(double(scroll_)+double(worldSeconds)*.5f*.04f);
    const auto sun=AdvanceNativeSkyPhase(frameSeconds,.05f,phase_,travel_);
    // The driving renderer consumes simulation Y-up axes.
    sunPosition_={-sun.position[1],sun.position[2],sun.position[0],1};
    direction_={-sun.direction[1],sun.direction[2],sun.direction[0],0};
    sky_.held=sun.direction[2];
    attrib::EnvironmentAttributes services{this,Block,Value};
    const volatile float noOverride=-1;
    // RenderMainView (6DE300) publishes the player rain owner's +290 level.
    attrib::PublishBlendedSkyState(sky_,weatherBlend_,noOverride,treatment_,services);
    attrib::FogOverride overrides{};
    std::copy_n(sky_.result+20,4,overrides.low);std::copy_n(sky_.result+24,4,overrides.high);
    overrides.lowScale=sky_.result[28];overrides.highScale=sky_.result[29];
    overrides.phase=sky_.result[31];overrides.byValue=std::bit_cast<unsigned>(sky_.result[32]);
    overrides.phaseTail=std::bit_cast<unsigned>(sky_.result[30]);
    float fixed[4];attrib::CopyFogSunColour(fixed);
    const attrib::FogConstantServices fogServices{services,
        [](void* self,unsigned key)->void*{auto& image=static_cast<NativeRaceEnvironment*>(self)->attributes_.image;for(const auto& c:image.collections)if(c.key==key)return const_cast<attrib::NativeAttributeImage::Collection*>(&c);return nullptr;},
        [](void*,void*){},
        [](void* self,unsigned id,const float* value){
            if(id==0xeac)std::copy_n(value,4,static_cast<NativeRaceEnvironment*>(self)->fogSunColour_.begin());
        },
        [](void* self,unsigned id,unsigned word){
            if(id==0x704)static_cast<NativeRaceEnvironment*>(self)->fogValueWord_=word;
        }};
    // 6D6CF0 minimum/maximum are the original 901938/90193C tuning words.
    attrib::PublishFogConstants(fog_,&overrides,.0001f,.01f,fixed,fogServices);
    copy::data_008FAE20.field_00=fog_.high[3];
    // RenderMainView publishes the held sky before StepLevels_758100 updates
    // the weather owner for the next frame.
    // StepLevels758100 belongs to the active view, including the startup
    // NIS and the stationary grid. Waiting for vehicle simulation/GO leaves
    // the weather colours at their dry reset throughout those rendered frames.
    if(weatherActive&&frameSeconds>0)AdvanceWeather(frameSeconds);
}
void NativeRaceEnvironment::PublishLighting(graphics::Material* material,const float inverseWorld[16],unsigned solidKey,unsigned diffuseKey)const{
    float colour[4];
    // 6D71F0 publishes sky+30 as ambient, sky+20 as diffuse and sky+40
    // as specular; BlendSkyStates stores those at result[4], [0] and [8].
    float ambientScale=1;
    if(xbox_){
        const auto scale=std::lower_bound(ambientScales_.begin(),ambientScales_.end(),solidKey,[](const auto& entry,unsigned key){return entry.solidKey<key;});
        if(scale!=ambientScales_.end()&&scale->solidKey==solidKey){
            ambientScale=std::bit_cast<float>(scale->word);
            // AmbientScaleWord's original diffuse exception is applied only
            // after the solid is found in the external XEP4 table.
            if(solidKey==0x0cfa7606u&&diffuseKey!=0x764d5d0cu)ambientScale=.75f;
        }
    }
    // Queued hook6E03E1 -> ASI1003231D replaces the clamped PC ambient with
    // sky+30 times the authored solid scale, retaining sky+3C alpha unchanged.
    for(unsigned i=0;i<3;++i){volatile float scaled=sky_.result[4+i]*ambientScale;colour[i]=xbox_?scaled:std::min(sky_.result[4+i],1.0f);}
    colour[3]=sky_.result[7];Vector(material,"AmbientColour",colour);
    for(unsigned i=0;i<3;++i)colour[i]=std::min(sky_.result[i],1.0f);
    colour[3]=sky_.result[3];Vector(material,"DiffuseColour",colour);
    // PublishEnvironmentColour in 6D71F0 uses Rain+290 for the RGB fade
    // and Rain+36A0 for alpha. The sky's initialized alpha is one even on
    // dry roads; copying it directly enables full worldreflect reflections.
    math::WithPrecision([&]<class Real>(){
        const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        const auto weight=r(math::Calculation(1)-weatherBlend_);
        for(unsigned i=0;i<3;++i)
            colour[i]=xbox_?sky_.result[8+i]:math::StoreCalculation32(r(weight*sky_.result[8+i]));
        colour[3]=xbox_?sky_.result[11]:roadWetness_;
    });
    Vector(material,"SpecularColour",colour);
    Scalar(material,"SpecularPower",11.0f); // 6D71F0, data_008FADC0.
    float local[4];
    graphics::Vec4Transform(local,direction_.data(),inverseWorld);
    math::NormaliseThree(local,local);
    Vector(material,"LocalLightVec",local);
    Vector(material,"Fog_Br_Plus_Bm",fog_.sums);Vector(material,"Fog_One_Over_BrBm",fog_.reciprocals);
    Vector(material,"Fog_Const_1",fog_.scaledLow);Vector(material,"Fog_Const_2",fog_.scaledHigh);Vector(material,"Fog_Const_3",fog_.phase);
    Vector(material,"SunColor",fogSunColour_.data());Integer(material,"DoFog",fog_.enabled);
    if(auto* value=graphics::FindMaterialParameter(material,"FogValue"))
        graphics::MaterialSetFloatWords(material,value,fogValueWord_);
}
void NativeRaceEnvironment::PublishVehicle(graphics::Material* material,const float world[16])const{
    float inverse[16];
    graphics::MatrixInverse(inverse,nullptr,world);
    PublishLighting(material,inverse,0,0);
    // ASI1003BE0D/100315D4 publishes current sky+0xA0, including blends.
    Scalar(material,"Fog_DistanceScale",sky_.result[32]);
    Scalar(material,"Brightness",2);
}
bool NativeRaceEnvironment::UsesParallax(unsigned normalKey)const {
    return std::binary_search(parallaxNormals_.begin(),parallaxNormals_.end(),normalKey);
}
void NativeRaceEnvironment::PublishTree(graphics::Material* material)const {
    Vector(material,"Params",treeParameters_.data());
}
void NativeRaceEnvironment::Publish(graphics::Material* material,const float inverseWorld[16],TextureArchive& textures,bool sky,unsigned solidKey,unsigned diffuseKey,bool consoleMaterial)const{
    PublishLighting(material,inverseWorld,solidKey,diffuseKey);
    if(consoleMaterial) {
        // DrawShadows 10035F6E/10035FBF uses the primary rain owner's
        // independently eased surface reflection and current rain level.
        Scalar(material,"SurfaceReflection",roadWetness_);
        Scalar(material,"RainIntensity",rainLevel_);
        // The same global semantics as the glass/vehicle publication.
        Scalar(material,"Fog_DistanceScale",sky_.result[32]);
        Scalar(material,"Brightness",2);
    }
    if(sky){
        const char* names[]{"SkyTextureMisc1","SkyTextureMisc2","SkyTextureMisc3"};
        for(unsigned i=0;i<3;++i)if(auto* p=graphics::FindMaterialParameter(material,names[i]))graphics::MaterialSetTexture(material,p,textures.Image(skyTextures_[i]));
        // SetSkyDiffuseScale (ASI 1002E790) reads the blended state at +160.
        const float blend=consoleMaterial?(sky_.key>.12f?sky_.key:.12f):(sky_.key==0?.1f:sky_.key);
        const double squared=double(blend)*blend;
        const float clouds[]{std::clamp(float(double(blend)*3.3333333f),0.f,1.f),
            std::min(float(2*squared),.8f),std::min(float(squared),.8f),0};
        Vector(material,"CloudIntensity",clouds);
        Scalar(material,"CloudScroll",scroll_);
    }
}
}
