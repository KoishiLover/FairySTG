struct VSOutput
{
	float4 position : SV_Position;
	float3 color : COLOR0;
};

VSOutput VSMain(uint id : SV_VertexID) 
{
	const float2 position[3] =
	{
		float2(0.0, 0.6),
		float2(-0.5, -0.5),
		float2(0.5, -0.5)
	};
	
	const float3 colors[3] =
	{
		float3(1, 0, 0),
		float3(0, 1, 0),
		float3(0, 0, 1)
	};
	
	VSOutput output =
	{
		float4(position[id],0.0,1.0),
		colors[id]
	};
	return output;
}

float4 PSMain(VSOutput input):SV_Target0
{
	return float4(input.color, 1.0);
}


