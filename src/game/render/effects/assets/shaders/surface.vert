#version 460 core
layout(std140,binding=0) uniform DrawVertexMaterial {
    vec4 world[4];
    vec4 view[4];
    vec4 projection[4];
    vec4 viewport;
    vec4 materialDiffuse;
    vec4 materialAmbient;
    vec4 materialEmissive;
    vec4 ambientColour;
    vec4 transformed;
    vec4 lighting;
    vec4 vertexColour;
    vec4 pointSize;
    vec4 lightPosition[8];
    vec4 lightDirection[8];
    vec4 lightDiffuse[8];
    vec4 lightAmbient[8];
    vec4 lightAttenuation[8];
    vec4 lightCone[8];
    vec4 lightType[8];
    vec4 lightEnabled[8];
    vec4 textureTransform0[4];
    vec4 textureCoordinate0;
    vec4 textureProjection0;
    vec4 textureTransform1[4];
    vec4 textureCoordinate1;
    vec4 textureProjection1;
    vec4 textureTransform2[4];
    vec4 textureCoordinate2;
    vec4 textureProjection2;
    vec4 textureTransform3[4];
    vec4 textureCoordinate3;
    vec4 textureProjection3;
    vec4 textureTransform4[4];
    vec4 textureCoordinate4;
    vec4 textureProjection4;
    vec4 textureTransform5[4];
    vec4 textureCoordinate5;
    vec4 textureProjection5;
    vec4 textureTransform6[4];
    vec4 textureCoordinate6;
    vec4 textureProjection6;
    vec4 textureTransform7[4];
    vec4 textureCoordinate7;
    vec4 textureProjection7;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=1) in vec3 input_normal;
layout(location=2) in vec4 input_colour;
layout(location=11) in vec4 input_specular;
layout(location=3) in vec4 input_texCoord0;
layout(location=4) in vec4 input_texCoord1;
layout(location=5) in vec4 input_texCoord2;
layout(location=6) in vec4 input_texCoord3;
layout(location=7) in vec4 input_texCoord4;
layout(location=8) in vec4 input_texCoord5;
layout(location=9) in vec4 input_texCoord6;
layout(location=10) in vec4 input_texCoord7;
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
mat4 worldMatrix=transpose(mat4(world[0],world[1],world[2],world[3]));
mat4 viewMatrix=transpose(mat4(view[0],view[1],view[2],view[3]));
mat4 projectionMatrix=transpose(mat4(projection[0],projection[1],projection[2],projection[3]));
vec4 worldPosition=vec4(input_position.xyz,1)*worldMatrix;
vec4 viewPosition=worldPosition*viewMatrix;
if(transformed.x!=0){float w=1.0/input_position.w;gl_Position=vec4((input_position.x*2/viewport.x-1)*w,(1-input_position.y*2/viewport.y)*w,input_position.z*w,w);}
else gl_Position=viewPosition*projectionMatrix;
gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
gl_PointSize=max(pointSize.x,1);
vec4 colour=vertexColour.x!=0?input_colour:materialDiffuse;
if(lighting.x!=0){
    vec3 normal=normalize(input_normal*mat3(worldMatrix));
    vec3 illumination=materialEmissive.rgb+materialAmbient.rgb*ambientColour.rgb;
    for(int i=0;i<8;++i){
        if(lightEnabled[i].x==0||lightType[i].x==0)continue;
        vec3 direction;float attenuation=1;
        if(lightType[i].x==1)direction=normalize(-lightDirection[i].xyz);
        else{
            vec3 delta=lightPosition[i].xyz-worldPosition.xyz;float distance=length(delta);
            direction=delta/max(distance,0.000001);vec4 a=lightAttenuation[i];
            attenuation=distance<=a.w?1/max(a.x+a.y*distance+a.z*distance*distance,0.000001):0;
            if(lightType[i].x==3){vec4 cone=lightCone[i];float rho=dot(-direction,normalize(lightDirection[i].xyz));attenuation*=pow(clamp((rho-cone.y)/max(cone.x-cone.y,0.000001),0,1),cone.z);}
        }
        illumination+=attenuation*(colour.rgb*lightDiffuse[i].rgb*max(dot(normal,direction),0)+materialAmbient.rgb*lightAmbient[i].rgb);
    }
    colour.rgb=clamp(illumination,0,1);
}
diffuseColour=colour;specularColour=input_specular;fogCoordinate=vec4(abs(viewPosition.z));
vec4 coordinates[8]=vec4[8](input_texCoord0,input_texCoord1,input_texCoord2,input_texCoord3,input_texCoord4,input_texCoord5,input_texCoord6,input_texCoord7);
texCoord0=coordinates[clamp(int(textureCoordinate0.x),0,7)];if(textureProjection0.x!=0)texCoord0=texCoord0*transpose(mat4(textureTransform0[0],textureTransform0[1],textureTransform0[2],textureTransform0[3]));
texCoord1=coordinates[clamp(int(textureCoordinate1.x),0,7)];if(textureProjection1.x!=0)texCoord1=texCoord1*transpose(mat4(textureTransform1[0],textureTransform1[1],textureTransform1[2],textureTransform1[3]));
texCoord2=coordinates[clamp(int(textureCoordinate2.x),0,7)];if(textureProjection2.x!=0)texCoord2=texCoord2*transpose(mat4(textureTransform2[0],textureTransform2[1],textureTransform2[2],textureTransform2[3]));
texCoord3=coordinates[clamp(int(textureCoordinate3.x),0,7)];if(textureProjection3.x!=0)texCoord3=texCoord3*transpose(mat4(textureTransform3[0],textureTransform3[1],textureTransform3[2],textureTransform3[3]));
texCoord4=coordinates[clamp(int(textureCoordinate4.x),0,7)];if(textureProjection4.x!=0)texCoord4=texCoord4*transpose(mat4(textureTransform4[0],textureTransform4[1],textureTransform4[2],textureTransform4[3]));
texCoord5=coordinates[clamp(int(textureCoordinate5.x),0,7)];if(textureProjection5.x!=0)texCoord5=texCoord5*transpose(mat4(textureTransform5[0],textureTransform5[1],textureTransform5[2],textureTransform5[3]));
texCoord6=coordinates[clamp(int(textureCoordinate6.x),0,7)];if(textureProjection6.x!=0)texCoord6=texCoord6*transpose(mat4(textureTransform6[0],textureTransform6[1],textureTransform6[2],textureTransform6[3]));
texCoord7=coordinates[clamp(int(textureCoordinate7.x),0,7)];if(textureProjection7.x!=0)texCoord7=texCoord7*transpose(mat4(textureTransform7[0],textureTransform7[1],textureTransform7[2],textureTransform7[3]));
}
