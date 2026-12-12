#include "../common/sprite_common.hlsli"

Texture2D spriteTexture : register(t0, space2);
SamplerState spriteSampler : register(s0, space2);

cbuffer SpriteColor : register(b0, space3)
{
    float4 tintColor;
}

float4 PSMain(VSOutput input) : SV_Target0
{
    float4 texColor = spriteTexture.Sample(
        spriteSampler,
        input.uv
    );
    
    return texColor * tintColor;
}
