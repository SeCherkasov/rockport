#version 460 core
layout(location=0) out vec2 uv;
void main(){
#ifdef VULKAN
int index=gl_VertexIndex;
#else
int index=gl_VertexID;
#endif
uv=vec2((index<<1)&2,index&2);
gl_Position=vec4(uv.x*2-1,1-uv.y*2,0,1);
}
