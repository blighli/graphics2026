// 面部的变化由眉尾高度、眼型、视线、嘴角和头部倾斜共同决定。
// 同一人格的玩家和居民共享基础神态，眨眼与对话动作由 makeActor 驱动。
function expression(head, face, eyes, spec, gender) {
  const dark = spec.style[0];
  const [tilt, height, slope, mood] = spec.style.slice(5);
  const ink = '#392839',
    gold = '#ffca59',
    paper = '#fff9df';
  const brow = ['INFJ', 'ISTJ'].includes(spec.id) ? '#89818a' : dark;
  for (let s of [-1, 1]) {
    const socket = group(eyes, s * 0.202, -0.124, 0.473);
    socket.rotation.y = s * 0.345;
    const sly = mood === 'smirk' && s === 1,
      soft = ['sweet', 'kind', 'song'].includes(mood);
    const narrowed = (mood === 'squint' && s === -1) || (mood === 'grin' && s === 1);
    const h = sly ? height * 0.713 : height;
    if (soft || narrowed) {
      for (let j = -2; j < 2; j++) {
        const at = (i) => [i * 0.032, 0.015 - i * i * (narrowed ? 0.002 : 0.011), 0.019];
        rod(socket, ink, at(j), at(j + 1), narrowed ? 0.013 : 0.014);
      }
    } else {
      const glance = ['dream', 'o'].includes(mood) ? 0.017 : mood === 'flat' ? -0.008 : 0;
      const rx = ['laugh', 'beam', 'o'].includes(mood) ? 0.058 : 0.049;
      ball(socket, ink, 0, glance, 0.011, rx, h, 0.028, 2, s * slope * 1.94);
      ball(socket, '#fffef6', -0.012, glance + h * 0.348, 0.035, 0.015, 0.017, 0.009, 1);
      ball(
        socket,
        mood === 'dream' ? '#f6cb5d' : '#ae7252',
        0.009,
        glance - h * 0.489,
        0.033,
        0.02,
        0.011,
        0.007,
        1
      );
      if (['laugh', 'o'].includes(mood)) ball(socket, paper, 0.022, -0.021, 0.039, 0.009);
      if (!gender)
        rod(socket, ink, [s * 0.027, h * 0.519, 0.015], [s * 0.068, h * 0.831, 0.013], 0.012, 0.003);
    }
    const raise = s < 0 && ['smirk', 'o', 'squint'].includes(mood) ? 0.041 : 0;
    const v = 0.004 + raise - (mood === 'firm' || mood === 'confident' ? 0.026 : 0);
    const r = ['flat', 'firm', 'grin', 'confident'].includes(mood) ? 0.023 : 0.0155;
    rod(face, brow, [0.132 * s, v, 0.502], [0.216 * s, v + slope * 0.779 + 0.01, 0.484], r, r * 0.91);
    rod(
      face,
      brow,
      [0.216 * s, v + slope * 0.779 + 0.01, 0.484],
      [0.288 * s, v + slope, 0.448],
      r * 0.93,
      r * 0.43
    );
    if (['laugh', 'dream', 'soft'].includes(mood)) {
      for (let k = -1; k <= 1; k++)
        ball(
          face,
          '#c97d50',
          (0.322 + 0.028 * k) * s,
          -0.186 + (k % 2) * 0.022,
          0.424 - 0.019 * k,
          0.009
        );
    }
  }
  const lip = group(head, 0, -0.276, 0.463),
    rose = '#803e3a';
  const curve = (g, w, bend, y0, slant = 0, thick = 0.011) => {
    const p = (i) => [
      i * w * 0.25,
      y0 + bend * ((i * i) / 16) + slant * i * 0.25,
      0.013 - i * i * 0.000481,
    ];
    for (let i = -4; i < 4; i++) rod(g, rose, p(i), p(i + 1), thick, thick, 7);
  };
  if (['song', 'beam', 'laugh', 'grin', 'o'].includes(mood)) {
    const w = mood === 'o' ? 0.038 : mood === 'song' ? 0.092 : 0.102;
    const h = mood === 'grin' ? 0.044 : mood === 'o' ? 0.045 : 0.07;
    ball(lip, rose, 0, 0, 0.004, w, h, 0.034, 2);
    if (mood !== 'o') {
      ball(lip, '#f57b69', 0, -h * 0.532, 0.028, w * 0.578, h * 0.307, 0.009, 1);
      ball(lip, paper, 0, h * 0.427, 0.029, w * 0.798, h * 0.263, 0.009, 1);
    }
  } else {
    const [w, b, a] = {
      flat: [0.059, -0.009, 0.007],
      smirk: [0.092, 0.027, 0.032],
      firm: [0.074, 0.003, 0],
      confident: [0.074, 0.019, 0.021],
      serious: [0.063, 0, 0],
      sweet: [0.072, 0.036, 0],
      warm: [0.093, 0.041, 0],
      squint: [0.063, 0.004, -0.009],
      dream: [0.049, 0.013, 0],
      kind: [0.081, 0.026, 0],
    }[mood] || [0.066, 0.027, 0.001];
    curve(lip, w, b, 0, a, 0.0115);
    if (mood === 'smirk') ball(lip, rose, w, 0.061, 0.005, 0.013);
  }
  fuse(lip);
  return { lip, tilt, mood };
}
function specialCut(face, spec) {
  const [dark, mid] = spec.style,
    id = spec.id,
    gold = '#ffce55',
    cream = '#fff4dd';
  // 发束从发旋延伸到发梢。每种发型都另外设计前额和后脑轮廓。
  function lock(x, y, x0, w, color = mid, curvature = 0) {
    const z = 0.591 - 0.727 * x * x;
    loft(
      face,
      color,
      [
        [y, 0.011, 0.011, x, z],
        [y + 0.111, w * 0.62, 0.066, x * 0.845 + 0.155 * x0, z - 0.014],
        [0.312, w, 0.114, x0 + curvature, 0.513 - 0.512 * x0 * x0],
        [0.505, w * 0.8, 0.105, x0 * 0.752, 0.353],
        [0.599, 0.044, 0.051, x0 * 0.329, 0.199],
      ],
      8
    );
  }
  const sweep = (s, short = false) => {
    lock(-s * 0.471, 0.061, -s * 0.43, 0.129);
    lock(-s * 0.286, short ? 0.142 : -0.026, -s * 0.137, 0.191);
    lock(-s * 0.093, short ? 0.197 : 0.081, s * 0.113, 0.221, mid, 0.027 * s);
    lock(s * 0.186, 0.178, s * 0.263, 0.161, dark);
    lock(s * 0.442, 0.063, s * 0.438, 0.161);
  };
  function tail(x, y, z, s, ang = 0) {
    const p = group(face, x, y, z);
    p.scale.setScalar(s);
    p.rotation.z = ang;
    tube(p, gold, 0, 0.02, 0.031, 0.167, 0.17, 0.095);
    loft(
      p,
      mid,
      [
        [-0.987, 0.029, 0.023, 0.203, -0.213],
        [-0.851, 0.174, 0.171, 0.112, -0.228],
        [-0.528, 0.231, 0.211, 0.016, -0.18],
        [-0.267, 0.191, 0.162, 0, -0.104],
        [0.017, 0.11, 0.123, 0, 0],
      ],
      9
    );
  }
  function spikes(amount, s, lead) {
    for (let j = 0; j < amount; j++) {
      const f = (2 * j) / (amount - 1) - 1,
        x = f * 0.478,
        h = 0.519 + 0.136 * (1 - f * f);
      loft(
        face,
        j % 3 === 1 ? dark : mid,
        [
          [h - 0.336, 0.14, 0.21, x, 0.139],
          [h - 0.173, 0.154, 0.142, x + 0.048 * s, 0.149],
          [h + 0.074 + 0.058 * Math.sin(j * 2.31), 0.007, 0.011, x + lead * s, 0.13],
        ],
        7
      );
    }
  }
  switch (id) {
    case 'INTJ':
      sweep(1, true);
      ball(face, mid, -0.115, 0.497, 0.128, 0.473, 0.218, 0.389, 1, 0.176);
      lock(-0.117, 0.111, 0.21, 0.222);
      break;
    case 'INTP':
      for (let i = -2; i <= 2; i++) lock(i * 0.211, 0.048 + 0.112 * Math.abs(i * 0.5), i * 0.206, 0.139);
      tail(-0.613, 0.416, -0.164, 1.062, -0.294);
      ball(face, dark, -0.568, 0.437, -0.166, 0.241, 0.233, 0.208, 1);
      for (let i = 0; i < 2; i++)
        box(face, '#eed399', 0.438, 0.246 + i * 0.095, 0.397, 0.174, 0.032, 0.037, -0.216);
      break;
    case 'ENTJ':
      sweep(-1);
      tail(0.503, 0.399, -0.231, 1.397, 0.207);
      ball(face, dark, 0.497, 0.412, -0.181, 0.233, 0.21, 0.191, 1);
      lock(0.402, -0.268, 0.276, 0.176);
      break;
    case 'ENTP':
      sweep(-1, true);
      spikes(6, 1, 0.204);
      lock(0.278, 0.057, -0.15, 0.19);
      break;
    case 'INFJ':
      for (let d of [-1, 1]) {
        lock(d * 0.443, -0.203, 0.219 * d, 0.193);
        lock(d * 0.286, 0.134, 0.058 * d, 0.195);
        for (let j = 0; j < 3; j++)
          ball(
            face,
            j % 2 ? mid : dark,
            (0.495 + j * 0.051) * d,
            -0.154 - j * 0.153,
            -0.174,
            0.172,
            0.221,
            0.272,
            1,
            0.297 * d
          );
      }
      break;
    case 'ENFJ':
      for (let d of [-1, 1]) {
        lock(d * 0.446, -0.23, d * 0.329, 0.157);
        lock(d * 0.036, 0.081, d * 0.236, 0.225);
        ball(face, dark, 0.529 * d, -0.338, -0.215, 0.189, 0.472, 0.284, 1);
      }
      loft(
        face,
        dark,
        [
          [-1.146, 0.442, 0.139, 0, -0.293],
          [-0.377, 0.58, 0.241, 0, -0.262],
          [0.306, 0.381, 0.32, 0, -0.155],
        ],
        9
      );
      break;
    case 'ENFP':
      sweep(1);
      lock(-0.302, -0.024, 0.27, 0.248);
      for (const d of [-1, 1])
        for (let j = 0; j < 3; j++)
          loft(
            face,
            j % 2 ? dark : mid,
            [
              [-0.433 + j * 0.197, 0.016, 0.013, (0.663 + j * 0.054) * d, -0.082],
              [-0.277 + j * 0.174, 0.183, 0.263, 0.549 * d, -0.091],
              [0.091 + j * 0.177, 0.164, 0.164, 0.458 * d, -0.028],
            ],
            7
          );
      loft(
        face,
        mid,
        [
          [0.452, 0.153, 0.14, 0, 0],
          [0.693, 0.082, 0.07, 0.071, 0],
          [0.821, 0.005, 0.009, 0.218, 0.011],
        ],
        7
      );
      break;
    case 'ISTJ':
      for (const d of [-1, 1]) {
        lock(0.387 * d, 0.103, d * 0.318, 0.181);
        lock(0.121 * d, 0.174, d * 0.224, 0.182);
      }
      ball(face, mid, -0.132, 0.445, 0.217, 0.436, 0.202, 0.274, 1, 0.121);
      break;
    case 'ISFJ':
      sweep(-1);
      for (const d of [-1, 1]) ball(face, dark, d * 0.501, -0.245, -0.111, 0.164, 0.171, 0.23, 1);
      break;
    case 'ESTJ':
      sweep(1, true);
      tail(-0.601, 0.477, -0.081, 0.941, -0.29);
      ball(face, mid, -0.614, 0.475, -0.128, 0.221, 0.23, 0.25, 1);
      break;
    case 'ESFJ':
      sweep(1);
      for (let d of [-1, 1]) {
        ball(face, mid, d * 0.451, 0.49, -0.108, 0.268, 0.257, 0.308, 1);
        tail(d * 0.531, -0.052, -0.218, 0.762, d * 0.251);
        ball(face, dark, d * 0.559, -0.373, -0.139, 0.186, 0.266, 0.243, 1);
      }
      break;
    case 'ISTP':
      sweep(-1, true);
      spikes(6, -1, 0.184);
      break;
    case 'ISFP':
      for (let j = -2; j <= 2; j++) lock(j * 0.211, 0.016 + 0.034 * (j % 2), j * 0.175, 0.168);
      for (const d of [-1, 1])
        for (let j = 0; j < 3; j++)
          ball(face, j === 1 ? dark : mid, 0.55 * d, -0.18 + j * 0.161, -0.046, 0.169, 0.183, 0.25, 1);
      break;
    case 'ESTP':
      sweep(-1, true);
      spikes(5, 1, 0.274);
      ball(face, mid, 0.124, 0.517, 0.29, 0.533, 0.213, 0.203, 1, 0.253);
      break;
    case 'ESFP':
      sweep(-1);
      for (const d of [-1, 1])
        for (let j = 0; j < 5; j++) {
          ball(
            face,
            j % 3 ? mid : dark,
            d * (0.511 + 0.103 * Math.sin(j)),
            0.356 - 0.185 * j,
            -0.113,
            0.233,
            0.241,
            0.26,
            1,
            -d * 0.47
          );
        }
      lock(0.354, -0.085, -0.042, 0.258);
      break;
  }
}

// 标志性配件固定在头部，在街上和手册的小头像里都能看清。
function personalityMark(face, spec, gender, customCut, hair) {
  // 束发和高蓬度造型使用斜戴小帽，让帽沿和前额发束错开。
  const sideHat = !customCut && (hair >= 9 || [1, 3, 4].includes(hair));
  function fitHat(hat, baker) {
    if (!sideHat) return;
    const tall = [21, 22, 25, 27].includes(hair);
    const right = hair === 11 ? -1 : 1;
    hat.scale.setScalar(baker ? 0.51 : 0.545);
    hat.position.set(0.374 * right, (tall ? 0.593 : 0.521) + (hair === 20 ? -0.129 : 0), 0.328);
    hat.rotation.set(0.092, 0, -0.451 * right);
  }
  const [deep, main, light, pale, , , accent] = spec.colors,
    [dark, mid] = spec.style;
  const id = spec.id,
    cream = '#fff6df',
    gold = '#ffce54';
  if (id === 'INTJ') {
    for (const d of [-1, 1]) {
      if (gender) ball(face, spec.style[0], d * 0.056, -0.228, 0.483, 0.069, 0.024, 0.018, 1, -d * 0.197);
      box(face, gold, d * 0.484, -0.066, 0.262, 0.025, 0.143, 0.027, d * 0.101);
    }
  }
  if (id === 'INFJ') {
    if (gender) {
      loft(
        face,
        mid,
        [
          [-0.757, 0.05, 0.066, 0, 0.349],
          [-0.522, 0.168, 0.086, 0, 0.384],
          [-0.356, 0.291, 0.067, 0, 0.358],
          [-0.324, 0.213, 0.084, 0, 0.353],
        ],
        9
      );
      for (let d of [-1, 1]) ball(face, mid, 0.269 * d, -0.319, 0.336, 0.134, 0.094, 0.051, 1, 0.525 * d);
      tube(face, main, 0, -0.697, 0.36, 0.108, 0.076, 0.051);
    }
    for (let j = 0; j < 4; j++)
      ball(
        face,
        j % 2 ? main : light,
        -0.552 + j * 0.081,
        0.174 + j * 0.115,
        0.343 + j * 0.027,
        0.065,
        0.134,
        0.058,
        1,
        -0.63
      );
  }
  if ((id === 'INFP' && customCut) || id === 'ENFJ') {
    for (const d of [-1, 1])
      for (let j = 0; j < 4; j++) {
        const a = 0.37 + j * 0.289,
          r = id === 'INFP' && gender ? 0.658 : 0.627;
        const x = d * r * Math.sin(a),
          y = 0.273 + 0.133 * Math.cos(a),
          z = r * Math.cos(a);
        if (id === 'INFP') {
          ball(face, j % 2 ? main : light, x, y, z, 0.071, 0.102, 0.04, 0, -d * 0.67);
          if (j === 0 || j === 2) petal(face, cream, x, y, z + 0.02, j === 2 ? 0.082 : 0.068, 6);
        } else
          ball(
            face,
            j % 2 ? gold : '#d5a741',
            x,
            y - 0.074 + 0.056 * j,
            z,
            0.046,
            0.137,
            0.036,
            0,
            -0.672 * d
          );
      }
  }
  if (id === 'ISFJ') {
    const hat = group(face, 0, 0.526, -0.05);
    hat.rotation.z = -0.064;
    fitHat(hat, true);
    tube(hat, '#39a5ae', 0, 0.02, 0, 0.562, 0.528, 0.207, 16);
    tube(hat, '#76d2d8', 0, 0.076, 0, 0.575, 0.541, 0.077, 16);
    for (let i = -2; i <= 2; i++)
      ball(hat, cream, i * 0.185, 0.233 - 0.017 * i * i, 0.047, 0.249, 0.219, 0.466, 1);
    petal(hat, '#fff9e4', 0.053, 0.014, 0.559, 0.102);
  }
  if (['ESTJ', 'ESTP'].includes(id)) {
    const band = group(face, 0, id === 'ESTP' ? 0.143 : -0.117, 0.537);
    for (const d of [-1, 1]) {
      const frame = group(band, d * 0.211, 0, -0.009);
      frame.rotation.y = d * 0.373;
      const c = id === 'ESTJ' ? '#208b97' : '#3e373d';
      if (id === 'ESTP') {
        box(frame, c, 0, 0, 0.098, 0.321, 0.152, 0.068, -0.132 * d);
        box(frame, '#97a3b0', -0.054, 0.007, 0.131, 0.047, 0.129, 0.007, -0.556);
      }
      for (const s of [-1, 1]) {
        box(frame, c, 0, s * 0.095, 0.083, 0.327, 0.027, 0.034);
        box(frame, c, s * 0.155, 0, 0.083, 0.026, 0.201, 0.032);
      }
      rod(band, c, [d * 0.35, 0.045, -0.028], [d * 0.534, 0.036, -0.436], 0.016);
    }
    box(band, id === 'ESTJ' ? '#208b97' : '#453f46', 0, 0.032, 0.142, 0.124, 0.029, 0.04);
  }
  if (id === 'ESFP' || id === 'ENTP') {
    const raised = (customCut && gender) || [9, 21, 22, 26, 27].includes(hair);
    const music = id === 'ESFP';
    for (const s of [-1, 1]) {
      const x = (music ? 0.673 : 0.613) * s;
      const e = group(face, x, -0.069, 0.057);
      e.rotation.y = s * 1.108;
      if (!music && s === -1) continue;
      disc(e, deep, 0, 0, 0.017, music ? 0.209 : 0.123, 0.147);
      disc(e, music ? '#ffcc35' : '#d3ced8', 0, 0, 0.099, music ? 0.168 : 0.095, 0.062);
      if (music) star(e, cream, 0, 0, 0.143, 0.107);
      else {
        rod(face, deep, [x, -0.107, 0.115], [0.412, -0.275, 0.485], 0.019);
        ball(face, deep, 0.408, -0.272, 0.477, 0.051);
      }
    }
    if (music)
      for (let j = -8; j < 8; j++) {
        const pt = (k) => [
          Math.sin((k * PI) / 16) * 0.678,
          (hair === 20 ? 0.563 : 0.693) * Math.cos((k * PI) / 16) + 0.046,
          0.091 + (raised ? 0.368 : 0) * Math.cos((k * PI) / 16),
        ];
        rod(face, '#efb637', pt(j), pt(j + 1), 0.053);
      }
  }
  if (id === 'ENFP') for (let s of [-1, 1]) star(face, gold, s * 0.577, -0.283, 0.167, 0.076);
  if (id === 'ISFP') {
    const hat = group(face, 0.025, 0.531, -0.039);
    hat.rotation.z = -0.174;
    fitHat(hat, false);
    ball(hat, '#da861a', 0, 0.029, 0, 0.694, 0.212, 0.638, 2);
    ball(hat, '#984b21', -0.021, 0.236, 0, 0.061);
    flower(hat, -0.426, -0.107, 0.449, cream, 0.989, 0.416);
  }
}
// 领型、工作围裙、外套、工具和背包。服装共用基础关节，不影响抬手和走路。
function costume(g, spec, gender) {
  const [deep, main, light, pale, dark, mid, accent] = spec.colors,
    id = spec.id;
  const cream = '#fff6db',
    gold = '#ffca4b',
    oak = '#8c4d2b',
    cyan = '#6acbce';
  const collar = (c) => {
    for (let s of [-1, 1]) box(g, c, s * 0.109, 1.038, 0.208, 0.125, 0.319, 0.051, -s * 0.439);
  };
  function apron(c, h, offset = 0.22) {
    const p = group(g, 0, 0, offset);
    box(p, c, 0, 0.888, 0, 0.415, 0.31, 0.044);
    for (const d of [-1, 1]) box(p, c, d * 0.133, 1.073, -0.044, 0.063, 0.25, 0.054, -d * 0.39);
    loft(
      p,
      c,
      [
        [h, 0.377, 0.066, 0, 0.077],
        [0.593, 0.354, 0.062, 0, 0.062],
        [0.792, 0.218, 0.048, 0, 0.021],
      ],
      10
    );
    box(p, main, 0, 0.639, 0.114, 0.201, 0.119, 0.023);
    return p;
  }
  const stripe = (c) => box(g, c, 0, 0.759, 0.184, 0.51, 0.075, 0.054);
  switch (id) {
    case 'INTJ':
      collar('#b78dbc');
      stripe('#563757');
      for (let i = 0; i < 2; i++) box(g, cream, 0, 0.846 + i * 0.099, 0.233, 0.049, 0.049, 0.024, PI / 4);
      box(g, deep, 0, 0.758, 0.221, 0.132, 0.109, 0.039);
      box(g, gold, 0, 0.761, 0.244, 0.084, 0.055, 0.014);
      break;
    case 'INTP':
      for (const d of [-1, 1]) {
        const coat = group(g, 0.187 * d, 0.792, 0);
        coat.rotation.z = 0.16 * d;
        box(coat, '#f0eef4', 0, 0, 0.023, 0.176, 0.748, 0.36);
        box(coat, '#cccfdd', 0.018 * d, -0.083, 0.206, 0.132, 0.137, 0.026);
      }
      collar('#f2eeff');
      stripe(deep);
      star(g, accent, 0.173, 0.933, 0.248, 0.053);
      break;
    case 'ENTJ':
      collar(deep);
      stripe(light);
      for (const d of [-1, 1]) {
        tube(g, gold, 0.286 * d, 1.14, 0, 0.145, 0.142, 0.064, 8);
        for (let j = 0; j < 3; j++) disc(g, gold, 0.079 * d, 1.015 - j * 0.092, 0.261, 0.023, 0.032);
      }
      break;
    case 'ENTP':
      collar('#c998c3');
      stripe(deep);
      for (const d of [-1, 1]) ball(g, deep, d * 0.084, 1.116, 0.232, 0.082, 0.061, 0.052, 1, d * 0.33);
      disc(g, gold, 0, 1.116, 0.286, 0.04, 0.038);
      for (let j = 0; j < 4; j++)
        rod(
          g,
          gold,
          [0.06 + j * 0.046, 0.883 - 0.02 * Math.sin(j), 0.21],
          [0.106 + j * 0.046, 0.883 - 0.02 * Math.sin(j + 1), 0.21],
          0.009
        );
      break;
    case 'INFP':
      for (const d of [-1, 1]) {
        petal(g, cream, 0.309 * d, 0.945, 0.205, 0.049, 5);
        ball(g, deep, 0.237 * d, 0.931, 0.237, 0.046, 0.022, 0.02, 1, -d * 0.64);
      }
      break;
    case 'INFJ':
      loft(
        g,
        '#85ae58',
        [
          [0.312, 0.376, 0.281],
          [0.474, 0.332, 0.26],
          [0.94, 0.262, 0.223],
          [1.162, 0.353, 0.189],
        ],
        12
      );
      rod(g, main, [-0.238, 1.128, 0.211], [0.239, 0.684, 0.227], 0.112, 0.057, 6, true);
      stripe(deep);
      break;
    case 'ENFJ':
      loft(
        g,
        '#6e9649',
        [
          [0.201, 0.537, 0.183, 0, -0.266],
          [0.638, 0.416, 0.163, 0, -0.223],
          [1.079, 0.377, 0.143, 0, -0.146],
        ],
        12
      );
      for (const d of [-1, 1]) {
        ball(g, '#b1cb54', 0.285 * d, 1.105, 0.012, 0.164, 0.11, 0.179, 1);
        disc(g, gold, 0.187 * d, 1.082, 0.211, 0.052, 0.042);
      }
      stripe('#97b951');
      break;
    case 'ENFP':
      box(g, '#60716e', 0, 0.935, -0.288, 0.712, 0.653, 0.381);
      box(g, '#94a59b', 0, 1.177, -0.3, 0.756, 0.217, 0.401);
      for (const d of [-1, 1]) box(g, '#537361', 0.212 * d, 0.965, 0.162, 0.069, 0.444, 0.056, d * 0.161);
      tube(g, '#a3ca57', 0, 1.151, 0, 0.229, 0.32, 0.148, 9);
      box(g, cream, 0, 0.847, 0.228, 0.252, 0.188, 0.049, 0.24);
      box(g, '#75c297', 0, 0.842, 0.263, 0.066, 0.165, 0.024, 0.24);
      break;
    case 'ISTJ':
      collar(cream);
      stripe('#48515e');
      box(g, '#345264', 0, 0.949, 0.233, 0.076, 0.305, 0.041);
      box(g, '#7acdd5', 0.164, 0.987, 0.226, 0.154, 0.079, 0.026);
      break;
    case 'ISFJ': {
      const p = apron(cream, 0.459, 0.258);
      petal(p, gold, 0, 0.924, 0.051, 0.074);
      stripe(cyan);
      break;
    }
    case 'ESTJ':
      collar('#51bec1');
      stripe('#25586d');
      box(g, cream, -0.13, 0.956, 0.261, 0.149, 0.083, 0.024);
      box(g, '#284759', -0.13, 0.951, 0.278, 0.098, 0.022, 0.011);
      break;
    case 'ESFJ':
      apron('#a8e6de', 0.456, 0.228);
      for (let d of [-1, 1])
        ball(g, '#ff917c', 0.091 * d, 1.117, 0.257, 0.106, 0.091, 0.047, 1, d * 0.524);
      disc(g, gold, 0, 1.115, 0.317, 0.04, 0.042);
      break;
    case 'ISTP':
      stripe('#72503b');
      for (let j = 0; j < 3; j++) box(g, oak, -0.164 + j * 0.163, 0.694, 0.219, 0.134, 0.175, 0.074);
      box(g, '#596675', 0.202, 0.783, 0.287, 0.04, 0.32, 0.04, -0.329);
      box(g, '#63707e', 0.262, 0.946, 0.282, 0.186, 0.076, 0.067, -0.331);
      break;
    case 'ISFP':
      apron('#ac6a24', 0.476, 0.228);
      for (let j = 0; j < 4; j++)
        disc(
          g,
          ['#f16953', '#53cbc0', '#ffd842', '#fff3cf'][j],
          -0.142 + 0.085 * j,
          0.802 - 0.049 * (j % 3),
          0.334,
          0.03 + 0.007 * j,
          0.019
        );
      break;
    case 'ESTP':
      collar('#ffd344');
      box(g, '#fff4c2', 0, 0.975, 0.21, 0.152, 0.448, 0.044);
      rod(g, deep, [0.246, 1.147, 0.244], [-0.256, 0.644, 0.277], 0.048, 0.023, 5, true);
      box(g, '#60566a', -0.205, 0.631, 0.221, 0.294, 0.185, 0.162, -0.172);
      box(g, cream, -0.197, 0.639, 0.311, 0.145, 0.044, 0.01, -0.172);
      break;
    case 'ESFP':
      tube(g, '#fac539', 0, 0.511, 0, 0.326, 0.438, 0.189, 12).scale.z *= 0.86;
      stripe('#803f25');
      star(g, cream, 0, 1.004, 0.228, 0.116);
      for (const d of [-1, 1]) ball(g, gold, 0.272 * d, 1.061, 0.014, 0.146, 0.136, 0.147, 1);
      break;
  }
}
// 随左手运动的小道具
function handProp(arm, id) {
  const o = group(arm, -0.063, -0.478, 0.044),
    gold = '#ffbe43',
    cream = '#fff1cf',
    oak = '#955333';
  o.rotation.x = -0.069;
  if (id === 'INTJ' || id === 'ISTJ' || id === 'ESTJ' || id === 'ENFJ' || id === 'INFJ') {
    box(
      o,
      id === 'INTJ' ? '#6f5493' : id === 'INFJ' ? cream : '#426579',
      -0.036,
      0.099,
      0.126,
      0.311,
      0.431,
      0.081,
      -0.23
    );
    box(o, cream, -0.03, 0.109, 0.172, 0.254, 0.337, 0.021, -0.23);
    for (let j = 0; j < 3; j++)
      box(
        o,
        j === 0 ? gold : '#779eaf',
        -0.052 + j * 0.014,
        0.188 - j * 0.066,
        0.186,
        0.14,
        0.02,
        0.009,
        -0.23
      );
  } else if (id === 'INTP') {
    ball(o, '#d6e6ee', 0, 0.151, 0.103, 0.129, 0.147, 0.123, 1);
    ball(o, '#ac72dd', 0, 0.098, 0.129, 0.133, 0.095, 0.131, 1);
    tube(o, cream, 0, 0.313, 0.107, 0.061, 0.057, 0.211, 9);
    tube(o, oak, 0, 0.436, 0.107, 0.067, 0.062, 0.065, 9);
  } else if (id === 'ISFP') {
    const p = group(o, -0.042, 0.037, 0.076);
    ball(p, '#f8cd72', 0, 0, 0, 0.236, 0.182, 0.063, 1, 0.391);
    for (let i = 0; i < 5; i++)
      ball(
        p,
        ['#f25c60', '#67b1d8', '#f7be36', '#da856f', '#4e9c6d'][i],
        Math.sin(i * 1.07) * 0.164,
        Math.cos(i * 1.07) * 0.11,
        0.054,
        0.04,
        0.04,
        0.019
      );
  } else if (id === 'ISFJ') {
    bakeryLoaf(o, 0, 0.018, 0.148, 0.572);
  } else if (id === 'ESTP') {
    const p = group(o, -0.071, 0.111, 0);
    p.rotation.z = -0.17;
    box(p, '#31665f', 0, 0, 0, 0.214, 0.663, 0.083);
    for (let d of [-1, 1]) {
      disc(p, '#31665f', 0, d * 0.321, 0, 0.107, 0.083);
      for (let k of [-1, 1]) ball(p, gold, 0.106 * k, d * 0.249, 0.066, 0.05);
    }
    star(p, cream, 0, 0, 0.057, 0.086);
  } else if (id === 'ESFP') {
    tube(o, '#605268', 0, 0.102, 0.022, 0.034, 0.044, 0.326);
    ball(o, '#88512f', 0, 0.298, 0.021, 0.112, 0.126, 0.111, 1);
    tube(o, gold, 0, 0.264, 0.026, 0.111, 0.116, 0.052, 12);
  } else if (id === 'ISTP' || id === 'ENTJ' || id === 'ENTP') {
    const p = group(o, -0.03, 0, 0.045);
    p.rotation.z = 0.26;
    rod(p, id === 'ISTP' ? oak : '#42475e', [0, -0.146, 0], [0, 0.438, 0], 0.038, 0.028);
    if (id === 'ISTP') box(p, '#78818b', 0, 0.429, 0, 0.291, 0.132, 0.134);
    else if (id === 'ENTP') ball(p, gold, 0, 0.477, 0, 0.087, 0.129, 0.085, 1);
    else ball(p, gold, 0, 0.439, 0, 0.049);
  }
}

// 四组各有一套共享造型。发色、发饰、配色继续从当前人格读取。
function sharedHair(face, spec) {
  const [dark, light] = spec.style,
    [deep, main, pale, , , , accent] = spec.colors;
  const gold = '#ffce5a',
    cream = '#fffbdf';
  switch (spec.group) {
    case 0: {
      const tie = group(face, 0.562, 0.141, -0.19);
      tie.rotation.z = 0.394;
      for (let k = 0; k < 3; k++)
        ball(
          tie,
          k === 1 ? dark : light,
          0.069 * k,
          -0.238 * k - 0.078,
          -0.052 * k,
          0.203 - 0.014 * k,
          0.236,
          0.232,
          1,
          -0.47
        );
      ring(tie, gold, 0, 0.016, 0.025, 0.202, 0.033).rotation.x = PI / 2;
      star(face, gold, 0.563, 0.198, 0.324, 0.127);
      star(face, cream, 0.396, 0.31, 0.47, 0.065);
      break;
    }
    case 1:
      for (const d of [-1, 1]) {
        for (let j = 0; j < 5; j++) {
          const x = d * (0.558 + 0.059 * Math.sin(0.966 * j) + 0.037 * (j % 2)),
            y = -0.145 - 0.14 * j,
            r = 0.147 - 0.012 * j;
          ball(
            face,
            j % 2 ? dark : light,
            x,
            y,
            0.037 * j,
            r,
            0.156,
            0.142,
            1,
            d * (j % 2 ? 0.459 : -0.39)
          );
          ball(
            face,
            j % 2 ? light : dark,
            x - 0.073 * d,
            y - 0.024,
            0.037 * j + 0.055,
            r * 0.79,
            0.118,
            0.093,
            1,
            d * (j % 2 ? -0.41 : 0.51)
          );
        }
        ball(face, light, 0.525 * d, -0.913, 0.171, 0.093, 0.147, 0.081, 1, -d * 0.251);
        tube(face, deep, 0.525 * d, -0.807, 0.145, 0.093, 0.085, 0.058, 9);
        petal(face, cream, 0.522 * d, -0.813, 0.242, 0.083, 5);
      }
      break;
    case 2:
      for (const d of [-1, 1]) {
        ball(face, dark, d * 0.433, -0.285, -0.328, 0.267, 0.269, 0.277, 1);
        ball(face, light, d * 0.524, -0.298, -0.231, 0.195, 0.183, 0.213, 1);
        const bow = group(face, 0.598 * d, -0.186, -0.052);
        bow.rotation.y = d * 0.533;
        for (let i of [-1, 1]) {
          ball(bow, pale, i * 0.088, 0, 0, 0.095, 0.071, 0.03, 1, 0.433 * i);
          box(bow, main, 0.047 * i, -0.104, 0, 0.061, 0.182, 0.036, i * 0.403);
        }
        ball(bow, cream, 0, 0, 0.029, 0.046);
      }
      break;
    case 3:
      for (let j = -3; j <= 3; j++) {
        const x = j * 0.153,
          y = 0.62 - 0.019 * j * j;
        loft(
          face,
          j % 2 ? dark : light,
          [
            [y - 0.335, 0.179, 0.219, x, -0.086],
            [y - 0.118, 0.137, 0.142, x + 0.127, -0.059],
            [y + 0.169, 0.006, 0.006, x + 0.308, -0.121],
          ],
          7
        );
      }
      for (let d of [-1, 1])
        for (let j = 0; j < 2; j++) {
          loft(
            face,
            j === 0 ? light : dark,
            [
              [-0.082 - 0.134 * j, 0.009, 0.014, d * 0.77, -0.102],
              [0.064 - 0.133 * j, 0.149, 0.171, 0.557 * d, -0.103],
              [0.272 - 0.123 * j, 0.138, 0.168, d * 0.479, -0.08],
            ],
            7
          );
        }
      break;
  }
}
function sharedSuit(g, spec) {
  const [deep, main, light, pale, , , accent] = spec.colors,
    gold = '#ffd669',
    cream = '#fff7db';
  switch (spec.group) {
    case 0: {
      loft(
        g,
        deep,
        [
          [0.316, 0.427, 0.291],
          [0.713, 0.278, 0.212],
          [1.084, 0.315, 0.191],
          [1.148, 0.239, 0.166],
        ],
        12
      );
      for (const d of [-1, 1]) {
        rod(g, light, [d * 0.014, 0.748, 0.217], [d * 0.216, 1.155, 0.126], 0.051, 0.075, 5, true);
        rod(g, pale, [d * 0.018, 0.746, 0.206], [d * 0.13, 0.315, 0.279], 0.022, 0.054, 5, true);
      }
      tube(g, main, 0, 0.72, 0, 0.288, 0.295, 0.087, 12).scale.z *= 0.81;
      star(g, gold, 0, 0.743, 0.249, 0.092);
      for (let j = 0; j < 4; j++)
        star(
          g,
          j % 2 ? pale : gold,
          -0.067 + 0.111 * j,
          0.559 - 0.093 * (j % 2),
          0.263 - 0.018 * j,
          0.038
        );
      break;
    }
    case 1:
      loft(
        g,
        '#80b75f',
        [
          [0.888, 0.492, 0.298],
          [1.097, 0.391, 0.262],
          [1.167, 0.247, 0.169],
        ],
        10
      );
      tube(g, cream, 0, 1.155, 0, 0.207, 0.306, 0.143, 12).scale.z *= 0.871;
      for (let j = -3; j <= 3; j++) {
        const a = j * 0.371;
        ball(
          g,
          j % 2 ? '#cee991' : '#539964',
          Math.sin(a) * 0.473,
          0.919 - 0.061 * Math.cos(a),
          Math.cos(a) * 0.283,
          0.086,
          0.165,
          0.045,
          1,
          -a * 0.447
        );
      }
      petal(g, cream, 0, 1.062, 0.289, 0.108);
      break;
    case 2:
      for (const d of [-1, 1]) {
        box(g, pale, d * 0.113, 1.055, 0.151, 0.121, 0.338, 0.053, -d * 0.743);
        box(g, deep, d * 0.123, 1.075, 0.179, 0.033, 0.352, 0.02, -d * 0.742);
        box(g, '#ea805e', d * 0.049, 0.835, 0.194, 0.078, 0.206, 0.053, d * 0.272);
      }
      ball(g, '#ffbb72', 0, 0.941, 0.227, 0.065, 0.064, 0.048, 1);
      for (let j = 0; j < 2; j++) tube(g, cream, 0, 0.636 + 0.062 * j, 0, 0.252, 0.256, 0.035, 12);
      star(g, cream, 0.198, 0.943, 0.167, 0.051);
      break;
    case 3:
      tube(g, cream, 0, 1.163, 0, 0.131, 0.193, 0.107);
      for (const d of [-1, 1]) {
        box(g, deep, 0.146 * d, 1.043, 0.143, 0.11, 0.363, 0.046, -d * 0.25);
        box(g, cream, 0.146 * d, 1.043, 0.173, 0.037, 0.363, 0.026, -d * 0.25);
      }
      box(g, main, 0, 0.875, 0.177, 0.259, 0.285, 0.063);
      ring(g, cream, -0.057, 0.877, 0.215, 0.044, 0.013, 9).scale.y *= 1.509;
      box(g, cream, 0.062, 0.877, 0.218, 0.027, 0.147, 0.013);
      box(g, cream, 0.043, 0.936, 0.218, 0.056, 0.022, 0.012, 0.545);
      tube(g, deep, 0, 0.687, 0, 0.266, 0.271, 0.068);
      break;
  }
}
