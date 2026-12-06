#include "Render_Device.hpp"

#include "Platform_Time.hpp"
#include "Shared_Log.hpp"
#include "Shared_Math.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3dcompiler.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <vector>

namespace fc {

namespace {

const char* SCENE_SHADER = R"(
cbuffer FrameCB : register(b0)
{
    row_major float4x4 uViewProj;
    float4 uCameraPos;
    float4 uAmbient;
    float4 uFogColor;
    float4 uFogParams;
    float4 uLightPosRange[12];
    float4 uLightColorIntensity[12];
    float4 uLightCount;
};

cbuffer ObjectCB : register(b1)
{
    row_major float4x4 uWorld;
    float4 uTint;
    float4 uEmission;
};

// 表面材质表：数据来自 Resources/Materials/*.fmat，由 RenderDevice 上传。
// A = { 高光锐度, 高光强度, 金属感, 漫反射比例 }，B.x = 环境反射强度。
cbuffer MaterialCB : register(b2)
{
    float4 uMaterialA[16];
    float4 uMaterialB[16];
};

struct VSInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float3 color : COLOR0;
    float pattern : TEXCOORD0;
    float material : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float3 world : TEXCOORD2;
    float3 normal : NORMAL;
    float3 color : COLOR0;
    float pattern : TEXCOORD0;
    float material : TEXCOORD1;
    float2 uv : TEXCOORD3;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output;
    float4 worldPos = mul(float4(input.position, 1.0), uWorld);
    output.position = mul(worldPos, uViewProj);
    output.world = worldPos.xyz;
    output.normal = mul(float4(input.normal, 0.0), uWorld).xyz;
    output.color = input.color;
    output.pattern = input.pattern;
    output.material = input.material;
    output.uv = input.uv;
    return output;
}

float Hash21(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float Noise2(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = Hash21(i);
    float b = Hash21(i + float2(1.0, 0.0));
    float c = Hash21(i + float2(0.0, 1.0));
    float d = Hash21(i + float2(1.0, 1.0));
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

/**
 * @brief 图案的空间频率（每米大约重复多少次），用于细节 LOD。
 * @param [IN] pattern 图案编号。
 * @return 频率。
 */
float PatternFrequency(float pattern)
{
    if (pattern < 0.5) return 0.0;
    if (pattern < 1.5) return 4.2;   // 砖
    if (pattern < 2.5) return 6.5;   // 木
    if (pattern < 3.5) return 9.0;   // 金属筋
    if (pattern < 4.5) return 4.0;   // 锈
    if (pattern < 5.5) return 70.0;  // 织物
    if (pattern < 6.5) return 9.0;   // 混凝土
    if (pattern < 7.5) return 9.0;   // 纸箱
    if (pattern < 8.5) return 24.0;  // 纸张
    if (pattern < 9.5) return 34.0;  // 玻璃条纹
    if (pattern < 10.5) return 5.0;  // 瓷砖
    if (pattern < 11.5) return 4.0;  // 棋盘
    if (pattern < 12.5) return 70.0; // 皮革
    if (pattern < 13.5) return 42.0; // 橡胶
    if (pattern < 14.5) return 0.0;  // 自发光
    if (pattern < 15.5) return 7.0;  // 瓦楞
    if (pattern < 16.5) return 4.0;  // 金属拼板
    if (pattern < 17.5) return 6.0;  // 木桶
    if (pattern < 18.5) return 58.0; // 地毯
    if (pattern < 19.5) return 3.7;  // 警示条
    if (pattern < 20.5) return 2.4;  // 装甲板
    if (pattern < 21.5) return 21.0; // 帘布
    if (pattern < 22.5) return 2.8;  // 粗石
    if (pattern < 23.5) return 42.0; // 沥青
    if (pattern < 24.5) return 1.5;  // 人行道砖
    if (pattern < 25.5) return 3.2;  // 小方石
    if (pattern < 26.5) return 16.0; // 格栅
    if (pattern < 27.5) return 9.0;  // 小瓷砖
    return 3.0;                       // 镀铬饰条
}

float3 ApplyPattern(float3 base, float2 uv, float pattern)
{    if (pattern < 0.5)
    {
        return base;
    }
    if (pattern < 1.5)
    {
        // 砖墙：交错砖缝 + 颗粒明暗。
        float2 g = uv * float2(2.4, 4.2);
        float row = floor(g.y);
        g.x += frac(row * 0.5);
        float2 f = frac(g);
        float mortar = step(f.x, 0.07) + step(f.y, 0.14);
        float shade = 0.84 + 0.16 * Noise2(uv * 7.0);
        return base * shade * (1.0 - 0.38 * saturate(mortar));
    }
    if (pattern < 2.5)
    {
        // 木材：竖向拼板缝与沿纹理的细纹。
        float2 g = uv * float2(1.4, 6.5);
        float seam = step(frac(g.y), 0.06);
        float grain = 0.9 + 0.1 * sin(uv.x * 26.0 + Noise2(uv * 3.0) * 6.0);
        float knot = smoothstep(0.72, 0.95, Noise2(uv * 5.0)) * 0.18;
        return base * grain * (1.0 - 0.42 * seam) * (1.0 - knot);
    }
    if (pattern < 3.5)
    {
        // 金属加强筋与横向拉丝。
        float rib = 0.86 + 0.14 * step(0.5, frac(uv.x * 9.0));
        float brush = 0.96 + 0.04 * sin(uv.y * 220.0);
        return base * rib * brush * (0.94 + 0.06 * Noise2(uv * 6.0));
    }
    if (pattern < 4.5)
    {
        // 锈蚀：斑块混入锈色。
        float n = Noise2(uv * 4.5) * 0.65 + Noise2(uv * 13.0) * 0.35;
        float patch = smoothstep(0.52, 0.82, n);
        float3 rust = float3(0.34, 0.15, 0.07);
        return lerp(base * (0.82 + 0.26 * n), rust, patch * 0.7);
    }
    if (pattern < 5.5)
    {
        // 布料：细密织纹。
        float weave = 0.93 + 0.07 * sin(uv.x * 70.0) * sin(uv.y * 70.0);
        return base * weave;
    }
    if (pattern < 6.5)
    {
        // 混凝土：大小两层颗粒。
        float n = Noise2(uv * 2.6) * 0.62 + Noise2(uv * 9.0) * 0.38;
        return base * (0.90 + 0.14 * n);
    }
    if (pattern < 7.5)
    {
        // 纸箱：褶皱、瓦楞压痕与一条封箱胶带。
        float wrinkle = Noise2(uv * 9.0) * 0.6 + Noise2(uv * 26.0) * 0.4;
        float ridge = smoothstep(0.44, 0.5, wrinkle) -
                      smoothstep(0.5, 0.56, wrinkle);
        float3 c = base * (0.84 + 0.26 * wrinkle);
        c *= (1.0 - 0.20 * saturate(ridge));
        float band = frac(uv.y * 1.7);
        float tape = step(0.44, band) * step(band, 0.56);
        c = lerp(c, base * 1.18 + 0.03, tape * 0.45);
        return c;
    }
    if (pattern < 8.5)
    {
        // 纸张/海报：纤维与印刷网点。
        float fiber = Noise2(uv * 90.0) * 0.3 + Noise2(uv * 24.0) * 0.7;
        float dots = step(0.42, frac(uv.x * 110.0) * frac(uv.y * 110.0));
        return base * (0.9 + 0.14 * fiber) * (1.0 - 0.10 * dots);
    }
    if (pattern < 9.5)
    {
        // 玻璃：竖向反光条纹与污渍。
        float streak = 0.9 + 0.12 * sin(uv.x * 34.0 +
                                        Noise2(uv * 4.0) * 12.0);
        float smudge = Noise2(uv * 7.0);
        return base * streak * (0.94 + 0.12 * smudge);
    }
    if (pattern < 10.5)
    {
        // 瓷砖：方格接缝 + 局部高光。
        float2 g = uv * 5.0;
        float2 f = frac(g);
        float seam = step(f.x, 0.045) + step(f.y, 0.045);
        float gloss = smoothstep(0.55, 1.0, Noise2(uv * 3.0));
        return base * (0.9 + 0.16 * gloss) * (1.0 - 0.34 * saturate(seam));
    }
    if (pattern < 11.5)
    {
        // 棋盘地面。
        float2 cell = floor(uv * 4.0);
        float odd = fmod(cell.x + cell.y, 2.0);
        float wear = 0.94 + 0.06 * Noise2(uv * 12.0);
        return lerp(base * 0.78, base * 1.6, odd) * wear;
    }
    if (pattern < 12.5)
    {
        // 皮革：细密毛孔与折痕。
        float pores = Noise2(uv * 70.0);
        float creaseNoise = Noise2(uv * 9.0);
        float crease = smoothstep(0.46, 0.5, creaseNoise) -
                       smoothstep(0.5, 0.55, creaseNoise);
        return base * (0.9 + 0.14 * pores) * (1.0 - 0.24 * saturate(crease));
    }
    if (pattern < 13.5)
    {
        // 橡胶/沥青：细颗粒。
        return base * (0.9 + 0.1 * Noise2(uv * 42.0));
    }
    if (pattern < 14.5)
    {
        // 自发光面（霓虹、屏幕、灯罩）：保留平涂，由自发光项抬亮。
        return base;
    }
    if (pattern < 15.5)
    {
        // 集装箱瓦楞：竖向梯形波纹 + 横向板缝 + 顶部锈污。
        float rib = frac(uv.x * 7.0);
        float wave = smoothstep(0.16, 0.32, rib) - smoothstep(0.68, 0.84, rib);
        float3 c = base * (0.74 + 0.42 * wave);
        c *= 0.92 + 0.08 * Noise2(uv * 3.0);
        float seam = step(frac(uv.y * 0.8), 0.03);
        c *= 1.0 - 0.26 * seam;
        float grime = smoothstep(0.55, 0.9, Noise2(uv * 2.2));
        c = lerp(c, c * float3(0.82, 0.7, 0.6), grime * 0.45);
        return c;
    }
    if (pattern < 16.5)
    {
        // 金属板拼缝 + 铆钉。
        float2 g = uv * 1.6;
        float2 d = min(frac(g), 1.0 - frac(g));
        float seam = smoothstep(0.06, 0.0, min(d.x, d.y));
        float2 rivetCell = abs(frac(uv * 4.0) - 0.5);
        float rivet = 1.0 - smoothstep(0.055, 0.10, length(rivetCell));
        float3 c = base * (0.86 + 0.14 * Noise2(uv * 5.0));
        c *= 1.0 - 0.30 * seam;
        c += base * rivet * 0.40;
        return c;
    }
    if (pattern < 17.5)
    {
        // 木桶竖板与铁箍。
        float stave = frac(uv.x * 6.0);
        float gap = smoothstep(0.0, 0.05, stave) * smoothstep(0.0, 0.05, 1.0 - stave);
        float grain = 0.92 + 0.08 * sin(uv.y * 38.0 + stave * 6.0);
        float3 c = base * lerp(0.52, 1.0, gap) * grain;
        float hoop = step(frac(uv.y * 2.2), 0.07);
        c = lerp(c, base * 1.35 + 0.05, hoop * 0.8);
        return c;
    }
    if (pattern < 18.5)
    {
        // 地毯：短绒 + 边缘磨损。
        float pile = Noise2(uv * 58.0) * 0.5 + Noise2(uv * 19.0) * 0.5;
        float edge = step(frac(uv.x * 0.5), 0.05) + step(frac(uv.y * 0.5), 0.05);
        return base * (0.84 + 0.22 * pile) * (1.0 - 0.22 * saturate(edge));
    }
    if (pattern < 19.5)
    {
        // 警示斜条。
        float band = step(0.5, frac((uv.x + uv.y) * 2.6));
        float3 c = lerp(base, base * 2.3 + 0.08, band);
        return c * (0.86 + 0.14 * Noise2(uv * 16.0));
    }
    if (pattern < 20.5)
    {
        // 装甲板：倒角边框 + 四角螺栓。
        float2 g = uv * 1.2;
        float2 f = frac(g);
        float edge = min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y));
        float plate = smoothstep(0.0, 0.06, edge);
        float2 bolt = abs(frac(g * 2.0) - 0.5);
        float boltMask = 1.0 - smoothstep(0.05, 0.10, length(bolt));
        float3 c = base * (0.76 + 0.28 * plate);
        c += base * boltMask * 0.55;
        return c;
    }
    if (pattern < 21.5)
    {
        // 帘布：竖向褶皱。
        float fold = sin(uv.x * 21.0 + Noise2(uv * 3.0) * 3.0) * 0.5 + 0.5;
        return base * (0.70 + 0.44 * fold);
    }
    if (pattern < 22.5)
    {
        // 粗石墙：不规则砌块。
        float2 g = uv * float2(1.9, 2.8);
        float row = floor(g.y);
        g.x += frac(row * 0.37);
        float2 f = frac(g);
        float mortar = step(f.x, 0.05) + step(f.y, 0.09);
        float n = Noise2(uv * 11.0) * 0.6 + Noise2(uv * 31.0) * 0.4;
        return base * (0.72 + 0.44 * n) * (1.0 - 0.44 * saturate(mortar));
    }
    if (pattern < 23.5)
    {
        // 沥青：细骨料 + 浅色补丁 + 车辙湿痕，远看也要有层次。
        float grain = Noise2(uv * 42.0) * 0.50 + Noise2(uv * 110.0) * 0.50;
        float3 c = base * (0.78 + 0.42 * grain);
        float patch = smoothstep(0.58, 0.84, Noise2(uv * 1.6));
        c = lerp(c, c * 1.34 + 0.03, patch * 0.60);
        float track = smoothstep(0.40, 0.50, abs(frac(uv.x * 0.27) - 0.5));
        c *= 1.0 - 0.14 * track;
        float crack = 1.0 - smoothstep(0.0, 0.014, abs(Noise2(uv * 3.2) - 0.5));
        c *= 1.0 - 0.28 * crack;
        return c;
    }
    if (pattern < 24.5)
    {
        // 人行道方砖：两块一组的拼缝 + 边角磨损。
        float2 g = uv * float2(0.75, 1.5);
        float2 f = frac(g);
        float seam = step(f.x, 0.02) + step(f.y, 0.03);
        float wear = Noise2(uv * 22.0) * 0.5 + Noise2(uv * 6.0) * 0.5;
        float3 c = base * (0.90 + 0.18 * wear);
        c = lerp(c, c * 1.10, smoothstep(0.55, 0.95, Noise2(uv * 2.1)));
        return c * (1.0 - 0.34 * saturate(seam));
    }
    if (pattern < 25.5)
    {
        // 小方石路面：错缝排列。
        float2 g = uv * float2(3.2, 3.2);
        float row = floor(g.y);
        g.x += frac(row * 0.5);
        float2 f = frac(g);
        float gap = step(f.x, 0.10) + step(f.y, 0.12);
        float n = Noise2(uv * 18.0) * 0.6 + Noise2(uv * 44.0) * 0.4;
        return base * (0.74 + 0.40 * n) * (1.0 - 0.40 * saturate(gap));
    }
    if (pattern < 26.5)
    {
        // 金属格栅：横条 + 纵向连杆，缝隙压暗。
        float bar = step(0.34, frac(uv.y * 16.0));
        float rib = step(0.86, frac(uv.x * 5.0));
        float3 c = base * (0.28 + 0.72 * bar);
        c += base * rib * 0.30;
        return c * (0.92 + 0.08 * Noise2(uv * 20.0));
    }
    if (pattern < 27.5)
    {
        // 小规格瓷砖：密缝 + 局部高光。
        float2 g = uv * 9.0;
        float2 d = min(frac(g), 1.0 - frac(g));
        float seam = smoothstep(0.10, 0.0, min(d.x, d.y));
        float gloss = smoothstep(0.5, 1.0, Noise2(uv * 4.0));
        return base * (0.88 + 0.20 * gloss) * (1.0 - 0.30 * seam);
    }
    if (pattern < 28.5)
    {
        // 镀铬饰条：窄条 + 强反光。
        float3 c = base * (1.0 + 0.25 * smoothstep(0.35, 0.5, frac(uv.y * 3.0)));
        return c;
    }
    return base;
}

/**
 * @brief 由图案推出高度场，用于凹凸光照。
 * @param [IN] uv 表面 UV。
 * @param [IN] pattern 图案编号。
 * @return 相对高度（0–1，0.5 为基准面）。
 */
float PatternHeight(float2 uv, float pattern)
{
    if (pattern < 1.5)
    {
        float2 g = uv * float2(2.4, 4.2);
        float row = floor(g.y);
        g.x += frac(row * 0.5);
        float2 f = frac(g);
        float mortar = step(f.x, 0.07) + step(f.y, 0.14);
        return 0.5 - 0.5 * saturate(mortar);
    }
    if (pattern < 2.5)
    {
        float seam = step(frac(uv.y * 6.5), 0.06);
        return 0.5 - 0.42 * seam;
    }
    if (pattern < 3.5)
    {
        return 0.5 + 0.42 * step(0.5, frac(uv.x * 9.0));
    }
    if (pattern < 4.5)
    {
        return 0.5 + 0.18 * Noise2(uv * 9.0);
    }
    if (pattern < 7.5)
    {
        // 布料 / 混凝土 / 纸箱：只有很浅的起伏。
        return 0.5 + 0.12 * (Noise2(uv * 9.0) - 0.5);
    }
    if (pattern < 10.5)
    {
        float2 f = frac(uv * 5.0);
        float seam = step(f.x, 0.045) + step(f.y, 0.045);
        return 0.5 - 0.48 * saturate(seam);
    }
    if (pattern < 15.5)
    {
        return 0.5 + 0.12 * (Noise2(uv * 22.0) - 0.5);
    }
    if (pattern < 16.5)
    {
        float rib = frac(uv.x * 7.0);
        return 0.18 + 0.72 * smoothstep(0.16, 0.34, rib) *
                            smoothstep(0.86, 0.66, rib);
    }
    if (pattern < 17.5)
    {
        float2 d = min(frac(uv * 1.6), 1.0 - frac(uv * 1.6));
        return 0.5 - 0.4 * smoothstep(0.06, 0.0, min(d.x, d.y));
    }
    if (pattern < 18.5)
    {
        float stave = frac(uv.x * 6.0);
        return 0.2 + 0.7 * smoothstep(0.0, 0.06, stave) *
                            smoothstep(0.0, 0.06, 1.0 - stave);
    }
    if (pattern < 19.5)
    {
        return 0.5 + 0.14 * (Noise2(uv * 30.0) - 0.5);
    }
    if (pattern < 21.5)
    {
        float2 g = uv * 1.2;
        float2 f = frac(g);
        float edge = min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y));
        return 0.30 + 0.5 * smoothstep(0.0, 0.07, edge);
    }
    if (pattern < 22.5)
    {
        float2 g = uv * float2(1.9, 2.8);
        float row = floor(g.y);
        g.x += frac(row * 0.37);
        float2 f = frac(g);
        float mortar = step(f.x, 0.05) + step(f.y, 0.09);
        return 0.5 + 0.34 * (Noise2(uv * 11.0) - 0.5) - 0.42 * saturate(mortar);
    }
    if (pattern < 23.5)
    {
        // 沥青：几乎平整，只保留极细的骨料起伏。
        return 0.5 + 0.05 * (Noise2(uv * 48.0) - 0.5);
    }
    if (pattern < 24.5)
    {
        float2 f = frac(uv * float2(0.75, 1.5));
        float seam = step(f.x, 0.02) + step(f.y, 0.03);
        return 0.5 - 0.34 * saturate(seam);
    }
    if (pattern < 25.5)
    {
        float2 g = uv * float2(3.2, 3.2);
        float row = floor(g.y);
        g.x += frac(row * 0.5);
        float2 f = frac(g);
        float gap = step(f.x, 0.10) + step(f.y, 0.12);
        return 0.5 - 0.30 * saturate(gap);
    }
    if (pattern < 26.5)
    {
        return 0.25 + 0.7 * step(0.34, frac(uv.y * 16.0));
    }
    if (pattern < 27.5)
    {
        float2 d = min(frac(uv * 9.0), 1.0 - frac(uv * 9.0));
        return 0.5 - 0.28 * smoothstep(0.10, 0.0, min(d.x, d.y));
    }
    return 0.5;
}

/**
 * @brief 用高度场的屏幕导数扰动法线，得到低成本的凹凸光照。
 * @param [IN] N 原始法线。
 * @param [IN] uv 表面 UV。
 * @param [IN] pattern 图案编号。
 * @param [IN] strength 强度。
 * @return 扰动后的法线。
 */
float3 BumpNormal(float3 N, float2 uv, float pattern, float strength)
{
    const float e = 0.035;
    const float h0 = PatternHeight(uv, pattern);
    const float hu = PatternHeight(uv + float2(e, 0.0), pattern);
    const float hv = PatternHeight(uv + float2(0.0, e), pattern);
    const float dU = (hu - h0) / e;
    const float dV = (hv - h0) / e;

    // 与建模时一致的三向投影切线基。
    const float ax = abs(N.x);
    const float ay = abs(N.y);
    const float az = abs(N.z);
    float3 T;
    float3 B;
    if (ay >= ax && ay >= az)
    {
        T = float3(1.0, 0.0, 0.0);
        B = float3(0.0, 0.0, 1.0);
    }
    else if (ax >= az)
    {
        T = float3(0.0, 0.0, 1.0);
        B = float3(0.0, 1.0, 0.0);
    }
    else
    {
        T = float3(1.0, 0.0, 0.0);
        B = float3(0.0, 1.0, 0.0);
    }
    float3 n = N - (T * dU + B * dV) * strength;
    return normalize(n);
}

/**
 * @brief 不同材质对凹凸的敏感度（玻璃与液体不参与）。
 * @param [IN] material 材质编号。
 * @return 强度（0–1）。
 */
float MaterialBump(float material)
{
    // 平坦的砂浆/混凝土只保留极轻微的起伏，否则大面积地面会出现“水波”。
    if (material < 0.5) return 0.05;
    if (material < 1.5) return 0.52;
    if (material < 2.5) return 0.60;
    if (material < 3.5) return 0.34;
    if (material < 4.5) return 0.0;
    if (material < 5.5) return 0.26;
    if (material < 6.5) return 0.46;
    if (material < 7.5) return 0.36;
    if (material < 8.5) return 0.16;
    if (material < 9.5) return 0.30;
    if (material < 10.5) return 0.05;
    return 0.0;
}

/**
 * @brief 表面材质参数：高光锐度、高光强度、金属感、漫反射比例与环境反射。
 */
struct SurfaceParams
{
    float power;
    float specular;
    float metalness;
    float diffuse;
    float env;
};

SurfaceParams GetSurface(float material)
{
    // 鏉愯川鍙傛暟鏉ヨ嚜 Resources/Materials/*.fmat锛坆2 甯搁噺缂撳啿锛夛紝涓嶅啀鍐欐鍦ㄨ繖閲屻€?
    // 瓒婄晫鎴栨湭瀹氫箟鐨勬Ы閫€鍖栦负 0 鍙锋潗璐紙鐏版偿锛夛紝涓?CPU 渚?MaterialTable::At 涓€鑷淬€?
    const int index = clamp((int)(material + 0.5), 0, 15);
    const float4 a = uMaterialA[index];
    SurfaceParams s;
    s.power = a.x;
    s.specular = a.y;
    s.metalness = a.z;
    s.diffuse = a.w;
    s.env = uMaterialB[index].x;
    return s;
}
float4 PSMain(VSOutput input) : SV_TARGET
{
    float3 N = normalize(input.normal);
    float3 V = normalize(uCameraPos.xyz - input.world);

    const float2 uv = input.uv;

    // 细节 LOD：按图案自身的空间频率计算像素脚印。
    // UV 以米为单位烘焙，所以「每米重复次数」越高的图案越需要提早淡出，
    // 否则远处的瓦楞/砖缝会变成剧烈的摩尔纹。
    const float2 footprint = fwidth(uv);
    const float frequency = PatternFrequency(input.pattern);
    const float detail =
        saturate(1.0 - max(footprint.x, footprint.y) * frequency * 3.0);

    const float3 baseColor = input.color * uTint.rgb;
    const float3 patternColor = ApplyPattern(baseColor, uv, input.pattern);
    const float3 albedo = lerp(baseColor, patternColor, detail);

    const SurfaceParams surface = GetSurface(input.material);

    // 凹凸：让瓦楞、砖缝、木板、褶皱真正随光照起伏。
    const float bump = MaterialBump(input.material) * detail;
    if (bump > 0.001 && input.pattern > 0.5)
    {
        N = BumpNormal(N, uv, input.pattern, bump);
    }

    float3 ambient = uAmbient.rgb * (0.72 + 0.28 * saturate(N.y * 0.5 + 0.5));
    float3 color = albedo * ambient * surface.diffuse;

    float ndv = saturate(dot(N, V));
    float fresnel = pow(1.0 - ndv, 5.0);
    float3 specTint = lerp(float3(1.0, 1.0, 1.0), albedo, surface.metalness);

    int count = (int)uLightCount.x;
    [loop]
    for (int i = 0; i < 12; ++i)
    {
        if (i >= count)
        {
            break;
        }
        float3 lightPos = uLightPosRange[i].xyz;
        float range = max(uLightPosRange[i].w, 0.001);
        float3 delta = lightPos - input.world;
        float dist = length(delta);
        if (dist >= range)
        {
            continue;
        }
        float atten = saturate(1.0 - dist / range);
        atten *= atten;
        float3 L = delta / max(dist, 0.001);
        float ndl = saturate(dot(N, L) * 0.5 + 0.5);
        float3 lightColor = uLightColorIntensity[i].rgb;
        float intensity = uLightColorIntensity[i].a;
        float energy = intensity * atten;

        color += albedo * surface.diffuse * lightColor * energy * ndl;

        // Blinn-Phong 高光：不同材质的高光宽度与强度差别明显。
        float3 H = normalize(L + V);
        float spec = pow(saturate(dot(N, H)), surface.power) * surface.specular;
        color += specTint * lightColor * energy * spec * ndl;
    }

    // 环境反射：金属与玻璃靠这一项与哑光表面区分开。
    float3 refl = reflect(-V, N);
    float3 envColor = lerp(uFogColor.rgb * 1.5, uAmbient.rgb * 2.8,
                           saturate(refl.y * 0.5 + 0.5));
    color += envColor * surface.env * (0.35 + 0.65 * fresnel) * specTint;

    float rim = pow(1.0 - ndv, 3.0);
    color += rim * uAmbient.rgb * 0.45;

    // 图案 14 与材质 11 表示自发光表面（霓虹、屏幕、灯罩）。
    float emissive = (input.pattern > 13.5 ||
                      (input.material > 10.5 && input.material < 11.5)) ? 0.85 : 0.0;
    color += albedo * emissive;
    color += uEmission.rgb * (0.55 + 0.45 * ndv);

    float dist = length(uCameraPos.xyz - input.world);
    float fog = saturate((dist - uFogParams.x) / max(uFogParams.y - uFogParams.x, 0.001));
    color = lerp(color, uFogColor.rgb, fog * uFogParams.z);

    // 玻璃：菲涅尔越强越不透明，正面几乎全透，边缘留下明显的反光。
    float alpha = uTint.a;
    if (input.material > 3.5 && input.material < 4.5)
    {
        alpha *= lerp(0.10, 0.48, fresnel);
        color = lerp(color, uAmbient.rgb * 1.6, fresnel * 0.30);
    }
    else if (input.material > 11.5 && input.material < 12.5)
    {
        // 镀膜玻璃（车窗、临街橱窗）：底色深、反射弱，但仍然必须是半透明的，
        // 否则橱窗会变成一块不透明的黑板，看不到里面的暖光。
        // 橱窗背后是一整间真实内景，透明度压到很低才读得出“看得进去”。
        alpha *= lerp(0.04, 0.22, fresnel);
    }
    return float4(saturate(color), saturate(alpha));
}
)";

const char* POST_SHADER = R"(
cbuffer PostCB : register(b0)
{
    float4 uResolution;
    float4 uParams;
};

Texture2D uTexture : register(t0);
SamplerState uSampler : register(s0);

struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

VSOutput VSMain(uint vertexId : SV_VertexID)
{
    float2 uv = float2((vertexId << 1) & 2, vertexId & 2);
    VSOutput output;
    output.position = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    output.uv = uv;
    return output;
}

float Bayer4(int x, int y)
{
    const float table[16] = {
        0.0, 8.0, 2.0, 10.0,
        12.0, 4.0, 14.0, 6.0,
        3.0, 11.0, 1.0, 9.0,
        15.0, 7.0, 13.0, 5.0
    };
    return table[(y & 3) * 4 + (x & 3)] / 16.0;
}

float Hash21(float2 p)
{
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float4 PSMain(VSOutput input) : SV_TARGET
{
    float2 uv = input.uv;
    float2 centered = uv - 0.5;
    float time = uParams.x;
    float damage = uParams.y;
    float fade = uParams.z;
    float glitch = uParams.w;

    // 色差只在故障状态出现；平时保持画面锐利（常驻色差会把所有边缘染色发糊）。
    float3 color = uTexture.Sample(uSampler, uv).rgb;
    if (glitch > 0.001)
    {
        float aberration = glitch * 0.005;
        float2 dir = normalize(centered + float2(0.0001, 0.0001)) * aberration;
        color.r = uTexture.Sample(uSampler, uv + dir).r;
        color.b = uTexture.Sample(uSampler, uv - dir).b;

        float slice = floor(uv.y * 32.0);
        float offset = (frac(sin(slice * 12.9898 + floor(time * 12.0)) * 43758.5453) - 0.5) * 0.03 * glitch;
        float3 shifted = uTexture.Sample(uSampler, uv + float2(offset, 0.0)).rgb;
        color = lerp(color, shifted, 0.6);
    }

    int2 pixel = int2(uv * uResolution.xy);
    // 抖动只用于压掉暗部渐变的色带：亮部保持干净，避免整屏细碎噪点。
    float pixelScale = max(1.0, uResolution.z);
    int2 cell = int2(float2(pixel) / pixelScale);
    float threshold = Bayer4(cell.x, cell.y);
    const float levels = 96.0;
    float3 dithered = floor(color * levels + threshold) / levels;
    float3 clean = floor(color * levels) / levels;
    float luma = dot(color, float3(0.299, 0.587, 0.114));
    float ditherWeight = saturate(1.0 - luma * 1.6);
    color = lerp(clean, dithered, ditherWeight * 0.65);

    // 扫描线压到极轻，只在纯色区域留一点 CRT 暗示。
    float rows = uResolution.y / pixelScale;
    float scan = 0.985 + 0.015 * sin(uv.y * rows * 6.28318);
    color *= scan;

    float vig = smoothstep(0.95, 0.30, length(centered * float2(1.05, 1.0)));
    color *= lerp(0.86, 1.0, vig);

    float grain = Hash21(float2(cell) + floor(time * 24.0)) - 0.5;
    color += grain * 0.004;

    color = lerp(color, float3(0.46, 0.05, 0.07), damage * 0.5);
    color = lerp(color, float3(0.0, 0.0, 0.0), fade);

    return float4(saturate(color), 1.0);
}
)";

const char* SPRITE_SHADER = R"(
cbuffer CB : register(b0)
{
    row_major float4x4 uProjection;
};

struct VSInput
{
    float2 position : POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float4 color : COLOR0;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output;
    output.position = mul(float4(input.position, 0.0f, 1.0f), uProjection);
    output.uv = input.uv;
    output.color = input.color;
    return output;
}

Texture2D uTexture : register(t0);
SamplerState uSampler : register(s0);

float4 PSMain(VSOutput input) : SV_TARGET
{
    return uTexture.Sample(uSampler, input.uv) * input.color;
}
)";

struct FrameConstants {
    float viewProj[16];
    float cameraPos[4];
    float ambient[4];
    float fogColor[4];
    float fogParams[4];
    float lightPosRange[MAX_POINT_LIGHTS * 4];
    float lightColorIntensity[MAX_POINT_LIGHTS * 4];
    float lightCount[4];
};

struct ObjectConstants {
    float world[16];
    float tint[4];
    float emission[4];
};

/**
 * @brief 材质常量缓冲：与 HLSL 的 `MaterialCB` 对齐。
 *
 * `a` 对应 `uMaterialA`（高光锐度 / 高光强度 / 金属感 / 漫反射比例），
 * `b` 对应 `uMaterialB`（x 为环境反射强度）。
 */
struct MaterialConstants {
    float a[MAX_SURFACE_MATERIALS][4];
    float b[MAX_SURFACE_MATERIALS][4];
};

struct PostConstants {
    float resolution[4];
    float params[4];
};

void PushU16(std::ofstream& file, uint16_t value)
{
    const uint8_t bytes[2] = {static_cast<uint8_t>(value & 0xFF),
                              static_cast<uint8_t>((value >> 8) & 0xFF)};
    file.write(reinterpret_cast<const char*>(bytes), 2);
}

void PushU32(std::ofstream& file, uint32_t value)
{
    const uint8_t bytes[4] = {static_cast<uint8_t>(value & 0xFF),
                              static_cast<uint8_t>((value >> 8) & 0xFF),
                              static_cast<uint8_t>((value >> 16) & 0xFF),
                              static_cast<uint8_t>((value >> 24) & 0xFF)};
    file.write(reinterpret_cast<const char*>(bytes), 4);
}

HRESULT CompileShader(const char* source, const char* entry, const char* target,
                      ComPtr<ID3DBlob>& blob)
{
    ComPtr<ID3DBlob> errors;
    // 优化等级固定 O3：实测 O1 与 O3 的编译耗时几乎相同（都是 5 s 量级，
    // 成本主要在解析/校验而非优化），但 O3 的像素着色器快约一倍，
    // 所以启动那几秒交给后台线程，运行时用优化过的字节码。
    const UINT flags = D3DCOMPILE_ENABLE_STRICTNESS |
                       D3DCOMPILE_OPTIMIZATION_LEVEL3;
    const HRESULT hr = D3DCompile(source, std::strlen(source), "inline", nullptr,
                                  nullptr, entry, target, flags, 0,
                                  blob.GetAddressOf(), errors.GetAddressOf());
    if (FAILED(hr) && errors) {
        LogError("Shader compile failed (%s): %s", entry,
                 static_cast<const char*>(errors->GetBufferPointer()));
    }
    return hr;
}

} // namespace

RenderDevice::~RenderDevice()
{
    Shutdown();
}

bool RenderDevice::Initialize(HWND hwnd, int width, int height)
{
    m_hwnd = hwnd;
    m_windowWidth = width > 0 ? width : WINDOW_WIDTH;
    m_windowHeight = height > 0 ? height : WINDOW_HEIGHT;

    DXGI_SWAP_CHAIN_DESC swapDesc = {};
    swapDesc.BufferCount = 2;
    swapDesc.BufferDesc.Width = static_cast<UINT>(m_windowWidth);
    swapDesc.BufferDesc.Height = static_cast<UINT>(m_windowHeight);
    swapDesc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    swapDesc.BufferDesc.RefreshRate.Numerator = 60;
    swapDesc.BufferDesc.RefreshRate.Denominator = 1;
    swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapDesc.OutputWindow = hwnd;
    swapDesc.SampleDesc.Count = 1;
    swapDesc.Windowed = TRUE;
    swapDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0,
                                        D3D_FEATURE_LEVEL_10_1,
                                        D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_10_0;
    const UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels, 3,
        D3D11_SDK_VERSION, &swapDesc, m_swapChain.GetAddressOf(),
        m_device.GetAddressOf(), &featureLevel, m_context.GetAddressOf());
    if (FAILED(hr)) {
        LogWarn("Hardware D3D11 device failed (0x%08X), trying WARP",
                static_cast<unsigned int>(hr));
        m_swapChain.Reset();
        m_device.Reset();
        m_context.Reset();
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, levels, 3,
            D3D11_SDK_VERSION, &swapDesc, m_swapChain.GetAddressOf(),
            m_device.GetAddressOf(), &featureLevel, m_context.GetAddressOf());
    }
    if (FAILED(hr)) {
        LogError("D3D11CreateDeviceAndSwapChain failed: 0x%08X",
                 static_cast<unsigned int>(hr));
        return false;
    }

    if (!CreateBackBufferViews()) {
        return false;
    }
    if (!CreateShaders()) {
        return false;
    }
    if (!CreateStates()) {
        return false;
    }
    if (!CreateInternalTargets()) {
        return false;
    }

    // 白色纹理与辉光纹理都由代码生成，不依赖任何图片文件。
    const uint8_t white[4] = {255, 255, 255, 255};
    if (!m_whiteTexture.Create(m_device.Get(), white, 1, 1, false, "White")) {
        return false;
    }

    const int glowSize = 64;
    std::vector<uint8_t> glow(static_cast<size_t>(glowSize) * glowSize * 4, 0);
    for (int y = 0; y < glowSize; ++y) {
        for (int x = 0; x < glowSize; ++x) {
            const float dx = (x + 0.5f) / glowSize * 2.0f - 1.0f;
            const float dy = (y + 0.5f) / glowSize * 2.0f - 1.0f;
            const float d = std::sqrt(dx * dx + dy * dy);
            float a = Clamp(1.0f - d, 0.0f, 1.0f);
            a = a * a * a;
            const size_t index = (static_cast<size_t>(y) * glowSize + x) * 4;
            glow[index + 0] = 255;
            glow[index + 1] = 255;
            glow[index + 2] = 255;
            glow[index + 3] = static_cast<uint8_t>(a * 255.0f);
        }
    }
    if (!m_glowTexture.Create(m_device.Get(), glow.data(), glowSize, glowSize,
                              true, "Glow")) {
        return false;
    }

    if (!m_batch.Initialize(m_device.Get(), m_context.Get(), m_spritePipeline)) {
        return false;
    }

    UpdateLetterbox();
    LogInfo("RenderDevice initialized (%dx%d, scale %d, internal %dx%d)",
            m_windowWidth, m_windowHeight, m_scale, INTERNAL_WIDTH,
            INTERNAL_HEIGHT);
    return true;
}

bool RenderDevice::CreateBackBufferViews()
{
    if (FAILED(m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                      reinterpret_cast<void**>(
                                          m_backBuffer.GetAddressOf())))) {
        LogError("Failed to get swap chain back buffer");
        return false;
    }
    if (FAILED(m_device->CreateRenderTargetView(m_backBuffer.Get(), nullptr,
                                                m_backBufferRTV.GetAddressOf()))) {
        LogError("Failed to create back buffer RTV");
        return false;
    }
    return true;
}

bool RenderDevice::BuildScenePipeline()
{
    // 阻塞版：无头工具与 `animateBoot=false` 的路径直接跑完。
    if (m_sceneReady) {
        return true;
    }
    StartScenePipelineCompile();
    return TryFinishScenePipeline();
}

void RenderDevice::StartScenePipelineCompile()
{
    if (m_sceneCompileStarted || m_sceneReady) {
        return;
    }
    m_sceneCompileStarted = true;
    m_sceneCompileResult = 0;
    m_sceneCompileThread = std::thread([this]() {
        ComPtr<ID3DBlob> vs;
        ComPtr<ID3DBlob> ps;
        // 后台线程只做纯 CPU 的编译，不碰任何 D3D 对象。
        const bool ok =
            SUCCEEDED(CompileShader(SCENE_SHADER, "VSMain", "vs_5_0", vs)) &&
            SUCCEEDED(CompileShader(SCENE_SHADER, "PSMain", "ps_5_0", ps));
        if (ok) {
            m_sceneVSBlob = std::move(vs);
            m_scenePSBlob = std::move(ps);
            m_sceneCompileResult = 1;
        } else {
            m_sceneCompileResult = -1;
        }
    });
}

bool RenderDevice::TryFinishScenePipeline()
{
    if (m_sceneReady) {
        return true;
    }
    if (!m_sceneCompileStarted) {
        return false;
    }
    if (m_sceneCompileResult.load() == 0) {
        return false;   // 还在编译，下一帧再看
    }
    if (m_sceneCompileThread.joinable()) {
        m_sceneCompileThread.join();
    }
    if (m_sceneCompileResult.load() < 0 || m_sceneVSBlob == nullptr ||
        m_scenePSBlob == nullptr) {
        LogError("Scene shader compilation failed");
        return false;
    }

    Clock compileClock;
    if (FAILED(m_device->CreateVertexShader(m_sceneVSBlob->GetBufferPointer(),
                                            m_sceneVSBlob->GetBufferSize(),
                                            nullptr,
                                            m_sceneVS.GetAddressOf())) ||
        FAILED(m_device->CreatePixelShader(m_scenePSBlob->GetBufferPointer(),
                                           m_scenePSBlob->GetBufferSize(),
                                           nullptr,
                                           m_scenePS.GetAddressOf()))) {
        return false;
    }

    // 偏移必须与 `MeshVertex` 的内存布局严格一致：
    // position(12) normal(12) color(16) pattern(4) material(4) uv(8) = 56 字节。
    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32_FLOAT, 0, 40,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32_FLOAT, 0, 44,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 2, DXGI_FORMAT_R32G32_FLOAT, 0, 48,
         D3D11_INPUT_PER_VERTEX_DATA, 0}};
    if (FAILED(m_device->CreateInputLayout(layout, 6,
                                           m_sceneVSBlob->GetBufferPointer(),
                                           m_sceneVSBlob->GetBufferSize(),
                                           m_sceneLayout.GetAddressOf()))) {
        LogError("CreateInputLayout (scene) failed");
        return false;
    }

    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    cbDesc.ByteWidth = sizeof(FrameConstants);
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr,
                                      m_frameCB.GetAddressOf()))) {
        return false;
    }
    cbDesc.ByteWidth = sizeof(ObjectConstants);
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr,
                                      m_objectCB.GetAddressOf()))) {
        return false;
    }
    cbDesc.ByteWidth = sizeof(MaterialConstants);
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr,
                                      m_materialCB.GetAddressOf()))) {
        return false;
    }
    m_materialDirty = true;
    m_sceneReady = true;
    m_sceneVSBlob.Reset();
    m_scenePSBlob.Reset();
    LogInfo("Scene pipeline ready (objects in %.0f ms)",
            compileClock.TotalSeconds() * 1000.0);
    return true;
}

bool RenderDevice::CreateShaders()
{
    // 只编译轻量的后处理与精灵管线：它们是加载界面所需的最小集合。
    // 场景着色器很重（几秒），交给 BuildScenePipeline 在启动分帧里做。
    Clock compileClock;

    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    ComPtr<ID3DBlob> postVS;
    ComPtr<ID3DBlob> postPS;
    if (FAILED(CompileShader(POST_SHADER, "VSMain", "vs_5_0", postVS)) ||
        FAILED(CompileShader(POST_SHADER, "PSMain", "ps_5_0", postPS))) {
        return false;
    }
    if (FAILED(m_device->CreateVertexShader(postVS->GetBufferPointer(),
                                            postVS->GetBufferSize(), nullptr,
                                            m_postVS.GetAddressOf())) ||
        FAILED(m_device->CreatePixelShader(postPS->GetBufferPointer(),
                                           postPS->GetBufferSize(), nullptr,
                                           m_postPS.GetAddressOf()))) {
        return false;
    }
    cbDesc.ByteWidth = sizeof(PostConstants);
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr,
                                      m_postCB.GetAddressOf()))) {
        return false;
    }
    // 2D 精灵管线复用 sprite 着色器。
    ComPtr<ID3DBlob> spriteVS;
    ComPtr<ID3DBlob> spritePS;
    if (FAILED(CompileShader(SPRITE_SHADER, "VSMain", "vs_5_0", spriteVS)) ||
        FAILED(CompileShader(SPRITE_SHADER, "PSMain", "ps_5_0", spritePS))) {
        return false;
    }
    ComPtr<ID3D11VertexShader> spriteVertex;
    ComPtr<ID3D11PixelShader> spritePixel;
    if (FAILED(m_device->CreateVertexShader(spriteVS->GetBufferPointer(),
                                            spriteVS->GetBufferSize(), nullptr,
                                            spriteVertex.GetAddressOf())) ||
        FAILED(m_device->CreatePixelShader(spritePS->GetBufferPointer(),
                                           spritePS->GetBufferSize(), nullptr,
                                           spritePixel.GetAddressOf()))) {
        return false;
    }
    const D3D11_INPUT_ELEMENT_DESC spriteLayout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16,
         D3D11_INPUT_PER_VERTEX_DATA, 0}};
    ComPtr<ID3D11InputLayout> spriteLayoutObject;
    if (FAILED(m_device->CreateInputLayout(
            spriteLayout, 3, spriteVS->GetBufferPointer(),
            spriteVS->GetBufferSize(), spriteLayoutObject.GetAddressOf()))) {
        return false;
    }

    D3D11_BUFFER_DESC spriteCB = {};
    spriteCB.Usage = D3D11_USAGE_DYNAMIC;
    spriteCB.ByteWidth = 64;
    spriteCB.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    spriteCB.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ComPtr<ID3D11Buffer> spriteConstant;
    if (FAILED(m_device->CreateBuffer(&spriteCB, nullptr,
                                      spriteConstant.GetAddressOf()))) {
        return false;
    }

    m_spritePipeline.vertexShader = spriteVertex.Get();
    m_spritePipeline.pixelShader = spritePixel.Get();
    m_spritePipeline.inputLayout = spriteLayoutObject.Get();
    m_spritePipeline.constantBuffer = spriteConstant.Get();

    // SpriteBatch 只保存裸指针，因此由设备持有这些对象。
    m_spriteVertexShader.Attach(spriteVertex.Detach());
    m_spritePixelShader.Attach(spritePixel.Detach());
    m_spriteLayout.Attach(spriteLayoutObject.Detach());
    m_spriteConstantBuffer.Attach(spriteConstant.Detach());
    LogInfo("Sprite/post pipelines compiled in %.0f ms",
            compileClock.TotalSeconds() * 1000.0);
    return true;
}

bool RenderDevice::CreateStates()
{
    D3D11_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(m_device->CreateSamplerState(&samplerDesc,
                                            m_pointSampler.GetAddressOf()))) {
        return false;
    }
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    if (FAILED(m_device->CreateSamplerState(&samplerDesc,
                                            m_linearSampler.GetAddressOf()))) {
        return false;
    }

    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(m_device->CreateBlendState(&blendDesc,
                                          m_alphaBlend.GetAddressOf()))) {
        return false;
    }
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    if (FAILED(m_device->CreateBlendState(&blendDesc,
                                          m_additiveBlend.GetAddressOf()))) {
        return false;
    }

    D3D11_DEPTH_STENCIL_DESC depthDesc = {};
    depthDesc.DepthEnable = TRUE;
    depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depthDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    if (FAILED(m_device->CreateDepthStencilState(
            &depthDesc, m_depthState.GetAddressOf()))) {
        return false;
    }

    D3D11_DEPTH_STENCIL_DESC noDepthDesc = {};
    noDepthDesc.DepthEnable = FALSE;
    noDepthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    noDepthDesc.DepthFunc = D3D11_COMPARISON_ALWAYS;
    noDepthDesc.StencilEnable = FALSE;
    if (FAILED(m_device->CreateDepthStencilState(
            &noDepthDesc, m_depthDisabled.GetAddressOf()))) {
        return false;
    }

    // 透明物体：测试深度但不写深度，避免后面的玻璃被自己的面片遮挡。
    D3D11_DEPTH_STENCIL_DESC readOnlyDesc = {};
    readOnlyDesc.DepthEnable = TRUE;
    readOnlyDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    readOnlyDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    readOnlyDesc.StencilEnable = FALSE;
    if (FAILED(m_device->CreateDepthStencilState(
            &readOnlyDesc, m_depthReadOnly.GetAddressOf()))) {
        return false;
    }

    D3D11_RASTERIZER_DESC rasterDesc = {};
    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.CullMode = D3D11_CULL_BACK;
    rasterDesc.DepthClipEnable = TRUE;
    rasterDesc.MultisampleEnable = FALSE;
    if (FAILED(m_device->CreateRasterizerState(&rasterDesc,
                                               m_rasterizer.GetAddressOf()))) {
        return false;
    }
    rasterDesc.CullMode = D3D11_CULL_NONE;
    if (FAILED(m_device->CreateRasterizerState(
            &rasterDesc, m_rasterizerNoCull.GetAddressOf()))) {
        return false;
    }

    m_spritePipeline.pointSampler = m_pointSampler.Get();
    m_spritePipeline.linearSampler = m_linearSampler.Get();
    m_spritePipeline.alphaBlend = m_alphaBlend.Get();
    m_spritePipeline.additiveBlend = m_additiveBlend.Get();
    m_spritePipeline.rasterizer = m_rasterizerNoCull.Get();
    m_spritePipeline.depthDisabled = m_depthDisabled.Get();
    return true;
}

bool RenderDevice::CreateInternalTargets()
{
    // 3D 直接按窗口像素渲染，不再放大低分辨率图像，因此细节不会被拉糊。
    int width = m_windowWidth > 0 ? m_windowWidth : WINDOW_WIDTH;
    int height = m_windowHeight > 0 ? m_windowHeight : WINDOW_HEIGHT;
    width = std::max(320, std::min(width, 4096));
    height = std::max(180, std::min(height, 4096));
    return CreateRenderTarget(width, height, true, m_internal);
}

bool RenderDevice::CreateRenderTarget(int width, int height, bool withDepth,
                                      RenderTarget& target)
{
    target = RenderTarget();
    if (m_device == nullptr || width <= 0 || height <= 0) {
        return false;
    }
    target.width = width;
    target.height = height;

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = static_cast<UINT>(width);
    desc.Height = static_cast<UINT>(height);
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(m_device->CreateTexture2D(&desc, nullptr,
                                         target.colorTexture.GetAddressOf()))) {
        LogError("CreateTexture2D (color) failed");
        return false;
    }
    if (FAILED(m_device->CreateRenderTargetView(
            target.colorTexture.Get(), nullptr, target.rtv.GetAddressOf()))) {
        LogError("CreateRenderTargetView failed");
        return false;
    }
    if (FAILED(m_device->CreateShaderResourceView(
            target.colorTexture.Get(), nullptr, target.srv.GetAddressOf()))) {
        LogError("CreateShaderResourceView failed");
        return false;
    }
    if (!target.colorView.Attach(m_device.Get(), target.colorTexture.Get(),
                                 "ColorTarget")) {
        LogError("Texture::Attach failed");
        return false;
    }

    if (withDepth) {
        D3D11_TEXTURE2D_DESC depthDesc = {};
        depthDesc.Width = static_cast<UINT>(width);
        depthDesc.Height = static_cast<UINT>(height);
        depthDesc.MipLevels = 1;
        depthDesc.ArraySize = 1;
        depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depthDesc.SampleDesc.Count = 1;
        depthDesc.Usage = D3D11_USAGE_DEFAULT;
        depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        if (FAILED(m_device->CreateTexture2D(
                &depthDesc, nullptr, target.depthTexture.GetAddressOf()))) {
            LogError("CreateTexture2D (depth) failed");
            return false;
        }
        if (FAILED(m_device->CreateDepthStencilView(
                target.depthTexture.Get(), nullptr, target.dsv.GetAddressOf()))) {
            LogError("CreateDepthStencilView failed");
            return false;
        }
    }
    return true;
}

void RenderDevice::BeginRenderTarget(RenderTarget& target, const Color& clearColor)
{
    m_currentTarget = &target;
    ID3D11RenderTargetView* rtv = target.rtv.Get();
    m_context->OMSetRenderTargets(1, &rtv, target.dsv.Get());
    D3D11_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(target.width);
    viewport.Height = static_cast<float>(target.height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &viewport);
    const float clear[4] = {clearColor.r, clearColor.g, clearColor.b, clearColor.a};
    m_context->ClearRenderTargetView(target.rtv.Get(), clear);
    if (target.dsv) {
        m_context->ClearDepthStencilView(target.dsv.Get(),
                                         D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
                                         1.0f, 0);
    }
}

void RenderDevice::BeginInternalTarget()
{
    BeginRenderTarget(m_internal, m_frame.fogColor);
}



void RenderDevice::BeginFrame(const Color& fogColor)
{
    m_overlayStarted = false;
    m_frame.fogColor = fogColor;
    BeginRenderTarget(m_internal, fogColor);
}

void RenderDevice::BeginOverlay()
{
    if (m_context == nullptr) {
        return;
    }
    m_overlayStarted = true;

    const float clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    D3D11_VIEWPORT viewport = {};
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    if (m_capturing) {
        EnsureCaptureTarget();
        if (!m_capture.rtv) {
            return;
        }
        m_context->ClearRenderTargetView(m_capture.rtv.Get(), clear);
        RunPostPass(m_capture.rtv.Get(), 0, 0, m_capture.width, m_capture.height);
        viewport.Width = static_cast<float>(m_capture.width);
        viewport.Height = static_cast<float>(m_capture.height);
        const float sx = static_cast<float>(m_capture.width) /
                         static_cast<float>(UI_WIDTH);
        const float sy = static_cast<float>(m_capture.height) /
                         static_cast<float>(UI_HEIGHT);
        m_overlayScale = std::min(sx, sy);
        m_overlayOffset = Vec2((static_cast<float>(m_capture.width) -
                                static_cast<float>(UI_WIDTH) * m_overlayScale) *
                                   0.5f,
                               (static_cast<float>(m_capture.height) -
                                static_cast<float>(UI_HEIGHT) * m_overlayScale) *
                                   0.5f);
        m_overlayTarget = Vec2(static_cast<float>(m_capture.width),
                               static_cast<float>(m_capture.height));
    } else {
        m_context->ClearRenderTargetView(m_backBufferRTV.Get(), clear);
        // 后处理与 3D 目标 1:1 输出，铺满整个窗口。
        RunPostPass(m_backBufferRTV.Get(), 0, 0, m_windowWidth,
                    m_windowHeight);
        viewport.Width = static_cast<float>(m_windowWidth);
        viewport.Height = static_cast<float>(m_windowHeight);
        // UI 保持 16:9 比例居中，不随窗口拉伸。
        const float sx = static_cast<float>(m_windowWidth) /
                         static_cast<float>(UI_WIDTH);
        const float sy = static_cast<float>(m_windowHeight) /
                         static_cast<float>(UI_HEIGHT);
        m_overlayScale = std::min(sx, sy);
        m_overlayOffset = Vec2((static_cast<float>(m_windowWidth) -
                                static_cast<float>(UI_WIDTH) * m_overlayScale) *
                                   0.5f,
                               (static_cast<float>(m_windowHeight) -
                                static_cast<float>(UI_HEIGHT) * m_overlayScale) *
                                   0.5f);
        m_overlayTarget = Vec2(static_cast<float>(m_windowWidth),
                               static_cast<float>(m_windowHeight));
    }

    m_context->RSSetViewports(1, &viewport);
    // UI 不参与深度测试，使用不裁面的光栅并保持普通 Alpha 混合。
    m_context->OMSetDepthStencilState(nullptr, 0);
    m_context->RSSetState(m_rasterizerNoCull.Get());
    const float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    m_context->OMSetBlendState(m_alphaBlend.Get(), blendFactor, 0xFFFFFFFF);
    m_depthEnabled = false;
    m_currentTarget = nullptr;
}

void RenderDevice::SetMaterialTable(const MaterialTable& table)
{
    m_materials = table;
    m_materialDirty = true;
}

void RenderDevice::UploadMaterials()
{
    if (m_materialCB == nullptr) {
        return;
    }
    MaterialConstants constants = {};
    for (int i = 0; i < MAX_SURFACE_MATERIALS; ++i) {
        const SurfaceMaterialDef& def = m_materials.At(i);
        constants.a[i][0] = def.power;
        constants.a[i][1] = def.specular;
        constants.a[i][2] = def.metalness;
        constants.a[i][3] = def.diffuse;
        constants.b[i][0] = def.env;
    }
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (SUCCEEDED(m_context->Map(m_materialCB.Get(), 0,
                                 D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        std::memcpy(mapped.pData, &constants, sizeof(constants));
        m_context->Unmap(m_materialCB.Get(), 0);
    }
    m_materialDirty = false;
}

void RenderDevice::BeginScene3D(const SceneFrame& frame)
{
    // 场景着色器还没编完时（启动加载阶段）不画 3D，只让 2D 层工作。
    if (!m_sceneReady) {
        return;
    }
    if (m_materialDirty) {
        UploadMaterials();
    }
    m_frame = frame;
    RenderTarget& target = m_currentTarget != nullptr ? *m_currentTarget
                                                      : m_internal;
    ID3D11RenderTargetView* rtv = target.rtv.Get();
    m_context->OMSetRenderTargets(1, &rtv, target.dsv.Get());

    D3D11_VIEWPORT viewport = {};
    viewport.Width = static_cast<float>(target.width);
    viewport.Height = static_cast<float>(target.height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &viewport);

    FrameConstants constants = {};
    std::memcpy(constants.viewProj, frame.viewProjection.m, sizeof(float) * 16);
    constants.cameraPos[0] = frame.cameraPosition.x;
    constants.cameraPos[1] = frame.cameraPosition.y;
    constants.cameraPos[2] = frame.cameraPosition.z;
    constants.cameraPos[3] = 1.0f;
    constants.ambient[0] = frame.ambient.r;
    constants.ambient[1] = frame.ambient.g;
    constants.ambient[2] = frame.ambient.b;
    constants.ambient[3] = frame.ambient.a;
    constants.fogColor[0] = frame.fogColor.r;
    constants.fogColor[1] = frame.fogColor.g;
    constants.fogColor[2] = frame.fogColor.b;
    constants.fogColor[3] = frame.fogColor.a;
    constants.fogParams[0] = frame.fogNear;
    constants.fogParams[1] = frame.fogFar;
    constants.fogParams[2] = frame.fogDensity;
    constants.fogParams[3] = frame.time;

    const int lightCount = ClampInt(frame.lightCount, 0, MAX_POINT_LIGHTS);
    for (int i = 0; i < lightCount; ++i) {
        const PointLight& light = frame.lights[i];
        constants.lightPosRange[i * 4 + 0] = light.position.x;
        constants.lightPosRange[i * 4 + 1] = light.position.y;
        constants.lightPosRange[i * 4 + 2] = light.position.z;
        constants.lightPosRange[i * 4 + 3] = light.range;
        constants.lightColorIntensity[i * 4 + 0] = light.color.r;
        constants.lightColorIntensity[i * 4 + 1] = light.color.g;
        constants.lightColorIntensity[i * 4 + 2] = light.color.b;
        constants.lightColorIntensity[i * 4 + 3] = light.intensity;
    }
    constants.lightCount[0] = static_cast<float>(lightCount);

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (SUCCEEDED(m_context->Map(m_frameCB.Get(), 0, D3D11_MAP_WRITE_DISCARD,
                                 0, &mapped))) {
        std::memcpy(mapped.pData, &constants, sizeof(constants));
        m_context->Unmap(m_frameCB.Get(), 0);
    }

    m_context->IASetInputLayout(m_sceneLayout.Get());
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->VSSetShader(m_sceneVS.Get(), nullptr, 0);
    m_context->PSSetShader(m_scenePS.Get(), nullptr, 0);
    ID3D11Buffer* frameBuffer = m_frameCB.Get();
    m_context->VSSetConstantBuffers(0, 1, &frameBuffer);
    m_context->PSSetConstantBuffers(0, 1, &frameBuffer);
    ID3D11Buffer* objectBuffer = m_objectCB.Get();
    m_context->VSSetConstantBuffers(1, 1, &objectBuffer);
    m_context->PSSetConstantBuffers(1, 1, &objectBuffer);
    // b2 是材质表：只有像素着色器需要它（按顶点 material 编号查表）。
    if (m_materialCB != nullptr) {
        ID3D11Buffer* materialBuffer = m_materialCB.Get();
        m_context->PSSetConstantBuffers(2, 1, &materialBuffer);
    }

    ID3D11SamplerState* sampler = m_pointSampler.Get();
    m_context->PSSetSamplers(0, 1, &sampler);
    m_context->OMSetDepthStencilState(m_depthState.Get(), 0);
    m_context->RSSetState(m_rasterizerNoCull.Get());
    const float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    m_context->OMSetBlendState(m_alphaBlend.Get(), blendFactor, 0xFFFFFFFF);
    m_depthEnabled = true;
}

void RenderDevice::DrawMesh(const Mesh& mesh, const Mat4& world,
                            const Color& tint, const Color& emission,
                            bool alphaBlend)
{
    if (!m_sceneVS || mesh.parts.empty()) {
        return;
    }
    if (alphaBlend) {
        const float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        m_context->OMSetBlendState(m_alphaBlend.Get(), blendFactor, 0xFFFFFFFF);
        m_context->OMSetDepthStencilState(m_depthReadOnly.Get(), 0);
    }
    for (const MeshPart& part : mesh.parts) {
        DrawMeshPart(part, world, tint, emission);
    }
    if (alphaBlend) {
        m_context->OMSetDepthStencilState(m_depthState.Get(), 0);
    }
}

void RenderDevice::DrawMeshPart(const MeshPart& part, const Mat4& world,
                                const Color& tint, const Color& emission)
{
    if (part.vertexBuffer == nullptr || part.indexBuffer == nullptr ||
        part.indexCount == 0) {
        return;
    }
    ObjectConstants constants = {};
    std::memcpy(constants.world, world.m, sizeof(float) * 16);
    constants.tint[0] = tint.r;
    constants.tint[1] = tint.g;
    constants.tint[2] = tint.b;
    constants.tint[3] = tint.a;
    constants.emission[0] = emission.r;
    constants.emission[1] = emission.g;
    constants.emission[2] = emission.b;
    constants.emission[3] = emission.a;

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (SUCCEEDED(m_context->Map(m_objectCB.Get(), 0, D3D11_MAP_WRITE_DISCARD,
                                 0, &mapped))) {
        std::memcpy(mapped.pData, &constants, sizeof(constants));
        m_context->Unmap(m_objectCB.Get(), 0);
    }

    const UINT stride = sizeof(MeshVertex);
    const UINT offset = 0;
    ID3D11Buffer* vertexBuffer = part.vertexBuffer.Get();
    m_context->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
    m_context->IASetIndexBuffer(part.indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
    m_context->DrawIndexed(part.indexCount, 0, 0);
}

void RenderDevice::EndScene3D()
{
    // 2D 覆盖层不参与深度测试，并把混合恢复为普通 Alpha。
    m_context->OMSetDepthStencilState(nullptr, 0);
    m_context->RSSetState(m_rasterizerNoCull.Get());
    const float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    m_context->OMSetBlendState(m_alphaBlend.Get(), blendFactor, 0xFFFFFFFF);
    m_depthEnabled = false;
}

void RenderDevice::SetPostParams(float time, float damage, float fade,
                                 float glitch)
{
    m_postTime = time;
    m_postDamage = Clamp(damage, 0.0f, 1.0f);
    m_postFade = Clamp(fade, 0.0f, 1.0f);
    m_postGlitch = Clamp(glitch, 0.0f, 1.0f);
}

bool RenderDevice::RunPostPass(ID3D11RenderTargetView* target, int vpX, int vpY,
                               int vpW, int vpH)
{
    if (target == nullptr || !m_internal.srv) {
        return false;
    }
    ID3D11RenderTargetView* rtv = target;
    m_context->OMSetRenderTargets(1, &rtv, nullptr);
    D3D11_VIEWPORT viewport = {};
    viewport.TopLeftX = static_cast<float>(vpX);
    viewport.TopLeftY = static_cast<float>(vpY);
    viewport.Width = static_cast<float>(vpW);
    viewport.Height = static_cast<float>(vpH);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &viewport);

    PostConstants constants = {};
    constants.resolution[0] = static_cast<float>(m_internal.width);
    constants.resolution[1] = static_cast<float>(m_internal.height);
    // 后处理的抖动/扇描线按“逻辑像素”而非物理像素计算，
    // 否则高分辨率下会变成细碎噪点而不是美术风格。
    constants.resolution[2] = std::max(1.0f, PixelScale());
    constants.resolution[3] = 0.0f;
    constants.params[0] = m_postTime;
    constants.params[1] = m_postDamage;
    constants.params[2] = m_postFade;
    constants.params[3] = m_postGlitch;

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (SUCCEEDED(m_context->Map(m_postCB.Get(), 0, D3D11_MAP_WRITE_DISCARD,
                                 0, &mapped))) {
        std::memcpy(mapped.pData, &constants, sizeof(constants));
        m_context->Unmap(m_postCB.Get(), 0);
    }

    m_context->IASetInputLayout(nullptr);
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->VSSetShader(m_postVS.Get(), nullptr, 0);
    m_context->PSSetShader(m_postPS.Get(), nullptr, 0);
    ID3D11Buffer* postBuffer = m_postCB.Get();
    m_context->PSSetConstantBuffers(0, 1, &postBuffer);

    ID3D11ShaderResourceView* srv = m_internal.srv.Get();
    m_context->PSSetShaderResources(0, 1, &srv);
    ID3D11SamplerState* sampler = m_pointSampler.Get();
    m_context->PSSetSamplers(0, 1, &sampler);
    m_context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    m_context->OMSetDepthStencilState(nullptr, 0);
    m_context->Draw(3, 0);

    ID3D11ShaderResourceView* nullSrv = nullptr;
    m_context->PSSetShaderResources(0, 1, &nullSrv);
    return true;
}

void RenderDevice::Present(bool vsync)
{
    if (m_swapChain == nullptr || m_capturing) {
        return;
    }
    // 如果调用方没有显式开始覆盖层，这里补一次，避免呈现黑屏。
    if (!m_overlayStarted) {
        BeginOverlay();
    }
    m_swapChain->Present(vsync ? 1 : 0, 0);
}

bool RenderDevice::CaptureOffscreen(const std::string& path)
{
    // 截图目标已由 BeginOverlay 写入（包含后处理与 UI），这里只负责读回。
    if (!m_capturing || !m_capture.rtv) {
        return false;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    m_capture.colorTexture->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;

    ComPtr<ID3D11Texture2D> staging;
    if (FAILED(m_device->CreateTexture2D(&desc, nullptr,
                                         staging.GetAddressOf()))) {
        return false;
    }
    m_context->CopyResource(staging.Get(), m_capture.colorTexture.Get());
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (FAILED(m_context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped))) {
        return false;
    }
    const int w = static_cast<int>(desc.Width);
    const int h = static_cast<int>(desc.Height);
    std::vector<uint8_t> pixels(static_cast<size_t>(w) * h * 4);
    for (int y = 0; y < h; ++y) {
        std::memcpy(pixels.data() + static_cast<size_t>(y) * w * 4,
                    static_cast<const uint8_t*>(mapped.pData) +
                        static_cast<size_t>(y) * mapped.RowPitch,
                    static_cast<size_t>(w) * 4);
    }
    m_context->Unmap(staging.Get(), 0);
    return WriteBmp(path, pixels.data(), w, h, w * 4);
}

void RenderDevice::EnsureCaptureTarget()
{
    const int width = std::max(320, std::min(m_windowWidth, 4096));
    const int height = std::max(180, std::min(m_windowHeight, 4096));
    if (m_capture.rtv != nullptr && m_capture.width == width &&
        m_capture.height == height) {
        return;
    }
    CreateRenderTarget(width, height, false, m_capture);
}

bool RenderDevice::CreateTexture(const uint8_t* bgra, int width, int height,
                                 const char* debugName, Texture& texture)
{
    return texture.Create(m_device.Get(), bgra, width, height, false, debugName);
}

bool RenderDevice::Resize(int width, int height)
{
    if (m_swapChain == nullptr || width <= 0 || height <= 0) {
        return false;
    }
    if (width == m_windowWidth && height == m_windowHeight) {
        return true;
    }
    m_windowWidth = width;
    m_windowHeight = height;
    // 内部目标会被重建，先断开可能存在的悬空引用。
    m_currentTarget = nullptr;
    m_backBufferRTV.Reset();
    m_backBuffer.Reset();
    if (FAILED(m_swapChain->ResizeBuffers(0, static_cast<UINT>(width),
                                          static_cast<UINT>(height),
                                          DXGI_FORMAT_UNKNOWN, 0))) {
        LogError("ResizeBuffers failed");
        return false;
    }
    if (!CreateBackBufferViews()) {
        return false;
    }
    if (!CreateInternalTargets()) {
        return false;
    }
    UpdateLetterbox();
    return true;
}

void RenderDevice::UpdateLetterbox()
{
    // 截图目标仍按整数倍放大，保证像素对齐。
    const int scaleX = m_windowWidth / INTERNAL_WIDTH;
    const int scaleY = m_windowHeight / INTERNAL_HEIGHT;
    m_scale = scaleX < scaleY ? scaleX : scaleY;
    if (m_scale < 1) {
        m_scale = 1;
    }

    // 窗口按比例铺满：只在宽高比不一致时于单个方向留边，
    // 避免最大化/全屏后四周出现黑框。
    const float windowAspect =
        static_cast<float>(m_windowWidth) / static_cast<float>(m_windowHeight);
    const float internalAspect =
        static_cast<float>(INTERNAL_WIDTH) / static_cast<float>(INTERNAL_HEIGHT);
    float drawW = 0.0f;
    float drawH = 0.0f;
    if (windowAspect > internalAspect) {
        drawH = static_cast<float>(m_windowHeight);
        drawW = drawH * internalAspect;
    } else {
        drawW = static_cast<float>(m_windowWidth);
        drawH = drawW / internalAspect;
    }
    m_letterbox.x = (static_cast<float>(m_windowWidth) - drawW) * 0.5f;
    m_letterbox.y = (static_cast<float>(m_windowHeight) - drawH) * 0.5f;
    m_letterbox.w = drawW;
    m_letterbox.h = drawH;
}

Vec2 RenderDevice::ScreenToInternal(Vec2 screen) const
{
    const float scale = m_overlayScale;
    if (scale <= 0.0f) {
        return Vec2();
    }
    return Vec2((screen.x - m_overlayOffset.x) / scale,
                (screen.y - m_overlayOffset.y) / scale);
}

Vec2 RenderDevice::InternalToScreen(Vec2 internal) const
{
    const float scale = m_overlayScale;
    return Vec2(m_overlayOffset.x + internal.x * scale,
                m_overlayOffset.y + internal.y * scale);
}

bool RenderDevice::WriteBmp(const std::string& path, const uint8_t* bgra,
                            int width, int height, int pitch)
{
    if (bgra == nullptr || width <= 0 || height <= 0) {
        return false;
    }
    const int rowSize = ((width * 3) + 3) & ~3;
    const uint32_t imageSize = static_cast<uint32_t>(rowSize * height);
    const uint32_t fileSize = 54 + imageSize;

    std::ofstream file(path, std::ios::binary);
    if (!file) {
        LogError("Capture: cannot open %s", path.c_str());
        return false;
    }
    file.put('B');
    file.put('M');
    PushU32(file, fileSize);
    PushU16(file, 0);
    PushU16(file, 0);
    PushU32(file, 54);
    PushU32(file, 40);
    PushU32(file, static_cast<uint32_t>(width));
    PushU32(file, static_cast<uint32_t>(height));
    PushU16(file, 1);
    PushU16(file, 24);
    PushU32(file, 0);
    PushU32(file, imageSize);
    PushU32(file, 2835);
    PushU32(file, 2835);
    PushU32(file, 0);
    PushU32(file, 0);

    std::vector<uint8_t> row(static_cast<size_t>(rowSize), 0);
    for (int y = height - 1; y >= 0; --y) {
        const uint8_t* source = bgra + static_cast<size_t>(y) * pitch;
        for (int x = 0; x < width; ++x) {
            row[static_cast<size_t>(x) * 3 + 0] = source[x * 4 + 0];
            row[static_cast<size_t>(x) * 3 + 1] = source[x * 4 + 1];
            row[static_cast<size_t>(x) * 3 + 2] = source[x * 4 + 2];
        }
        file.write(reinterpret_cast<const char*>(row.data()), rowSize);
    }
    return file.good();
}

void RenderDevice::Shutdown()
{
    // 后台编译线程必须先收回来：std::thread 在被析构时如果仍然 joinable
    // 会直接 terminate（无头工具提前退出时就会踩到）。
    if (m_sceneCompileThread.joinable()) {
        m_sceneCompileThread.join();
    }
    m_sceneVSBlob.Reset();
    m_scenePSBlob.Reset();

    m_spriteConstantBuffer.Reset();
    m_spriteLayout.Reset();
    m_spritePixelShader.Reset();
    m_spriteVertexShader.Reset();
    m_whiteTexture.Reset();
    m_glowTexture.Reset();
    m_capture = RenderTarget();
    m_internal = RenderTarget();
    m_backBufferRTV.Reset();
    m_backBuffer.Reset();
    m_swapChain.Reset();
    m_rasterizerNoCull.Reset();
    m_rasterizer.Reset();
    m_depthState.Reset();
    m_depthDisabled.Reset();
    m_depthReadOnly.Reset();
    m_additiveBlend.Reset();
    m_alphaBlend.Reset();
    m_linearSampler.Reset();
    m_pointSampler.Reset();
    m_postCB.Reset();
    m_postPS.Reset();
    m_postVS.Reset();
    m_objectCB.Reset();
    m_frameCB.Reset();
    m_sceneLayout.Reset();
    m_scenePS.Reset();
    m_sceneVS.Reset();
    m_context.Reset();
    m_device.Reset();
}

} // namespace fc
