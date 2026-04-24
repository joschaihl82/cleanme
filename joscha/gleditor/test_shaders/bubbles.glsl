// Fast / lower-quality variant with optional internal resolution scaling.
// Set QUALITY_SCALE to 0.5 for big speedup (half res), 0.75 for moderate, 1.0 for full quality.

const float FOV = 0.4;
const float MarchDumping = 0.95;   // larger step multiplier -> fewer iterations
const float Far = 20.0;            // reduce far plane
const int MaxSteps = 24;           // much fewer march steps
const float CameraSpeed = 14.51;
const float TunnelSmoothFactor = 1.0;
const float TunnelRadius = 0.8566;
const float TunnelFreqA = 0.18003;
const float TunnelFreqB = 0.25;
const float TunnelAmpA = 3.6231;
const float TunnelAmpB = 2.4324;
const float NoiseIsoline = 0.319;
const float NoiseScale = 5.7;
const vec3 Color = vec3(0.085, 0.658, 1.0);

#define M_NONE -1.0
#define M_NOISE 1.0

// Internal quality scale: 0.5 = half resolution, 0.75 = 3/4, 1.0 = full
// Prefer to set this from the host; fallback constant:
#ifndef QUALITY_SCALE
#define QUALITY_SCALE 1.0
#endif

float hash(float h) {
    return fract(sin(h) * 43758.5453);
}

// cheaper noise, same structure but minimal ops
float noise(vec3 x) {
    vec3 p = floor(x);
    vec3 f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    float n = p.x + p.y * 157.0 + 113.0 * p.z;
    float a = mix(hash(n + 0.0), hash(n + 1.0), f.x);
    float b = mix(hash(n + 157.0), hash(n + 158.0), f.x);
    float c = mix(hash(n + 113.0), hash(n + 114.0), f.x);
    float d = mix(hash(n + 270.0), hash(n + 271.0), f.x);
    return mix(mix(a, b, f.y), mix(c, d, f.y), f.z);
}

// single-octave fbm (fast, low detail)
float fbm(vec3 p) {
    return noise(p);
}

// smax unchanged
float smax(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(a, b, h) + k * h * (1.0 - h);
}

vec2 path(float z) {
    return vec2(TunnelAmpA * sin(z * TunnelFreqA), TunnelAmpB * cos(z * TunnelFreqB));
}

float noiseDist(vec3 p) {
    p = p / NoiseScale;
    return (fbm(p) - NoiseIsoline) * NoiseScale;
}

vec2 map(vec3 p) {
    float d = noiseDist(p);
    float d2 = length(p.xy - path(p.z)) - TunnelRadius;
    d = smax(d, -d2, TunnelSmoothFactor);
    return vec2(d, M_NOISE);
}

// faster raycast: larger precision threshold, fewer steps
vec2 castRay(vec3 ro, vec3 rd) {
    float tmin = 0.0;
    float tmax = Far;
    float precis = 0.008; // coarser precision -> faster
    float t = tmin;
    float m = M_NONE;
    for (int i = 0; i < MaxSteps; i++) {
        vec2 res = map(ro + rd * t);
        if (res.x < precis || t > tmax) break;
        t += res.x * MarchDumping;
        m = res.y;
    }
    if (t > tmax) m = M_NONE;
    return vec2(t, m);
}

// very cheap soft shadow (4 samples)
float softshadow(vec3 ro, vec3 rd, float mint, float tmax) {
    float res = 1.0;
    float t = mint;
    for (int i = 0; i < 4; i++) {
        float h = map(ro + rd * t).x;
        res = min(res, 5.0 * h / max(0.001, t));
        t += clamp(h, 0.04, 0.14);
        if (h < 0.002 || t > tmax) break;
    }
    return clamp(res, 0.0, 1.0);
}

// normal with larger epsilon (fewer map calls effect)
vec3 calcNormal(vec3 pos) {
    vec2 eps = vec2(0.004, 0.0); // larger epsilon -> cheaper gradient
    vec3 nor = vec3(
        map(pos + eps.xyy).x - map(pos - eps.xyy).x,
        map(pos + eps.yxy).x - map(pos - eps.yxy).x,
        map(pos + eps.yyx).x - map(pos - eps.yyx).x
    );
    return normalize(nor);
}

// tiny AO (2 samples)
float calcAO(vec3 pos, vec3 nor) {
    float occ = 0.0;
    float sca = 1.0;
    for (int i = 0; i < 2; i++) {
        float hr = 0.02 + 0.06 * float(i) / 1.0;
        vec3 aopos = nor * hr + pos;
        float dd = map(aopos).x;
        occ += -(dd - hr) * sca;
        sca *= 0.85;
    }
    return clamp(1.0 - 2.0 * occ, 0.0, 1.0);
}

vec3 render(vec3 ro, vec3 rd) {
    vec3 col = vec3(0.0);
    vec2 res = castRay(ro, rd);
    float t = res.x;
    float m = res.y;
    if (m > -0.5) {
        vec3 pos = ro + t * rd;
        vec3 nor = calcNormal(pos);

        // material (simplified)
        col = Color + sin(t * 0.5) * 0.2;
        col += 0.15 * sin(vec3(0.1, 0.012, 0.07) * iTime * 3.0);

        // lighting (cheaper)
        float occ = calcAO(pos, nor);
        vec3 lig = -rd;
        float amb = clamp(0.4 + 0.6 * nor.y, 0.0, 1.0);
        float dif = clamp(dot(nor, lig), 0.0, 1.0);
        float fre = pow(clamp(1.0 + dot(nor, rd), 0.0, 1.0), 1.2);

        vec3 ref = reflect(rd, nor);
        float spe = pow(clamp(dot(ref, lig), 0.0, 1.0), 16.0); // lower exponent

        dif *= softshadow(pos, lig, 0.03, 1.8);

        vec3 brdf = vec3(0.0);
        brdf += 0.9 * dif * vec3(1.00, 0.90, 0.60);
        brdf += 0.9 * spe * vec3(1.00, 0.90, 0.60) * dif;

        // simplified extra specular
        nor = normalize(nor - normalize(pos) * 0.12);
        ref = reflect(rd, nor);
        float spe2 = pow(clamp(dot(ref, lig), 0.0, 1.0), 16.0);
        brdf += 1.2 * spe2 * vec3(1.00, 0.90, 0.60) * dif;

        brdf += 0.3 * amb * vec3(0.50, 0.70, 1.00) * occ;
        brdf += 0.3 * fre * vec3(1.00, 1.00, 1.00) * occ;

        col = col * brdf;

        // cheap fog: exponential
        col = mix(col, vec3(0.0), 1.0 - exp(-0.08 * t));
    }
    return clamp(col, 0.0, 1.0);
}

mat3 rotationZ(float a) {
    float sa = sin(a);
    float ca = cos(a);
    return mat3(ca, sa, 0.0, -sa, ca, 0.0, 0.0, 0.0, 1.0);
}

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    // optional internal resolution scaling to reduce pixel count
    float scale = QUALITY_SCALE; // set from host if possible
    vec2 scaledCoord = floor(fragCoord * scale) / scale; // pixel snapping -> blocky look but faster
    vec2 q = scaledCoord / iResolution.xy;
    vec2 coord = 2.0 * q - 1.0;
    coord.x *= iResolution.x / iResolution.y;
    coord *= FOV;

    float t = iTime * CameraSpeed + 4.0 * 60.0;
    vec3 ro = vec3(path(t), t);

    t += 0.5;
    vec3 target = vec3(path(t), t);
    vec3 dir = normalize(target - ro);
    vec3 up = vec3(-0.9309864, -0.33987653, 0.1332234) * rotationZ(iTime * 0.05);
    vec3 upOrtho = normalize(up - dot(dir, up) * dir);
    vec3 right = normalize(cross(dir, upOrtho));

    vec3 rd = normalize(dir + coord.x * right + coord.y * upOrtho);

    vec3 col = render(ro, rd);

    // gamma correction
    col = pow(col, vec3(0.4545));

    fragColor = vec4(col, 1.0);
}
