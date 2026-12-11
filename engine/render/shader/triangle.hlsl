cbuffer SpriteParams : register(b0, space1)
{
    float4 spriteRect;
    float4 rotation;
    float4 uvRect;
}

Texture2D spriteTexture : register(t0, space2);
SamplerState spriteSampler : register(s0, space2);

struct VSInput
{
    float2 position : TEXCOORD0;
    float3 color : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

struct VSOutput
{
	float4 position : SV_Position;
	float3 color : COLOR0;
    float2 uv : TEXCOORD0;
};

VSOutput VSMain(VSInput input) 
{
    VSOutput output;
    
    float2 offset = input.position * spriteRect.zw;
    
    float2 rotated = float2(
        offset.x * rotation.x - offset.y * rotation.y ,
        offset.x * rotation.y + offset.y * rotation.x 
    );
    
    float2 position = spriteRect.xy + rotated * rotation.zw;
    output.position = float4(position, 0.0f, 1.0);
    
    output.color = input.color;
    output.uv = uvRect.xy + input.uv * uvRect.zw;
    return output;
}

float4 PSMain(VSOutput input):SV_Target0
{
    float4 texColor = spriteTexture.Sample(spriteSampler, input.uv);
    return texColor;
}


