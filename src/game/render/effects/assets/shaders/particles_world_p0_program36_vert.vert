// particles / world / p0
#version 460 core
layout(std140,binding=0) uniform VertexMaterial {
    vec4 material_ShadowTransform[4];
    vec4 material_WorldViewProj[4];
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_colour;
layout(location=2) in vec4 input_texCoord;
layout(location=0) out vec4 texCoord0;
layout(location=1) out vec4 texCoord1;
layout(location=2) out vec4 texCoord2;
layout(location=3) out vec4 texCoord3;
layout(location=4) out vec4 texCoord4;
layout(location=5) out vec4 texCoord5;
layout(location=6) out vec4 texCoord6;
layout(location=7) out vec4 texCoord7;
layout(location=8) out vec4 diffuseColour;
layout(location=9) out vec4 specularColour;
layout(location=10) out vec4 fogCoordinate;


void main(){
vec4 vertexValue0=vec4(0);
vec4 vertexValue1=vec4(0);
vec4 vertexValue2=vec4(0);
vec4 coordinateValue1=vec4(0);
vec4 litColour0=vec4(0);
vec4 coordinateValue0=vec4(0);
vec4 coordinateValue2=vec4(0);
vec4 coordinateValue3=vec4(0);
vec4 coordinateValue4=vec4(0);
vec4 coordinateValue5=vec4(0);
vec4 coordinateValue6=vec4(0);
vec4 coordinateValue7=vec4(0);
vec4 litColour1=vec4(0);
vec4 clipPosition=vec4(0), fogValue=vec4(0), pointValue=vec4(1), paletteAddress=vec4(0); float fragmentDepth=0;

vertexValue0=input_position;
vertexValue1=input_colour;
vertexValue2=input_texCoord;
vec4 result0=vec4(dot(vertexValue0.xyzw,material_WorldViewProj[0].xyzw));
clipPosition.x=result0.x;
vec4 result1=vec4(dot(vertexValue0.xyzw,material_WorldViewProj[1].xyzw));
clipPosition.y=result1.y;
vec4 result2=vec4(dot(vertexValue0.xyzw,material_WorldViewProj[2].xyzw));
clipPosition.z=result2.z;
vec4 result3=vec4(dot(vertexValue0.xyzw,material_WorldViewProj[3].xyzw));
clipPosition.w=result3.w;
vec4 result4=vec4(dot(vertexValue0.xyzw,material_ShadowTransform[0].xyzw));
coordinateValue1.x=result4.x;
vec4 result5=vec4(dot(vertexValue0.xyzw,material_ShadowTransform[1].xyzw));
coordinateValue1.y=result5.y;
vec4 result6=vec4(dot(vertexValue0.xyzw,material_ShadowTransform[2].xyzw));
coordinateValue1.z=result6.z;
vec4 result7=vec4(dot(vertexValue0.xyzw,material_ShadowTransform[3].xyzw));
coordinateValue1.w=result7.w;
vec4 result8=vertexValue1;
litColour0.xyzw=result8.xyzw;
vec4 result9=vertexValue2;
coordinateValue0.xy=result9.xy;
gl_Position=clipPosition;gl_PointSize=pointValue.x;
texCoord0=coordinateValue0;
texCoord1=coordinateValue1;
texCoord2=coordinateValue2;
texCoord3=coordinateValue3;
texCoord4=coordinateValue4;
texCoord5=coordinateValue5;
texCoord6=coordinateValue6;
texCoord7=coordinateValue7;
diffuseColour=litColour0;specularColour=litColour1;fogCoordinate=fogValue;
gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
}
