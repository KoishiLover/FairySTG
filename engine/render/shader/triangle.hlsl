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
    output.position = float4(input.position,0.0,1.0);
    output.color = input.color;
    output.uv = input.uv;
    return output;
}

float4 PSMain(VSOutput input):SV_Target0
{
    float4 texColor = spriteTexture.Sample(spriteSampler, input.uv);
    return texColor;
}


