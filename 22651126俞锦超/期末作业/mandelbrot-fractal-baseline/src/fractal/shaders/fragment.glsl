precision highp float;

uniform vec2 u_resolution;
uniform vec2 u_center;
uniform float u_scale;
uniform float u_time;
uniform float u_maxIter;
uniform float u_colorShift;
uniform float u_glow;
uniform float u_aa;

const int MAX_ITER_LIMIT = 800;
const float BAILOUT = 256.0;

// 颜色映射：还原原图的深蓝背景、青白电光触须、金黄火焰边缘与纯黑内部
vec3 palette(float mu, vec2 uv) {
  // 1. 深宝蓝径向渐变背景
  float radial = 1.0 - smoothstep(0.0, 1.35, length(uv * vec2(0.75, 1.1)));
  vec3 deepBg = mix(vec3(0.0, 0.015, 0.26), vec3(0.0, 0.065, 0.52), radial);

  float m = max(0.0, mu + u_colorShift);

  // 2. 分段平滑色彩过渡
  float t1 = smoothstep(4.0, 16.0, m);     // 深宝蓝 -> 皇家蓝
  float t2 = smoothstep(16.0, 34.0, m);    // 皇家蓝 -> 亮青蓝
  float t3 = smoothstep(34.0, 62.0, m);    // 亮青蓝 -> 青白电光
  float t4 = smoothstep(62.0, 105.0, m);   // 青白电光 -> 亮黄金
  float t5 = smoothstep(105.0, 180.0, m);  // 亮黄金 -> 琥珀橙金
  float t6 = smoothstep(180.0, 320.0, m);  // 琥珀橙金 -> 炽热白金

  vec3 col = deepBg;
  col = mix(col, vec3(0.0, 0.22, 0.72), t1);
  col = mix(col, vec3(0.02, 0.72, 1.0), t2);
  col = mix(col, vec3(0.82, 0.98, 1.0), t3);
  col = mix(col, vec3(1.0, 0.84, 0.22), t4);
  col = mix(col, vec3(1.0, 0.62, 0.08), t5);
  col = mix(col, vec3(1.0, 0.92, 0.55), t6);

  // 3. 电光辉光增强
  float glowBand = smoothstep(20.0, 70.0, m) * (1.0 - smoothstep(90.0, 220.0, m));
  col += vec3(0.15, 0.45, 0.65) * glowBand * (u_glow - 1.0);

  return col;
}

// 单点 Mandelbrot 迭代，返回 vec4(颜色, 平滑迭代数；集合内部返回 9999.0)
vec4 sampleMandelbrot(vec2 uv) {
  vec2 c = u_center + uv * u_scale;
  vec2 z = vec2(0.0);

  int maxI = int(u_maxIter);
  int i = 0;
  float mag2 = 0.0;
  bool escaped = false;

  for (int n = 0; n < MAX_ITER_LIMIT; n++) {
    if (n >= maxI) break;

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
    // 集合内部：纯黑
    return vec4(0.0, 0.0, 0.0, 9999.0);
  }

  // 平滑迭代次数，消除色带断层
  float log2_mag = 0.5 * log2(max(mag2, 1.0001));
  float nu = log2(max(log2_mag, 1e-5));
  float smoothIter = float(i) + 1.0 - nu;

  vec3 col = palette(smoothIter, uv);
  return vec4(col, smoothIter);
}

void main() {
  // 保持纵横比，y 映射至 [-0.5, 0.5]
  vec2 uv = (gl_FragCoord.xy - 0.5 * u_resolution.xy) / u_resolution.y;

  vec4 centerSample = sampleMandelbrot(uv);

  // 边缘 4x 超采样抗锯齿（仅作用于分形边界活跃像素，保证性能）
  if (u_aa > 0.5 && centerSample.a > 6.0 && centerSample.a < 400.0) {
    float px = 0.6 / u_resolution.y;
    vec4 acc = centerSample;
    acc += sampleMandelbrot(uv + vec2( px,  px));
    acc += sampleMandelbrot(uv + vec2(-px,  px));
    acc += sampleMandelbrot(uv + vec2( px, -px));
    acc += sampleMandelbrot(uv + vec2(-px, -px));
    acc *= 0.2;

    // 保护纯黑内部不被抗锯齿平均冲淡
    if (centerSample.a > 9000.0 && acc.a > 500.0) {
      acc.rgb = vec3(0.0);
    }
    gl_FragColor = vec4(acc.rgb, 1.0);
  } else {
    gl_FragColor = vec4(centerSample.rgb, 1.0);
  }
}