// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "fork/bloom.h"
#include <string>
#include <string_view>

namespace fork_bloom {
// Called only after gfx::program_kind identified an AGL bloom program
// by instruction hash. Match the translated registers as a second guard.
// As with the shadow twin, the sign of the texture scale selects a branch
// without changing the guest registers or the shader key on an F1 edit.
inline constexpr char kBox[] = R"glsl(
// The four original reads cover one rectangle. Integrate it before
// thresholding, including the fractional contributions of the edge texels.
// Keep each pair of adjacent texels in a single linear lookup.
vec2 forkBloomPair(float edge, float lo, float hi) {
    float a = max(0.0, min(edge+1.0,hi) - max(edge,lo));
    float b = max(0.0, min(edge+2.0,hi) - max(edge+1.0,lo));
    return vec2(edge + 0.5 + b/max(a+b,1e-7), a+b);
}
vec4 forkBloomBox(sampler2D tex, vec2 uv, vec2 halfUV) {
    vec2 size = vec2(textureSize(tex,0));
    vec2 mid = uv * size;
    vec2 halfSize = clamp(halfUV * size, vec2(0.5), vec2(32.0));
    vec2 lo = mid-halfSize, hi = mid+halfSize;
    vec2 first = floor(lo);
    ivec2 pairs = ivec2(ceil((hi-first)*0.5));
    vec4 total = vec4(0.0);
    for (int y=0; y<pairs.y; ++y) {
        vec2 py = forkBloomPair(first.y+float(y*2),lo.y,hi.y);
        for (int x=0; x<pairs.x; ++x) {
            vec2 px = forkBloomPair(first.x+float(x*2),lo.x,hi.x);
            total += textureLod(tex,vec2(px.x,py.x)/size,0.0)*(px.y*py.y);
        }
    }
    return total / (4.0*halfSize.x*halfSize.y);
}
)glsl";

inline constexpr char kFilter[] = R"glsl(
// Expanding AGL's seven paired samples gives the 13 coefficients of
// Pascal row 12 (apart from rounding in the game's vertex constants).
// Reconstruct that profile at every source texel, then pair adjacent
// samples. Handle a fractional centre or a non-integer scale per axis.
float forkBloomKernel(float distanceInGuestTexels) {
    const float k[8] = float[8](924.,792.,495.,220.,66.,12.,1.,0.);
    float t = min(abs(distanceInGuestTexels),7.0);
    int j = min(int(t),6);
    return mix(k[j],k[j+1],t-float(j));
}
vec4 forkBloomFilter(sampler2D tex, vec2 uv, vec2 axis, float guestStep) {
    float size = dot(vec2(textureSize(tex,0)),axis);
    float center = dot(uv,axis) * size - 0.5;
    float scale = clamp(abs(guestStep) * size,1.0,16.0);
    float extent = 7.0 * scale;
    int first = int(floor(center-extent))+1;
    int stop = int(ceil(center+extent));
    vec4 sum = vec4(0.);
    float norm = 0.;
    for (int i=first; i<stop; i+=2) {
        float dx = float(i)-center;
        float a = forkBloomKernel(dx/scale);
        float b = forkBloomKernel((dx+1.0)/scale);
        float weight = a+b;
        float offset = dx + b/max(weight,1e-7);
        sum += weight * textureLod(tex,uv+axis*(offset/size),0.0);
        norm += weight;
    }
    return sum/max(norm,1e-7);
}
)glsl";

inline constexpr char kExtractBody[] = R"glsl(
    vec2 mid = (R0f.xy+R0f.zw+R1f.xy+R1f.zw)*0.25;
    vec2 lo = min(min(R0f.xy,R0f.zw),min(R1f.xy,R1f.zw));
    vec2 hi = max(max(R0f.xy,R0f.zw),max(R1f.xy,R1f.zw));
    vec4 color = forkBloomBox(textureUnitPS0,mid,hi-lo);
    float mask = forkBloomBox(textureUnitPS1,mid,hi-lo).x;
    R2f = color; R3f = color; R5f = color; R7f = color;
    R4f.x = mask; R0f.x = mask; R6f.x = mask; R1f.x = mask;
)glsl";

inline Stage rewrite(std::string& src, bool extract) {
    const auto entry = src.find("void main(");
    if (entry == std::string::npos || src.find("forkBloom") != std::string::npos ||
        src.find("uniform sampler2D textureUnitPS0;") == std::string::npos ||
        src.find("uf_tex0Scale") == std::string::npos) return Unknown;
    const auto first = src.find(extract ? "R2f.xyzw = (wwhdGuestSample(" : "R3f.xyzw = (texture(", entry);
    if (first == std::string::npos) return Unknown;
    const auto last = src.find(extract ? "R1f.x = (wwhdGuestSample(" : "R2f.xyzw = (texture(", first);
    const auto end = src.find(';', last);
    if (last == std::string::npos || end == std::string::npos) return Unknown;
    const auto fetches = std::string_view(src).substr(first, end+1-first);
    // Ensure the branch writes exactly the registers the stock ALU reads.
    const auto matches = [&](const char* names) {
        size_t pos = 0;
        for (const char* p=names; *p; ++p) {
            const bool mask = extract && (*p=='4' || *p=='0' || *p=='6' || *p=='1');
            const std::string prefix = std::string("R") + *p + (mask ? "f.x" : "f.xyzw") +
                (extract ? " = (wwhdGuestSample(" : " = (texture(") + (mask ? "textureUnitPS1," : "textureUnitPS0,");
            pos = fetches.find_first_not_of(" \t\r\n",pos);
            if (pos == std::string_view::npos || fetches.substr(pos,prefix.size()) != prefix) return false;
            pos = fetches.find(';',pos);
            if (pos == std::string_view::npos) return false;
            ++pos;
        }
        return pos == fetches.size();
    };
    Stage stage = Extract;
    std::string body;
    if (extract) {
        if (!matches("23405671") || src.find("uniform sampler2D textureUnitPS1;") == std::string::npos) return Unknown;
        body = kExtractBody;
    } else {
        if (!matches("3456012")) return Unknown;
        const bool x = fetches.find("vec2(R0f.w,R0f.x)") != std::string_view::npos;
        const bool y = fetches.find("vec2(R0f.x,R0f.w)") != std::string_view::npos;
        if (x == y) return Unknown;
        stage = x ? Horizontal : Vertical;
        // R2.yz are the outer +/-5.0769 taps. Derive the UV step from
        // this pass, including sub-viewports and odd-sized levels.
        body = x ? "    vec4 glow = forkBloomFilter(textureUnitPS0,R0f.wx,vec2(1.,0.),"
                 : "    vec4 glow = forkBloomFilter(textureUnitPS0,R0f.xw,vec2(0.,1.),";
        body += "(R2f.y-R2f.z)/(2.0*5.0769));\n"
                "    R3f=glow; R4f=glow; R5f=glow; R6f=glow; R0f=glow; R1f=glow; R2f=glow;\n";
    }
    // Both original weighted sums have unit gain. Preserve the entire
    // brightness equation, alpha, register remap and finite output guard.
    src.insert(end+1,"\n}\n");
    src.insert(first,"if (uf_tex0Scale.x < 0.0) {\n"+body+"} else {\n");
    src.insert(entry,extract ? kBox : kFilter);
    return stage;
}
} // namespace fork_bloom
