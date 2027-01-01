#version 300 es
precision highp float;

uniform vec2 u_resolution;
uniform vec2 u_centerHi;
uniform vec2 u_centerLo;
uniform float u_scale;
uniform float u_time;
uniform float u_maxIter;
uniform float u_colorShift;
uniform float u_glow;
uniform vec2 u_jitter;

uniform sampler2D u_prevFrame;
uniform float u_blend;

out vec4 fragColor;

const int MAX_ITER_LIMIT = 1400;
const float BAILOUT = 256.0;

// 颜色映射：
// 用 log 归一化迭代次数，再用幂函数压低低迭代区，
// 让低迭代保持深蓝背景，高迭代保留青/金/白层次，避免放大后糊成大片黄白。
vec3 palette(float mu, vec2 uv, float maxIter) {
  float radial = 1.0 - smoothstep(0.0, 1.35, length(uv * vec2(0.75, 1.1)));
  vec3 deepBg = mix(vec3(0.0, 0.015, 0.26), vec3(0.0, 0.065, 0.52), radial);

  float n = max(mu, 0.0);

  float norm = log(1.0 + n) / log(1.0 + max(maxIter, 2.0));
  norm = clamp(norm, 0.0, 1.0);

  float m = pow(norm, 1.7) * 285.0;
  m += 5.5 * sin(n * 0.13 + u_colorShift * 0.7);
  m += u_colorShift;

  float t1 = smoothstep(4.0, 16.0, m);
  float t2 = smoothstep(16.0, 34.0, m);
  float t3 = smoothstep(34.0, 62.0, m);
  float t4 = smoothstep(62.0, 105.0, m);
  float t5 = smoothstep(105.0, 180.0, m);
  float t6 = smoothstep(180.0, 300.0, m);

  vec3 col = deepBg;
  col = mix(col, vec3(0.0, 0.22, 0.72), t1);
  col = mix(col, vec3(0.02, 0.72, 1.0), t2);
  col = mix(col, vec3(0.82, 0.98, 1.0), t3);
  col = mix(col, vec3(1.0, 0.84, 0.22), t4);
  col = mix(col, vec3(1.0, 0.62, 0.08), t5);
  col = mix(col, vec3(1.0, 0.92, 0.55), t6);

  float glowBand = smoothstep(20.0, 70.0, m) * (1.0 - smoothstep(90.0, 200.0, m));
  col += vec3(0.15, 0.45, 0.65) * glowBand * (u_glow - 1.0);

  return col;
}

vec4 sampleMandelbrot(vec2 fragCoord) {
  // 亚像素 jitter 只用于静止时的多帧累积；移动时由 JS 传 0
  vec2 uv = (fragCoord + u_jitter - 0.5 * u_resolution) / u_resolution.y;
  vec2 dc = uv * u_scale;

  // 高低位拆分，尽量补偿高倍缩放时的 float32 精度损失
  vec2 c = u_centerHi + (u_centerLo + dc);
  vec2 z = vec2(0.0);
  vec2 dz = vec2(0.0);

  int maxI = int(u_maxIter);
  int i = 0;
  float mag2 = 0.0;
  bool escaped = false;

  for (int n = 0; n < MAX_ITER_LIMIT; n++) {
    if (n >= maxI) break;

    // 同步计算复导数：dz = 2*z*dz + 1
    dz = vec2(
      2.0 * (z.x * dz.x - z.y * dz.y) + 1.0,
      2.0 * (z.x * dz.y + z.y * dz.x)
    );

    z = vec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + c;
    mag2 = dot(z, z);

    if (mag2 > BAILOUT) {
      i = n;
      escaped = true;
      break;
    }
    i = n;
  }

  if (!escaped) {
    // 集合内部纯黑
    return vec4(0.0, 0.0, 0.0, 1.0);
  }

  // 平滑迭代次数
  float log_zn = 0.5 * log(mag2);
  float nu = log(max(log_zn / log(2.0), 1e-5)) / log(2.0);
  float smoothIter = float(i) + 1.0 - nu;

  // 距离估计：用导数近似到集合边界的距离
  float dzLen = max(length(dz), 1e-10);
  float dist = sqrt(mag2) * log_zn / dzLen;
  float pixelSize = u_scale / u_resolution.y;
  float distPx = dist / pixelSize;

  // 窄边缘过渡，移动时保持锐利；静止时由多帧累积进一步平滑
  float edgeMask = smoothstep(0.0, 0.55, distPx);

  vec3 col = palette(smoothIter, uv, u_maxIter) * edgeMask;
  return vec4(col, 1.0);
}

void main() {
  vec4 curr = sampleMandelbrot(gl_FragCoord.xy);

  vec2 uvTex = gl_FragCoord.xy / u_resolution;
  vec3 prev = texture(u_prevFrame, uvTex).rgb;

  // 运动时 u_blend = 1，直接覆盖，不产生拖影；
  // 静止时 u_blend = 1/(sampleCount+1)，逐帧平均累积。
  vec3 mixed = mix(prev, curr.rgb, clamp(u_blend, 0.0, 1.0));

  fragColor = vec4(mixed, 1.0);
}