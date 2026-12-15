cbuffer Time : register(b0) { float time, previous; }
float4 vs(uint id : SV_VertexID) : SV_Position {
    uint j = id % 6;
    float x = (float(id / 6) + (j == 1 || j == 3 || j == 4 ? 1 : 0)) / 32. - 1;
    return float4(x, (j == 2 || j == 4 || j == 5) ? 1 : -1, 0, 1);
}
struct O {
    float4 color : SV_Target0;
    float2 motion : SV_Target1;
    float depth : SV_Depth;
};
O ps(float4 p : SV_Position) {
    float2 uv = (p.xy - float2(640, 360)) / float2(360, -360);
    float3 rd = normalize(float3(uv, 1.7));
    float t = rd.y < -.001 ? min(-1.1 / rd.y, 60.) : 60.;
    float2 delta = 0;
    float3 pos = t * rd;
    float3 N = float3(0, 1, 0);
    float3 base = lerp(float3(.19, .23, .27), float3(.34, .38, .41),
                       fmod(floor(pos.x) + floor(pos.z) + 100., 2.));
    for (int i = 0; i < 7; i++) {
        float3 c = float3((i - 3) * 1.36, .1 + .35 * sin(time + i), 4. + .82 * cos(time + i));
        float b = dot(rd, c);
        float disc = b * b - dot(c, c) + .69 * .69;
        if (disc > 0 && b - sqrt(disc) < t) {
            t = b - sqrt(disc);
            float3 pc = float3(c.x, .1 + .35 * sin(previous + i), 4. + .82 * cos(previous + i));
            float3 was = t * rd - c + pc;
            delta = (was.xy / was.z - rd.xy / rd.z) * 1.7 * float2(360, -360);
            N = normalize(t * rd - c);
            base = lerp(float3(.07, .37, .52), float3(.91, .33, .09), i / 6.);
        }
    }
    float3 L = normalize(float3(-.55, .7, -.43));
    float3 col = base * (.12 + .92 * saturate(dot(N, L))) +
                 .8 * pow(saturate(dot(N, normalize(L - rd))), 54);
    float3 sky = float3(.025, .055, .11) + .15 * saturate(1. - rd.y);
    O o;
    o.motion = delta;
    o.color = float4(pow(max(lerp(col, sky, smoothstep(6., 35., t)), 0.), .4545), 1.);
    o.depth = .5 / (rd.z * t);
    return o;
}
