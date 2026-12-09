#version 460 core
layout(binding=22) uniform sampler2D currentImage;
layout(binding=1) uniform Inputs{vec4 state;vec4 options;vec4 control;} u;
layout(binding=23) uniform sampler2D previousImage;
layout(location=0) out vec4 result;
// Correctly rounded binary32 division for nonnegative normal operands and normal result.
// Unsupported domains produce a visible NaN; the production path must retain its CPU fallback.
float divideRte(float numerator,float denominator){
    uint a=floatBitsToUint(numerator),b=floatBitsToUint(denominator);
    uint ea=(a>>23)&255u,eb=(b>>23)&255u;
    if((a&0x80000000u)!=0u || (b&0x80000000u)!=0u || eb==0u || eb==255u)return uintBitsToFloat(0x7fc00001u);
    if(a==0u)return 0.0;
    if(ea==0u || ea==255u)return uintBitsToFloat(0x7fc00002u);
    uint ma=(a&0x7fffffu)|0x800000u,mb=(b&0x7fffffu)|0x800000u;
    int exponent=int(ea)-int(eb)+127;
    if(ma<mb){ma<<=1;--exponent;}
    uint remainder=ma-mb,quotient=0x800000u;
    for(int bit=22;bit>=0;--bit){remainder<<=1;if(remainder>=mb){remainder-=mb;quotient|=1u<<uint(bit);}}
    uint twice=remainder<<1;
    if(twice>mb || (twice==mb && (quotient&1u)!=0u))++quotient;
    if(quotient==0x1000000u){quotient>>=1;++exponent;}
    if(exponent<=0 || exponent>=255)return uintBitsToFloat(0x7fc00003u);
    return uintBitsToFloat((uint(exponent)<<23)|(quotient&0x7fffffu));
}
void main(){
    vec4 old=u.options.z!=0.0?texelFetch(previousImage,ivec2(0),0):vec4(u.state.x,0.0,0.0,u.options.y);
    precise float previous=old.x;
    precise float current=u.options.w!=0.0?texelFetch(currentImage,ivec2(0),0).r:0.0;
    precise float ratio=divideRte(uintBitsToFloat(0x3d08850au),u.state.z);
    precise float divisor=max(ratio,1.0);
    precise float adapted=u.state.w;
    float first=u.options.w!=0.0?old.w:1.0;
    if(u.state.w<=0.0){
        if(first!=0.0){adapted=current;first=0.0;}
        else{
            adapted=uintBitsToFloat(0x3d75c28fu);
            if(previous>=uintBitsToFloat(0x3d75c28fu)){
                precise float difference=current-previous;
                precise float alpha=divideRte((difference<=0.0?uintBitsToFloat(0x3c75c28fu):uintBitsToFloat(0x3ca3d70au)),divisor);
                precise float complement=1.0-alpha;
                precise float oldPart=complement*previous;
                precise float newPart=alpha*current;
                adapted=oldPart+newPart;
            }
        }
    }
    precise float numerator=u.options.x*2.0;
    precise float denominator=adapted+uintBitsToFloat(0x3a83126fu);
    precise float exposure=divideRte(numerator,denominator);
    precise float visual=u.control.z!=0.0?exposure*u.control.x:u.control.y;
    result=vec4(adapted,exposure,visual,first);
}
