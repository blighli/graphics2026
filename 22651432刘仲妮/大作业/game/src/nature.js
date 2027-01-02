// 花草、树木和登记画面的小浮岛，室外街区也使用这些模型。
function flower(g, x, y, z, color, size = 1, angle = 0) {
  const o = group(g, x, y, z);
  o.scale.setScalar(size);
  o.rotation.y = angle;
  rod(o, '#589144', [0, 0, 0], [0.028, 0.209, 0], 0.014, 0.009, 4);
  ball(o, '#74ad38', -0.044, 0.099, 0, 0.035, 0.09, 0.033, 0, 0.86);
  ball(o, '#90c745', 0.066, 0.084, 0.005, 0.039, 0.082, 0.033, 0, -0.96);
  petal(o, color, 0.025, 0.217, 0, 0.077, 6).rotation.x = -0.54;
}
function grass(g, x, y, z, s = 1) {
  const o = group(g, x, y, z);
  o.scale.setScalar(s);
  for (let i = -1; i <= 1; i++) {
    const b = tube(
      o,
      i === 0 ? '#88bb38' : '#6cb243',
      i * 0.055,
      0.062,
      i * 0.013,
      0,
      0.034,
      i === 0 ? 0.205 : 0.169,
      4
    );
    b.rotation.z = -i * 0.53;
  }
}
function mushroom(g, x, y, z, size = 1) {
  const o = group(g, x, y, z);
  o.scale.setScalar(size);
  tube(o, '#fff4d6', 0, 0.084, 0, 0.041, 0.068, 0.186, 7);
  loft(
    o,
    '#ed6446',
    [
      [0.125, 0.089],
      [0.158, 0.147],
      [0.236, 0.092],
      [0.269, 0.02],
    ],
    9
  );
  for (let i = -1; i < 2; i++)
    ball(o, '#fff3dc', 0.096 * i, 0.205, 0.108 - 0.064 * Math.abs(i), 0.025, 0.021, 0.021, 0);
}
function shrub(g, x, y, z, r, c = '#73b051') {
  ball(g, c, x, y + 0.33 * r, z, r, r * 0.81, r * 0.87, 1);
  ball(g, '#91c75a', x + 0.6 * r, y + 0.29 * r, z + 0.24 * r, r * 0.6, r * 0.58, r * 0.65, 0);
}
function pine(g, x, z, s = 1, c = '#41916b') {
  const o = group(g, x, 0, z);
  o.scale.setScalar(s);
  tube(o, '#84543e', 0, 0.596, 0, 0.164, 0.236, 1.24, 7);
  for (let i = 0; i < 3; i++) {
    const k = [1.05, 0.844, 0.596][i];
    loft(
      o,
      [c, '#479d6e', '#6db764'][i],
      [
        [0.69 + i * 0.687, k * 0.716],
        [0.857 + i * 0.687, k],
        [2.42 + i * 0.57, 0.028],
      ],
      8,
      0.23 * i
    );
  }
}
function fence(g, x, z, count, gap = 0.36, height = 0.56, ang = 0) {
  const o = group(g, x, 0, z);
  o.rotation.y = ang;
  for (let i = 0; i < count; i++) {
    const p = group(o, i * gap, 0, 0);
    p.rotation.z = i % 3 === 1 ? -0.042 : 0.03;
    box(p, '#ffdfab', 0, height * 0.445, 0, gap * 0.63, height * 0.897, 0.092);
    tube(p, '#ffeac7', 0, height * 0.939, 0, gap * 0.285, gap * 0.444, 0.15 * height, 4).rotation.y =
      PI / 4;
    disc(p, '#bd8458', 0, height * 0.7, 0.048, gap * 0.049, 0.018, 6);
  }
  for (const y of [0.24, 0.695])
    box(
      o,
      '#dc9862',
      (gap * (count - 1)) / 2,
      height * y,
      -0.065,
      gap * (count - 0.33),
      height * 0.187,
      0.082
    );
}
function floatingGarden() {
  const g = group(),
    random = rng(71);
  loft(
    g,
    '#c7854c',
    [
      [-0.6, 1.205, 1.135],
      [-0.48, 1.443, 1.289],
      [-0.161, 1.535, 1.422],
    ],
    16,
    0.122
  );
  loft(
    g,
    '#a7cf52',
    [
      [-0.289, 1.509, 1.421],
      [-0.181, 1.62, 1.506],
      [-0.08, 1.6, 1.462],
      [0, 1.533, 1.407],
    ],
    16,
    0.122
  );
  for (let j = 0; j < 16; j++) {
    const a = 0.122 + ((j + 0.5) * TAU) / 16;
    const px = Math.sin(a),
      pz = Math.cos(a);
    ball(g, j % 2 ? '#e2a557' : '#eab06a', px * 1.41, -0.397, pz * 1.28, 0.063, 0.04, 0.049, 0);
    if (j % 3 === 0) ball(g, '#79b946', px * 1.56, -0.223, pz * 1.451, 0.163, 0.117, 0.125, 0);
  }
  fence(g, -1.211, -0.368, 4, 0.281, 0.511, 0.55);
  fence(g, 0.534, -0.798, 4, 0.276, 0.445, -0.585);
  shrub(g, 1.01, 0, -0.226, 0.39);
  shrub(g, -1.17, 0, -0.031, 0.31, '#539b61');
  shrub(g, 0.793, 0, -0.429, 0.26);
  for (let i = 0; i < 48; i++) {
    const a = i * 2.4,
      r = 0.59 + random() * 0.844;
    const x = r * Math.sin(a),
      z = r * 0.934 * Math.cos(a);
    if (i % 3 === 0) grass(g, x, 0, z, 0.42 + 0.475 * random());
    else ball(g, i % 2 ? '#bfda5a' : '#96c447', x, 0.003, z, 0.024 + 0.041 * random(), 0.012, 0.049, 0);
  }
  const colors = ['#fffcef', '#ff8f79', '#fff2c2', '#fffef6', '#ffc134'];
  [
    [-1.21, 0.363],
    [-1.055, 0.448],
    [-0.964, 0.336],
    [-0.583, 0.934],
    [0.554, 0.955],
    [0.698, 0.942],
    [1.034, 0.247],
    [1.225, 0.146],
    [0.915, 0.057],
    [0.921, 0.751],
    [-0.689, -0.041],
  ].forEach(([x, z], i) => {
    flower(g, x, 0, z, colors[i % 5], 0.676 + random() * 0.667, random() - 0.45);
  });
  mushroom(g, -0.848, 0, 0.672, 0.835);
  mushroom(g, -1.056, 0, 0.775, 0.561);
  ball(g, '#a9b6a1', 1.12, 0.031, 0.571, 0.198, 0.132, 0.165, 0);
  ball(g, '#d0d1b5', 0.936, 0.017, 0.647, 0.112, 0.069, 0.077, 0);
  for (let i = 0; i < 3; i++)
    tube(
      g,
      '#f3d798',
      (i - 1) * 0.239 + 0.035,
      0.005,
      0.582 + i * 0.233,
      0.144,
      0.159,
      0.035,
      7
    ).scale.z *= 0.64;
  fuse(g);
  const bugs = [];
  for (const [x, y, z, s] of [
    [-0.976, 1.198, 0.12, 0.91],
    [0.948, 0.829, 0.128, 0.65],
  ]) {
    const o = group(g, x, y, z),
      wings = [];
    o.rotation.set(-0.56, 0.48, -0.29);
    o.scale.setScalar(s);
    for (const k of [-1, 1]) {
      const w = group(o);
      wings.push(w);
      ball(w, '#ffb526', k * 0.074, 0.043, 0, 0.075, 0.102, 0.024, 1, -k * 0.6);
      ball(w, '#ff852d', k * 0.051, -0.047, 0.002, 0.055, 0.062, 0.021, 0);
    }
    bugs.push((t) => {
      o.position.y = y + 0.061 * Math.sin(t * 2 + x);
      o.position.x = x + 0.092 * Math.cos(t * 1.7 + y);
      wings[0].rotation.y = 0.317 + Math.sin(t * 10) * 0.61;
      wings[1].rotation.y = -wings[0].rotation.y;
    });
  }
  return { g, animate: (t) => bugs.forEach((f) => f(t)) };
}
