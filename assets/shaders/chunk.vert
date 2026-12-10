#version 460

precision highp float;
precision highp int;

layout(location = 0) in highp vec3 aPos;
layout(location = 1) in mediump vec4 aLight;
layout(location = 2) in uint aFaceIndex;
layout(location = 3) in uint aCornerIndex;
layout(location = 4) in uint aSurfaceId;

layout(location = 0) out VertexData {
  vec3 fragPos;
  mediump vec2 uv;
  flat mediump float arrayLayer;
  mediump vec3 light;
  mediump float fog;
  mediump vec3 fogColor;
  flat mediump float fade;
#ifdef SHADOWS_ENABLED
  flat uint fullyShadowed;
  highp vec4 shadowCoord;
#endif
} oVert;

#include "UniformGameData.glsl"

struct UvRegion {
  vec4 uvRect;
  uint arrayLayer;
};

layout(binding = 0, set = 1) uniform BlockUvBuffer {
  UvRegion regions[512];
} uUv;

#include "cube_uvs.glsl"

const vec3 kFaceNormals[6] = vec3[](
  vec3( 0,  0, -1),
  vec3( 0,  0,  1),
  vec3(-1,  0,  0),
  vec3( 1,  0,  0),
  vec3( 0, -1,  0),
  vec3( 0,  1, 0)
);

layout(push_constant) uniform PushConstant {
  float fade;
} pc;

void main() {
  uint uvIndex = aFaceIndex * 4u + aCornerIndex;
  vec2 localUV = CUBE_UVS[uvIndex];

  UvRegion region = uUv.regions[aSurfaceId];

  vec2 uvMin = region.uvRect.xy;
  vec2 uvMax = region.uvRect.zw;

  oVert.uv = mix(uvMin, uvMax, localUV);
  oVert.arrayLayer = float(region.arrayLayer);

  vec3 faceNormal = kFaceNormals[aFaceIndex];

  vec3 sunLight = uGameData.ambientColor * aLight.a;
  oVert.light = clamp(aLight.rgb + sunLight, 0.0, 1.0);

  const float GAMMA = 0.6;
  oVert.light = pow(oVert.light, vec3(1.0 / GAMMA));

  oVert.fragPos = aPos;

  vec4 worldPos = vec4(aPos, 1.0);

  float dist = distance(worldPos.xyz, uGameData.cameraPos);

  const float fogStart = 3.0;
  const float fogEnd   = 96.0;

  float t = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
  t = t * t * (3.0 - 2.0 * t);   // smoothstep
  t *= 0.30;

  oVert.fog = 1.0 - t;

  oVert.fog = 1.0 - t;
  oVert.fogColor = uGameData.ambientColor;
  oVert.fade = pc.fade;

#ifdef SHADOWS_ENABLED
  float lightFacing = dot(faceNormal, -uGameData.lightDir);
  oVert.fullyShadowed = uint(lightFacing > 0.0);

  if (oVert.fullyShadowed != 0) {
    vec3 offsetWorldPos = worldPos.xyz + faceNormal * 0.4;

    vec4 lightSpacePos =
        uGameData.lightProjView * vec4(offsetWorldPos, 1.0);

    oVert.shadowCoord = lightSpacePos / lightSpacePos.w;
    oVert.shadowCoord.xy = oVert.shadowCoord.xy * 0.5 + 0.5;
  }
#endif
  gl_Position = uGameData.projView * worldPos;
}