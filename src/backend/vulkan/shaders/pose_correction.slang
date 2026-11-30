#include "atomic_float.slang"
// Right-composed world-frame SE(3), with the exact analytic chain through S.
struct PoseParams {
    float* base;
    float* xi;
    int* rows;
    int* ids;
    float* output;
    float* view_grad;
    float* grad;
    int* observed;
    float4* centers;
    uint n, post_count, wgs_per_row;
    float rotation_scale, translation_scale;
};

float3x3 hat(float3 w) {
    return float3x3(0,-w.z,w.y, w.z,0,-w.x, -w.y,w.x,0);
}

// Coefficients and derivatives w.r.t. squared angle. The series avoids
// cancellation at zero, including the translation Jacobian's derivative.
void coefficients(float q, out float A, out float B, out float C,
                  out float dA, out float dB, out float dC) {
    if (q < .01f) {
        A = 1+q*(-1.f/6+q*(1.f/120+q*(-1.f/5040+q/362880)));
        B = .5f+q*(-1.f/24+q*(1.f/720+q*(-1.f/40320+q/3628800)));
        C = 1.f/6+q*(-1.f/120+q*(1.f/5040+q*(-1.f/362880+q/39916800)));
        dA = -1.f/6+q*(1.f/60+q*(-1.f/1680+q/90720));
        dB = -1.f/24+q*(1.f/360+q*(-1.f/13440+q/907200));
        dC = -1.f/120+q*(1.f/2520+q*(-1.f/120960+q/9979200));
    } else {
        float t = sqrt(q), s = sin(t), c = cos(t);
        A = s/t; B = (1-c)/q; C = (1-A)/q;
        dA = (c-A)/(2*q); dB = (A*.5f-B)/q; dC = (-dA-C)/q;
    }
}

void exponential(float3 w, float3 v, out float3x3 R, out float3 t,
                 out float3x3 J, out float A, out float B, out float C,
                 out float dA, out float dB, out float dC) {
    coefficients(dot(w,w),A,B,C,dA,dB,dC);
    float3x3 W = hat(w), W2 = mul(W,W);
    float3x3 I = float3x3(1,0,0,0,1,0,0,0,1);
    R = I+A*W+B*W2;
    J = I+B*W+C*W2;
    t = mul(J,v);
}

[shader("compute")]
[numthreads(256,1,1)]
void compose(uint3 group:SV_GroupID, uint lane:SV_GroupThreadID, uniform PoseParams p) {
    uint i = (group.y*p.wgs_per_row+group.x)*256+lane;
    if (i >= p.n) return;
    int row = p.rows[i];
    float3 w = 0, v = 0;
    if (row >= 0) {
        w = float3(p.xi[6*row],p.xi[6*row+1],p.xi[6*row+2])*p.rotation_scale;
        v = float3(p.xi[6*row+3],p.xi[6*row+4],p.xi[6*row+5])*p.translation_scale;
    }
    if (all(w == 0) && all(v == 0)) {
        for (uint k=0;k<16;k++) p.output[16*i+k] = p.base[16*i+k];
    } else {
        float3x3 R,J; float3 t; float A,B,C,dA,dB,dC;
        exponential(w,v,R,t,J,A,B,C,dA,dB,dC);
        for (uint a=0;a<4;a++) {
            for (uint b=0;b<3;b++) {
                float x = 0;
                for (uint c=0;c<3;c++) x += p.base[16*i+4*a+c]*R[c][b];
                p.output[16*i+4*a+b] = x;
            }
            p.output[16*i+4*a+3] = p.base[16*i+4*a+3]
                +p.base[16*i+4*a]*t.x+p.base[16*i+4*a+1]*t.y+p.base[16*i+4*a+2]*t.z;
        }
    }
    float3 center = 0;
    for (uint b=0;b<3;b++)
        center[b] = -p.output[16*i+b]*p.output[16*i+3]
                    -p.output[16*i+4+b]*p.output[16*i+7]
                    -p.output[16*i+8+b]*p.output[16*i+11];
    p.centers[i] = float4(center,1);
}

[shader("compute")]
[numthreads(256,1,1)]
void gather(uint3 group:SV_GroupID, uint lane:SV_GroupThreadID, uniform PoseParams p) {
    uint i = (group.y*p.wgs_per_row+group.x)*256+lane;
    if (i >= p.n) return;
    int id = p.ids[i];
    if (id < 0 || id >= int(p.post_count)) return;
    for (uint k=0;k<16;k++) p.output[16*i+k] = p.base[16*id+k];
}

[shader("compute")]
[numthreads(256,1,1)]
void chain(uint3 group:SV_GroupID, uint lane:SV_GroupThreadID, uniform PoseParams p) {
    uint i = (group.y*p.wgs_per_row+group.x)*256+lane;
    if (i >= p.n) return;
    int id = p.ids[i];
    if (id < 0 || id >= int(p.post_count)) { p.observed[i] = -1; return; }
    int row = p.rows[id];
    p.observed[i] = row;
    if (row < 0) return;
    float3 w = float3(p.xi[6*row],p.xi[6*row+1],p.xi[6*row+2])*p.rotation_scale;
    float3 v = float3(p.xi[6*row+3],p.xi[6*row+4],p.xi[6*row+5])*p.translation_scale;
    float3x3 R,J; float3 t; float A,B,C,dA,dB,dC;
    exponential(w,v,R,t,J,A,B,C,dA,dB,dC);
    float3x3 W = hat(w), W2 = mul(W,W);
    for (uint k=0;k<6;k++) {
        float3x3 dR = float3x3(0,0,0,0,0,0,0,0,0);
        float3 dt = 0;
        if (k < 3) {
            float3 e = 0; e[k] = p.rotation_scale;
            float dq = 2*dot(w,e);
            float3x3 dW = hat(e), dW2 = mul(dW,W)+mul(W,dW);
            dR = dA*dq*W+A*dW+dB*dq*W2+B*dW2;
            dt = mul(dB*dq*W+B*dW+dC*dq*W2+C*dW2,v);
        } else {
            float3 e = 0; e[k-3] = p.translation_scale;
            dt = mul(J,e);
        }
        float value = 0;
        for (uint a=0;a<4;a++) {
            for (uint b=0;b<3;b++) {
                float d = 0;
                for (uint c=0;c<3;c++) d += p.base[16*id+4*a+c]*dR[c][b];
                value += p.view_grad[16*i+4*a+b]*d;
            }
            value += p.view_grad[16*i+4*a+3]*dot(float3(p.base[16*id+4*a],
                p.base[16*id+4*a+1],p.base[16*id+4*a+2]),dt);
        }
        atomic_add_f32(p.grad+6*row+k,value);
    }
}
