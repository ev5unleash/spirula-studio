// Shared mask sampling and ordered separable convolution, also used by SSIM.
#ifndef SS_MASKED_BLUR_COMMON
#define SS_MASKED_BLUR_COMMON
#include "rgb_format.slang"

// Exact uint32 multiplication without requiring shaderInt64.
[ForceInline]
uint2 _masked_blur_product(uint a, uint b) {
    uint lo = (a & 65535u) * (b & 65535u);
    uint mid = (a >> 16) * (b & 65535u) + (lo >> 16);
    uint carry = (a & 65535u) * (b >> 16) + (mid & 65535u);
    return uint2((carry << 16) | (lo & 65535u),
                 (a >> 16) * (b >> 16) + (mid >> 16) + (carry >> 16));
}

[ForceInline]
bool _masked_blur_less(uint2 a, uint2 b) {
    return a.y < b.y || (a.y == b.y && a.x < b.x);
}

[ForceInline]
int _masked_blur_nearest(int x, int source_size, int dest_size) {
    // floor((2*x+1)*source_size/(2*dest_size)). A floating quotient alone
    // can round below an integer centre boundary (e.g. 14/7), changing masks.
    uint denominator = 2u * uint(dest_size);
    uint2 numerator = _masked_blur_product(2u * uint(x) + 1u, uint(source_size));
    if (numerator.y == 0u) return int(numerator.x / denominator);
    uint sample = min(uint((float(x) + 0.5f) * float(source_size) / float(dest_size)),
                      uint(source_size - 1));
    // Correct the estimate with exact products when the numerator exceeds uint32.
    while (sample > 0u &&
           _masked_blur_less(numerator, _masked_blur_product(sample, denominator)))
        --sample;
    while (sample < uint(source_size - 1) &&
           !_masked_blur_less(numerator, _masked_blur_product(sample + 1u, denominator)))
        ++sample;
    return int(sample);
}

[ForceInline]
bool masked_blur_mask_at(uint* masks, int Bm, int Hm, int Wm, int H, int W,
                         int b, int y, int x) {
    if (uint(b) >= uint(Bm)) return true;
    if (uint(x) >= uint(W) || uint(y) >= uint(H)) return true;
    int xs = x, ys = y;
    if (Wm != W) xs = _masked_blur_nearest(x, Wm, W);
    if (Hm != H) ys = _masked_blur_nearest(y, Hm, H);
    uint idx = (uint(b) * uint(Hm) + uint(ys)) * uint(Wm) + uint(xs);
    return u8_load(masks, idx) != 0u;
}

interface IMaskedBlurLine {
    float4 load(int d);
    float weight(int d);
}

// Keep the SSIM tolerance pass's accumulation order and exact float4 arithmetic.
[ForceInline]
float4 masked_blur_sum<L : IMaskedBlurLine, let MAX_RADIUS : int>(L line, int radius) {
    float4 a = float4(0.0f);
    [ForceUnroll]
    for (int d = -MAX_RADIUS; d <= MAX_RADIUS; d++) {
        if (abs(d) > radius) continue;
        a += line.weight(abs(d)) * line.load(d);
    }
    return a;
}
#endif

#ifndef SS_MASKED_BLUR_SHARED_ONLY
#include "atomic_float.slang"
struct ObservationTapParams {
    float* u;
    int* rows;
    float* downscales;
    float* taps;
    float* dtaps;
    uint B, radius, u_count, wgs_per_row;
    float max_variance;
};

[shader("compute")]
[numthreads(256, 1, 1)]
void observation_taps(uint3 wg: SV_GroupID, uint tid: SV_GroupThreadID,
                       uniform ObservationTapParams p) {
    uint b = (wg.y * p.wgs_per_row + wg.x) * 256u + tid;
    if (b >= p.B) return;
    int row = p.rows[b];
    float scale = p.downscales[b];
    bool valid = uint(row) < p.u_count && isfinite(scale) && scale > 0.0f;
    float chain = valid ? p.max_variance / (scale * scale) : 0.0f;
    float v = valid ? chain * clamp(p.u[row], 0.0f, 1.0f) : 0.0f;
    float q = max(v, 0.25f);
    float sum = 0.0f, moment = 0.0f;
    for (int d = -int(p.radius); d <= int(p.radius); ++d) {
        float w = exp(-0.5f * float(d * d) / q);
        sum += w;
        moment += float(d * d) * w;
    }
    moment /= sum;
    for (uint d = 0; d <= p.radius; ++d) {
        float g = exp(-0.5f * float(d * d) / q) / sum;
        float delta = d == 0 ? 1.0f : 0.0f;
        float w = v < 0.25f ? delta + (v / 0.25f) * (g - delta) : g;
        float dw = v < 0.25f ? (g - delta) / 0.25f
                             : g * (float(d * d) - moment) / (2.0f * q * q);
        p.taps[b * (p.radius + 1) + d] = w;
        p.dtaps[b * (p.radius + 1) + d] = chain * dw;
    }
}

struct ObservationBlurParams {
    uint* image;
    uint* masks;
    float* taps;
    float* dtaps;
    float* output;
    float* norm;
    float* grad_output;
    float* grad_input;
    float* grad_u;
    int* rows;
    float* scratch;
    float* scratch_du;
    int B, H, W, C;
    int Bm, Hm, Wm, radius;
    uint fmt, wgs_per_row, has_mask, has_du;
};

static const float kObservationSupportEps = 1e-8f;

[ForceInline]
bool _ob_keep(ObservationBlurParams p, int b, int y, int x) {
    return p.has_mask == 0 || masked_blur_mask_at(p.masks, p.Bm, p.Hm, p.Wm,
                                                   p.H, p.W, b, y, x);
}

struct ObservationLine : IMaskedBlurLine {
    ObservationBlurParams p;
    int b, y, x;
    uint stage;       // 0: masked input; 1: horizontal intermediate; 2: adjoint
    uint derivative;  // use derivative taps / derivative intermediate
    [ForceInline]
    float weight(int d) {
        int i = b * (p.radius + 1) + d;
        return derivative == 1 ? p.dtaps[i] : p.taps[i];
    }
    [ForceInline]
    float4 load(int d) {
        int sx = x + (stage == 1 ? 0 : d);
        int sy = y + (stage == 1 ? d : 0);
        if (uint(sx) >= uint(p.W) || uint(sy) >= uint(p.H)) return float4(0.0f);
        int pix = (b * p.H + sy) * p.W + sx;
        if (stage == 1) {
            int i = pix * 4;
            if (derivative == 2)
                return float4(p.scratch_du[i], p.scratch_du[i+1], p.scratch_du[i+2], p.scratch_du[i+3]);
            return float4(p.scratch[i], p.scratch[i+1], p.scratch[i+2], p.scratch[i+3]);
        }
        if (stage == 2) {
            float n = p.norm[pix];
            if (n <= kObservationSupportEps) return float4(0.0f);
            float3 g = float3(p.grad_output[pix * p.C], 0.0f, 0.0f);
            if (p.C == 3) g.yz = float2(p.grad_output[pix*3+1], p.grad_output[pix*3+2]);
            return float4(g / n, 0.0f);
        }
        if (!_ob_keep(p, b, sy, sx)) return float4(0.0f);
        float3 rgb = float3(rgb_load1(p.image, pix * p.C, p.fmt), 0.0f, 0.0f);
        if (p.C == 3) rgb.yz = float2(rgb_load1(p.image, pix*3+1, p.fmt), rgb_load1(p.image, pix*3+2, p.fmt));
        return float4(rgb, 1.0f);
    }
}

[ForceInline]
void _ob_store4(float* buffer, int pix, float4 v) {
    buffer[pix*4] = v.x; buffer[pix*4+1] = v.y;
    buffer[pix*4+2] = v.z; buffer[pix*4+3] = v.w;
}

[shader("compute")]
[numthreads(256, 1, 1)]
void observation_horizontal(uint3 wg: SV_GroupID, uint tid: SV_GroupThreadID,
                              uniform ObservationBlurParams* pp) {
    ObservationBlurParams p = *pp;
    uint pix = (wg.y * p.wgs_per_row + wg.x) * 256u + tid;
    if (pix >= uint(p.B * p.H * p.W)) return;
    ObservationLine line;
    line.p = p; line.b = int(pix) / (p.H*p.W);
    line.y = (int(pix) / p.W) % p.H; line.x = int(pix) % p.W;
    line.stage = 0; line.derivative = 0;
    _ob_store4(p.scratch, int(pix), masked_blur_sum<ObservationLine, 24>(line, p.radius));
    if (p.has_du != 0) {
        line.derivative = 1;
        _ob_store4(p.scratch_du, int(pix), masked_blur_sum<ObservationLine, 24>(line, p.radius));
    }
}

[shader("compute")]
[numthreads(256, 1, 1)]
void observation_vertical(uint3 wg: SV_GroupID, uint tid: SV_GroupThreadID,
                            uniform ObservationBlurParams* pp) {
    ObservationBlurParams p = *pp;
    uint pix = (wg.y * p.wgs_per_row + wg.x) * 256u + tid;
    if (pix >= uint(p.B * p.H * p.W)) return;
    ObservationLine line;
    line.p = p; line.b = int(pix) / (p.H*p.W);
    line.y = (int(pix) / p.W) % p.H; line.x = int(pix) % p.W;
    line.stage = 1; line.derivative = 0;
    float4 a = masked_blur_sum<ObservationLine, 24>(line, p.radius);
    float inv = a.w > kObservationSupportEps ? 1.0f / a.w : 0.0f;
    p.norm[pix] = a.w;
    for (int c = 0; c < p.C; ++c) p.output[pix*p.C+c] = a[c] * inv;
}

[shader("compute")]
[numthreads(256, 1, 1)]
void observation_variance(uint3 wg: SV_GroupID, uint tid: SV_GroupThreadID,
                            uniform ObservationBlurParams* pp) {
    ObservationBlurParams p = *pp;
    uint pix = (wg.y * p.wgs_per_row + wg.x) * 256u + tid;
    if (pix >= uint(p.B * p.H * p.W) || p.norm[pix] <= kObservationSupportEps) return;
    ObservationLine line;
    line.p = p; line.b = int(pix) / (p.H*p.W);
    line.y = (int(pix) / p.W) % p.H; line.x = int(pix) % p.W;
    line.stage = 1; line.derivative = 1;
    float4 da = masked_blur_sum<ObservationLine, 24>(line, p.radius);
    line.derivative = 2;
    da += masked_blur_sum<ObservationLine, 24>(line, p.radius);
    float g = 0.0f;
    for (int c = 0; c < p.C; ++c)
        g += p.grad_output[pix*p.C+c] * (da[c] - p.output[pix*p.C+c] * da.w) / p.norm[pix];
    atomic_add_f32(p.grad_u + p.rows[line.b], g);
}

[shader("compute")]
[numthreads(256, 1, 1)]
void observation_adjoint_horizontal(uint3 wg: SV_GroupID, uint tid: SV_GroupThreadID,
                                      uniform ObservationBlurParams* pp) {
    ObservationBlurParams p = *pp;
    uint pix = (wg.y * p.wgs_per_row + wg.x) * 256u + tid;
    if (pix >= uint(p.B * p.H * p.W)) return;
    ObservationLine line;
    line.p = p; line.b = int(pix) / (p.H*p.W);
    line.y = (int(pix) / p.W) % p.H; line.x = int(pix) % p.W;
    line.stage = 2; line.derivative = 0;
    _ob_store4(p.scratch, int(pix), masked_blur_sum<ObservationLine, 24>(line, p.radius));
}

[shader("compute")]
[numthreads(256, 1, 1)]
void observation_adjoint_vertical(uint3 wg: SV_GroupID, uint tid: SV_GroupThreadID,
                                    uniform ObservationBlurParams* pp) {
    ObservationBlurParams p = *pp;
    uint pix = (wg.y * p.wgs_per_row + wg.x) * 256u + tid;
    if (pix >= uint(p.B * p.H * p.W)) return;
    ObservationLine line;
    line.p = p; line.b = int(pix) / (p.H*p.W);
    line.y = (int(pix) / p.W) % p.H; line.x = int(pix) % p.W;
    line.stage = 1; line.derivative = 0;
    float4 g = masked_blur_sum<ObservationLine, 24>(line, p.radius);
    bool keep = _ob_keep(p, line.b, line.y, line.x);
    for (int c = 0; c < p.C; ++c) p.grad_input[pix*p.C+c] = keep ? g[c] : 0.0f;
}
#endif
