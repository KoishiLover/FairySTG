#include "../common/sprite_common.hlsli"

cbuffer SpriteParams : register(b0, space1)
{
    float4 spriteRect; // xy: center in NDC, zw: size in pixels
    float4 rotation;   // xy: cosine and sine, zw: NDC units per pixel
    float4 uvRect;     // xy: UV origin, zw: UV extent
};

struct VSInput
{
    float2 position : TEXCOORD0;
    float3 color : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output;

    float2 offset = input.position * spriteRect.zw;
    float2 rotated = float2(
        offset.x * rotation.x - offset.y * rotation.y,
        offset.x * rotation.y + offset.y * rotation.x
    );

    float2 position = spriteRect.xy + rotated * rotation.zw;
    output.position = float4(position, 0.0f, 1.0f);
    output.color = input.color;
    output.uv = uvRect.xy + input.uv * uvRect.zw;
    return output;
}
