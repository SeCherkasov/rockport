#version 460 core
layout(binding=22) uniform sampler2D inputImage;
layout(location=0) out float result;
void main(){
    int lane=int(gl_FragCoord.x);
    precise float sum=0.0;
    for(int k=0;k<512;++k){
        int index=lane+8*k;
        float encoded=texelFetch(inputImage,ivec2(index%64,index/64),0).b;
        float byteValue=roundEven(encoded*255.0);
        precise float contribution=byteValue*uintBitsToFloat(0x3b808081u);
        sum=sum+contribution;
    }
    result=sum;
}
