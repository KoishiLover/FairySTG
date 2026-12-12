#ifndef FAIRY_SPRITE_COMMON_HLSLI
#define FAIRY_SPRITE_COMMON_HLSLI

struct VSOutput
{
    float4 position : SV_Position;
    float3 color : COLOR0;
    float2 uv : TEXCOORD0;
};

#endif
