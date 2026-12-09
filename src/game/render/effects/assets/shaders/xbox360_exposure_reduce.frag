#version 460 core
layout(binding=22) uniform sampler2D inputImage;
layout(location=0) out float result;
void main(){
    precise float o0=texelFetch(inputImage,ivec2(4,0),0).r+texelFetch(inputImage,ivec2(0,0),0).r;
    precise float o1=texelFetch(inputImage,ivec2(5,0),0).r+texelFetch(inputImage,ivec2(1,0),0).r;
    precise float o2=texelFetch(inputImage,ivec2(6,0),0).r+texelFetch(inputImage,ivec2(2,0),0).r;
    precise float o3=texelFetch(inputImage,ivec2(7,0),0).r+texelFetch(inputImage,ivec2(3,0),0).r;
    precise float pair0=o2+o0;
    precise float pair1=o3+o1;
    precise float sum=pair0+pair1;
    result=sum*uintBitsToFloat(0x39800000u);
}
