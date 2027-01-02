// 角色预览、头像和小镇场景共用同一个发型构造器，所有尺寸都相对于头部中心。
function buildHair(face, spec, gender, index) {
  const { id } = spec,
    [, model] = hairDesign(spec, gender, index);
  const customCut = index === wardrobe.hair.signature,
    groupCut = index === wardrobe.hair.groupStart + spec.group;
  const hair = customCut ? ({ INFP: 0, ISFJ: 2, ESFP: 2 }[id] ?? -1) : index;
  const [dark, mid] = spec.style,
    main = spec.colors[1],
    accent = spec.colors[6];
  // 后发和刘海使用逐层改变中心位置的截面。发色跟随人格，不随服装更换。
  const hz = gender ? 0.018 : 0;
  const base = model === 'crew' ? group(face) : face;
  if (base !== face) {
    base.scale.set(0.982, 0.811, 0.987);
    base.position.y = -0.006;
  }
  loft(
    base,
    dark,
    [
      [-0.44, 0.31, 0.21, 0, -0.19],
      [-0.26, 0.559, 0.33, 0, -0.181],
      [0.07, 0.632, 0.426, 0, -0.116],
      [0.308, 0.601, 0.47, 0, -0.079],
      [0.482, 0.451, 0.39, 0, -0.055],
      [0.57, 0.237, 0.24],
      [0.598, 0.05, 0.05],
    ],
    14
  );
  loft(
    base,
    mid,
    [
      [0.148, 0.625, 0.548, 0, -0.01],
      [0.308, 0.613, 0.55],
      [0.475, 0.493, 0.457, -0.012],
      [0.588, 0.298, 0.29, -0.029],
      [0.618, 0.09, 0.101, -0.055],
    ],
    14
  );
  if (model) {
    sculptHair(face, spec, model);
    return;
  }
  const fringe = [
    [-0.5, 0.13, -0.396, 0.18],
    [-0.29, 0.19, -0.15, 0.12],
    [-0.065, 0.191, 0.12, 0.087],
    [0.225, 0.178, 0.238, 0.134],
    [0.425, 0.131, 0.36, 0.098],
  ];
  if (customCut && id !== 'INFP') specialCut(face, spec);
  else
    fringe.forEach(([ex, w, sx, bottom], i) => {
      const z = 0.568 - 0.72 * ex * ex;
      loft(
        face,
        i === 1 || i === 4 ? mid : i === 2 ? dark : mid,
        [
          [bottom - 0.074 + hz + (hair === 1 ? 0.052 : 0), 0.005, 0.009, ex, z - 0.006],
          [bottom + 0.01 + hz, w * 0.69, 0.067, ex * 0.76 + sx * 0.24, z + 0.01],
          [0.314, w, 0.089, sx, 0.49 - 0.68 * sx * sx],
          [0.478, w * 0.71, 0.05, sx * 0.77, 0.388 - 0.43 * sx * sx],
          [0.577, 0.031, 0.031, sx * 0.38, 0.204],
        ],
        7
      );
    });
  for (const s of [-1, 1]) {
    const end = hair === 0 ? -0.55 : hair === 2 ? -0.375 : hair === 4 ? -0.247 : -0.118;
    loft(
      face,
      mid,
      [
        [end, 0.014, 0.018, 0.48 * s, 0.225],
        [end + 0.14, 0.082, 0.12, 0.527 * s, 0.228],
        [0.127, 0.109, 0.162, 0.518 * s, 0.261],
        [0.36, 0.105, 0.141, 0.43 * s, 0.234],
        [0.5, 0.063, 0.076, 0.3 * s, 0.17],
      ],
      8
    );
    if (hair === 0 || hair === 2) {
      const b = hair === 0 ? -1.04 : -0.49;
      loft(
        face,
        dark,
        [
          [b, 0.027, 0.065, 0.477 * s, -0.218],
          [b + 0.115, 0.155, 0.223, 0.476 * s, -0.22],
          [-0.337, 0.16, 0.23, 0.47 * s, -0.204],
          [0.032, 0.157, 0.284, 0.48 * s, -0.162],
          [0.294, 0.131, 0.216, 0.436 * s, -0.139],
        ],
        9
      );
      loft(
        face,
        mid,
        [
          [b + 0.051, 0.02, 0.036, 0.7 * s, -0.047],
          [b + 0.21, 0.104, 0.178, 0.551 * s, -0.091],
          [-0.288, 0.11, 0.196, 0.555 * s, -0.078],
          [0.028, 0.072, 0.17, 0.56 * s, -0.086],
        ],
        7
      );
    }
    if (hair === 4)
      for (let i = 0; i < 3; i++)
        ball(
          face,
          i === 1 ? dark : mid,
          s * (0.515 + 0.05 * Math.sin(i)),
          0.257 - i * 0.207,
          -0.042,
          0.173,
          0.194,
          0.261,
          1
        );
  }
  if (hair === 0)
    loft(face, dark, [
      [-0.99, 0.24, 0.122, 0, -0.394],
      [-0.795, 0.52, 0.2, 0, -0.344],
      [-0.226, 0.521, 0.28, 0, -0.3],
      [0.081, 0.525, 0.278, 0, -0.29],
    ]);
  if (hair === 1 || hair === 4) {
    for (let i = -2; i <= 2; i++)
      ball(face, mid, i * 0.2, 0.477 - 0.032 * i * i, 0.093, 0.167, 0.18, 0.23, 1, -0.5);
    loft(
      face,
      mid,
      [
        [0.51, 0.13, 0.14, 0, 0.03],
        [0.646, 0.093, 0.075, 0.107, 0.026],
        [0.74, 0.006, 0.005, 0.217, 0.041],
      ],
      6
    );
  }
  if (groupCut) sharedHair(face, spec);
  if (hair === 3 && ['ISFJ', 'ISFP', 'ESFP'].includes(id)) {
    const bun = group(face, 0.473, 0.458, -0.384);
    ball(bun, dark, 0, 0, 0, 0.264, 0.279, 0.287, 1);
    ball(bun, mid, 0.121, 0.098, 0.017, 0.227, 0.221, 0.238, 1);
    ring(bun, accent, -0.08, -0.094, 0.013, 0.231, 0.029).rotation.x = PI / 2;
  } else if (hair === 3) {
    ball(face, main, 0, 0.527, -0.27, 0.275, 0.165, 0.285, 1);
    ball(face, dark, 0, 0.673, -0.324, 0.342, 0.314, 0.302, 1);
    ball(face, mid, -0.056, 0.766, -0.294, 0.29, 0.235, 0.224, 1);
    ring(face, accent, 0, 0.599, -0.265, 0.252, 0.035).rotation.x = PI / 2;
  }
}

// 发束沿弧线逐截面生成。横向宽度和纵深单独控制，侧面、背面转过去也有完整的厚度。
function hairStrand(parent, color, knots) {
  const pts = [],
    idx = [],
    n = 8;
  for (let j = 0; j < knots.length; j++) {
    const [x, y, z, w, d] = knots[j],
      a = knots[Math.max(j - 1, 0)],
      b = knots[Math.min(j + 1, knots.length - 1)];
    const angle = Math.atan2(b[1] - a[1], b[0] - a[0]);
    const nx = -Math.sin(angle),
      ny = Math.cos(angle);
    for (let k = 0; k < n; k++) {
      const t = (TAU * k) / n,
        off = w * Math.cos(t);
      pts.push(x + nx * off, y + ny * off, z + d * Math.sin(t));
      const u = j * n + k,
        v = j * n + ((k + 1) % n);
      if (j) idx.push(u - n, v - n, u, v - n, v, u);
    }
  }
  const last = (knots.length - 1) * n;
  for (let i = 1; i < n - 1; i++) idx.push(0, i + 1, i, last, last + i, last + i + 1);
  const g = new T.BufferGeometry();
  g.setAttribute('position', new T.Float32BufferAttribute(pts, 3));
  g.setIndex(idx);
  return solid(parent, g, color, 0, 0, 0);
}

function sculptHair(g, p, model) {
  const [dark, mid] = p.style,
    [deep, main, light, pale, , , accent] = p.colors;
  const shine = '#fff1bc',
    gold = '#ffca48',
    cream = '#fff6e6',
    sides = [-1, 1];
  const curl = (x, y, z, w, h, d, c = mid, rz = 0) => ball(g, c, x, y, z, w, h, d, 1, rz);
  const strand = (path, c = mid) => hairStrand(g, c, path);
  function bang(x0, x, y, w, c = mid, tilt = 0) {
    const sx = (x + x0) * 0.5 + tilt;
    strand(
      [
        [x0 * 0.56, 0.554, 0.228, w * 0.45, 0.068],
        [x0, 0.423, 0.447 - x0 * x0 * 0.59, w, 0.117],
        [sx, 0.259, 0.524 - sx * sx * 0.619, w * 0.92, 0.102],
        [x * 0.89 + 0.11 * sx, y + 0.084, 0.543 - x * x * 0.714, w * 0.58, 0.071],
        [x, y, 0.546 - x * x * 0.684, 0.007, 0.009],
      ],
      c
    );
  }
  function fringe(kind = 'side', dir = 1) {
    if (kind === 'part') {
      for (const d of sides) {
        bang(0.051 * d, 0.372 * d, -0.022, 0.181, mid, -0.066 * d);
        bang(0.298 * d, 0.534 * d, -0.061, 0.174, dark, -0.037 * d);
        curl(0.213 * d, 0.464, 0.261, 0.293, 0.196, 0.245, mid, 0.161 * d);
      }
    } else if (kind === 'straight') {
      for (let i = -3; i <= 3; i++) {
        const x = i * 0.148,
          z = 0.543 - 0.751 * x * x;
        loft(
          g,
          i % 3 ? mid : dark,
          [
            [0.088 + 0.013 * (i % 2), 0.084, 0.031, x, z],
            [0.227, 0.092, 0.064, x * 0.985, z],
            [0.426, 0.11, 0.118, x * 0.858, 0.427 - 0.519 * x * x],
            [0.58, 0.037, 0.046, x * 0.519, 0.203],
          ],
          7
        );
      }
    } else if (kind === 'fluffy') {
      for (let i = -3; i <= 3; i++) {
        const x = 0.143 * i;
        bang(
          x - 0.025,
          x + 0.05 * Math.cos(i * 1.67),
          0.062 + 0.052 * Math.cos(2.115 * i),
          0.136,
          i === -2 || i === 1 ? dark : mid
        );
      }
    } else if (kind === 'short') {
      for (let k = -3; k <= 3; k++)
        bang(
          k * 0.124,
          k * 0.136 + 0.062 * dir,
          0.171 + 0.038 * Math.cos(3 * k),
          0.121,
          Math.abs(k) === 2 ? dark : mid
        );
    } else {
      bang(0.073 * dir, -0.361 * dir, -0.009, 0.208, mid);
      bang(0.217 * dir, -0.104 * dir, 0.116, 0.183);
      bang(-0.218 * dir, -0.492 * dir, -0.062, 0.172, dark);
      bang(0.283 * dir, 0.462 * dir, 0.051, 0.187);
      curl(0.061 * dir, 0.447, 0.234, 0.432, 0.196, 0.267, mid, 0.228 * dir);
    }
  }
  function sideswept(end = -0.225) {
    for (const d of sides)
      strand([
        [d * 0.332, 0.443, 0.227, 0.114, 0.15],
        [d * 0.502, 0.254, 0.239, 0.123, 0.177],
        [d * 0.542, 0.004, 0.215, 0.09, 0.106],
        [0.49 * d, end, 0.213, 0.009, 0.018],
      ]);
  }
  function ribbon(x, y, z, s, angle = 0, c = accent) {
    const b = group(g, x, y, z);
    b.rotation.z = angle;
    b.scale.setScalar(s);
    for (const d of sides) {
      ball(b, c, 0.114 * d, 0.029, 0, 0.126, 0.112, 0.061, 1, d * 0.384);
      ball(b, cream, 0.143 * d, 0.046, 0.051, 0.028, 0.077, 0.012, 1, d * 0.27);
      box(b, c, d * 0.074, -0.106, -0.025, 0.094, 0.244, 0.044, d * 0.415);
    }
    ball(b, gold, 0, 0, 0.049, 0.063, 0.068, 0.046, 1);
  }
  function bun(x, y, z, r, angle = 0) {
    curl(x, y, z, r, r * 0.948, r * 1.02, dark, angle);
    curl(x - 0.02, y + r * 0.147, z + r * 0.27, r * 0.938, r * 0.819, r * 0.821, mid, angle);
    curl(x + r * 0.356, y + r * 0.27, z + r * 0.571, r * 0.441, r * 0.673, r * 0.489, mid, angle - 0.588);
  }
  function pony(d, h, size, reach) {
    const x = d * 0.502,
      z = -0.228;
    curl(x, h, z, 0.201, 0.174, 0.234, dark);
    strand([
      [x, h, z, 0.087, 0.125],
      [d * 0.688, h + 0.025, z, 0.139, 0.157],
      [d * (0.698 + reach * 0.38), h - size * 0.199, z - 0.062, 0.193, 0.184],
      [d * (0.749 + reach * 0.53), h - size * 0.574, z - 0.084, 0.156, 0.167],
      [d * (0.801 + reach * 0.82), h - size * 0.851, z - 0.068, 0.117, 0.12],
      [d * (0.785 + reach), h - size, z + 0.017, 0.012, 0.012],
    ]);
    strand(
      [
        [d * 0.616, h, z - 0.067, 0.061, 0.111],
        [d * (0.673 + reach * 0.33), h - size * 0.213, -0.324, 0.132, 0.177],
        [d * (0.657 + reach * 0.45), h - size * 0.541, -0.342, 0.118, 0.172],
        [d * (0.672 + reach * 0.414), h - size * 0.944, -0.292, 0.015, 0.011],
      ],
      dark
    );
  }
  function halfLength(end, flare = 0) {
    loft(
      g,
      dark,
      [
        [end + 0.02, 0.502 + flare, 0.172, 0, -0.279],
        [end + 0.16, 0.637 + flare, 0.243, 0, -0.243],
        [-0.238, 0.643, 0.286, 0, -0.212],
        [0.154, 0.604, 0.355, 0, -0.156],
      ],
      12
    );
    for (const d of sides) {
      strand([
        [0.389 * d, 0.367, -0.009, 0.144, 0.173],
        [d * 0.524, 0.099, -0.049, 0.143, 0.182],
        [d * 0.552, end * 0.456, -0.064, 0.169, 0.206],
        [d * (0.533 + flare), end + 0.123, -0.034, 0.159, 0.196],
        [d * (0.603 + flare), end, -0.049, 0.024, 0.034],
      ]);
    }
  }
  function waves(end, amp = 0.087) {
    halfLength(end, 0.021);
    for (const d of sides) {
      for (let k = 0; k < 5; k++) {
        const x = d * (0.571 + amp * Math.sin(k * 1.94));
        curl(
          x,
          0.118 + ((end + 0.039) * k) / 5,
          -0.016,
          0.184,
          0.262,
          0.208,
          k === 2 ? dark : mid,
          Math.cos(k * 1.94) * d * 0.715
        );
      }
      strand([
        [0.483 * d, 0.209, 0.152, 0.108, 0.112],
        [0.606 * d, -0.069, 0.149, 0.134, 0.145],
        [0.557 * d, end * 0.322, 0.134, 0.098, 0.122],
        [0.454 * d, end * 0.504, 0.14, 0.086, 0.091],
        [0.558 * d, end * 0.681, 0.123, 0.079, 0.099],
        [d * 0.681, end * 0.773, 0.143, 0.012, 0.018],
      ]);
    }
  }
  function plait(d, length = 6, offset = 0) {
    curl(0.546 * d, -0.159, -0.092, 0.192, 0.228, 0.286, dark);
    for (let k = 0; k < length; k++) {
      const y = -0.214 - k * 0.125,
        x = (0.592 + 0.063 * Math.sin(k * 0.677) + offset) * d,
        r = 0.114 - k * 0.008,
        z = 0.032 + k * 0.045;
      for (const q of sides)
        curl(x + 0.052 * q, y, z + 0.027 * q, r, 0.122, 0.119, q === d ? mid : dark, 0.691 * q);
    }
    const by = -0.164 - length * 0.125,
      bx = d * (0.592 + 0.063 * Math.sin((length - 1) * 0.677) + offset),
      bz = 0.032 + length * 0.045;
    strand([
      [bx, by + 0.09, bz, 0.063, 0.073],
      [bx, by - 0.091, bz, 0.098, 0.093],
      [bx + d * 0.069, by - 0.267, bz, 0.016, 0.012],
    ]);
    ribbon(bx, by, bz + 0.095, 0.581, 0.052, main);
  }
  function flicks(n, dx, h, base = 0.494) {
    for (let k = 0; k < n; k++) {
      const f = (k * 2) / (n - 1) - 1,
        x = 0.462 * f,
        y = base - 0.137 * f * f;
      const tip = y + h * (0.756 + 0.261 * Math.cos(k * 2.418));
      strand(
        [
          [x * 0.843, y - 0.203, 0.094, 0.16, 0.192],
          [x, y - 0.039, 0.077, 0.148, 0.196],
          [x + dx * 0.37, y + 0.088, 0.042, 0.092, 0.123],
          [x + dx + 0.056 * f, tip, 0.061, 0.006, 0.008],
        ],
        k % 3 === 1 ? dark : mid
      );
    }
  }
  function tuft(d) {
    strand([
      [0, 0.49, 0.081, 0.114, 0.089],
      [0.054 * d, 0.693, 0.074, 0.102, 0.071],
      [0.173 * d, 0.808, 0.057, 0.056, 0.047],
      [0.317 * d, 0.788, 0.049, 0.002, 0.006],
    ]);
  }
  function puff(radius = 0.144) {
    for (let j = -3; j <= 3; j++) {
      const x = j * 0.162;
      curl(
        x,
        0.325 - 0.111 * (j / 3) ** 2,
        0.413 - 0.813 * x * x,
        radius,
        radius * 1.172,
        0.167,
        j % 3 ? mid : dark,
        0.428 * j
      );
    }
    for (let j = -2; j <= 2; j++)
      curl(
        j * 0.215,
        0.572 - 0.026 * j * j,
        0.15,
        radius * 1.367,
        radius * 1.332,
        0.274,
        j === -1 ? dark : mid
      );
    for (const d of sides) curl(d * 0.527, 0.163, -0.056, 0.183, 0.272, 0.291, mid);
  }
  function tailLayers(y) {
    for (const d of sides) {
      for (let k = 0; k < 3; k++) {
        const top = 0.079 - k * 0.132,
          bottom = y - 0.111 * k;
        strand(
          [
            [0.491 * d, top, -0.197, 0.12, 0.179],
            [d * 0.557, top - 0.147, -0.163, 0.149, 0.226],
            [0.531 * d, bottom + 0.126, -0.199, 0.122, 0.145],
            [(0.742 - 0.057 * k) * d, bottom, -0.122, 0.007, 0.013],
          ],
          k === 1 ? mid : dark
        );
      }
    }
    loft(
      g,
      dark,
      [
        [y - 0.232, 0.274, 0.128, 0, -0.356],
        [-0.439, 0.441, 0.196, 0, -0.323],
        [-0.143, 0.51, 0.25, 0, -0.296],
      ],
      9
    );
  }
  function pompadour(d = 1, amount = 1) {
    for (let j = 0; j < 3; j++) {
      const x = (0.311 - 0.223 * j) * d,
        h = 0.519 + (0.277 - 0.053 * j) * amount;
      strand(
        [
          [x, 0.326, 0.336, 0.177, 0.171],
          [x, 0.486, 0.334, 0.177, 0.203],
          [x - 0.158 * d, h - 0.078, 0.293, 0.141, 0.188],
          [x - 0.377 * d, h - 0.019, 0.248, 0.083, 0.125],
          [x - 0.461 * d, h - 0.139, 0.24, 0.008, 0.018],
        ],
        j === 1 ? dark : mid
      );
    }
  }

  // 额发、后发和发饰均属于头部节点，跟随动作和三维预览一起转动。
  switch (model) {
    case 'peach':
      fringe('fluffy');
      sideswept(-0.364);
      for (const d of sides) {
        bun(0.506 * d, 0.541, -0.128, 0.293, -d * 0.257);
        ribbon(0.594 * d, 0.368, 0.14, 0.65, -d * 0.299, light);
      }
      break;
    case 'ponytail':
      fringe('side');
      sideswept(-0.385);
      pony(1, 0.525, 1.315, 0.181);
      ribbon(0.566, 0.514, 0.069, 0.923, -0.521, main);
      break;
    case 'princess':
      fringe('straight');
      halfLength(-1.092);
      for (const d of sides) {
        loft(
          g,
          mid,
          [
            [-0.413, 0.105, 0.068, d * 0.481, 0.183],
            [0.156, 0.123, 0.171, d * 0.498, 0.211],
            [0.354, 0.102, 0.111, d * 0.446, 0.187],
          ],
          8
        );
        for (let j = 0; j < 2; j++)
          box(g, gold, 0.556 * d, 0.057 + j * 0.071, 0.365, 0.139, 0.022, 0.029, d * 0.198);
      }
      break;
    case 'waves':
      fringe('part');
      waves(-1.059, 0.106);
      break;
    case 'braid':
      fringe('side', -1);
      sideswept(-0.39);
      plait(1);
      curl(-0.516, -0.156, -0.18, 0.133, 0.221, 0.226, dark);
      break;
    case 'flip':
      fringe('part');
      sideswept(-0.132);
      for (const d of sides) {
        strand([
          [0.398 * d, 0.35, -0.034, 0.172, 0.208],
          [0.542 * d, 0.042, -0.091, 0.154, 0.262],
          [0.577 * d, -0.193, -0.076, 0.144, 0.228],
          [0.679 * d, -0.321, -0.033, 0.08, 0.122],
          [0.832 * d, -0.254, 0.016, 0.013, 0.011],
        ]);
        strand(
          [
            [d * 0.472, 0.167, 0.111, 0.093, 0.124],
            [d * 0.545, -0.126, 0.16, 0.103, 0.114],
            [d * 0.634, -0.343, 0.116, 0.066, 0.087],
            [d * 0.721, -0.439, 0.087, 0.007, 0.007],
          ],
          dark
        );
      }
      break;
    case 'twintails':
      fringe('straight');
      sideswept(-0.301);
      for (const d of sides) {
        pony(d, 0.267, 1.187, 0.054);
        star(g, gold, 0.638 * d, 0.283, 0.055, 0.139);
        star(g, cream, 0.714 * d, 0.158, 0.018, 0.071);
      }
      break;
    case 'chignon':
      fringe('part');
      sideswept(-0.441);
      bun(-0.494, -0.254, -0.306, 0.314);
      for (let j = 0; j < 3; j++)
        petal(
          g,
          j === 1 ? cream : pale,
          -0.591 - j * 0.062,
          -0.113 - j * 0.107,
          0.085,
          0.099 - j * 0.014
        );
      rod(g, gold, [-0.398, -0.503, -0.273], [-0.842, 0.053, -0.205], 0.016);
      curl(-0.842, 0.063, -0.205, 0.051, 0.053, 0.064, accent);
      break;
    case 'ribbon':
      fringe('fluffy');
      halfLength(-0.999, 0.054);
      sideswept(-0.38);
      ribbon(0, 0.682, -0.312, 1.704, 0, main);
      for (const d of sides)
        strand([
          [0.48 * d, 0.24, 0.133, 0.108, 0.139],
          [0.562 * d, -0.143, 0.156, 0.086, 0.097],
          [0.522 * d, -0.552, 0.159, 0.012, 0.01],
        ]);
      break;
    case 'parted':
      fringe('part');
      sideswept(-0.111);
      for (const d of sides)
        strand([
          [0.024 * d, 0.547, 0.198, 0.128, 0.177],
          [0.189 * d, 0.597, 0.253, 0.118, 0.196],
          [0.438 * d, 0.446, 0.23, 0.116, 0.192],
          [d * 0.616, 0.207, 0.067, 0.013, 0.011],
        ]);
      break;
    case 'crew':
      for (const d of sides) {
        strand(
          [
            [0.402 * d, 0.296, 0.189, 0.147, 0.138],
            [0.527 * d, 0.187, 0.219, 0.109, 0.103],
            [0.547 * d, -0.016, 0.179, 0.037, 0.083],
          ],
          dark
        );
        for (let j = 0; j < 2; j++)
          box(g, pale, 0.563 * d, 0.122 + j * 0.062, 0.295, 0.084, 0.016, 0.018, -d * 0.425);
      }
      for (let i = -4; i <= 4; i++) {
        const x = i * 0.106;
        strand([
          [x * 0.824, 0.348, 0.381 - 0.575 * x * x, 0.087, 0.113],
          [x, 0.181, 0.51 - 0.778 * x * x, 0.071, 0.048],
          [x + 0.019, 0.122 + 0.036 * Math.cos(i * 2), 0.538 - 0.783 * x * x, 0.024, 0.009],
        ]);
      }
      break;
    case 'quiff':
      fringe('short');
      pompadour(1, 1.16);
      sideswept(-0.056);
      break;
    case 'curls':
      puff(0.161);
      for (const d of sides)
        for (let k = 0; k < 3; k++)
          curl(d * (0.524 - 0.137 * k), 0.349 + 0.109 * k, -0.221, 0.18, 0.206, 0.245, mid);
      break;
    case 'knot':
      fringe('short');
      sideswept(-0.112);
      bun(0, 0.698, -0.239, 0.239);
      tube(g, deep, 0, 0.583, -0.214, 0.206, 0.237, 0.075);
      ring(g, gold, 0, 0.608, -0.214, 0.228, 0.021).rotation.x = PI / 2;
      break;
    case 'wolf':
      fringe('fluffy');
      tailLayers(-0.487);
      sideswept(-0.251);
      for (const d of sides)
        strand([
          [d * 0.471, 0.316, 0.077, 0.165, 0.171],
          [d * 0.583, 0.078, 0.114, 0.133, 0.136],
          [d * 0.669, -0.151, 0.132, 0.111, 0.134],
          [d * 0.805, -0.193, 0.118, 0.009, 0.01],
        ]);
      break;
    case 'bowl':
      fringe('straight');
      loft(
        g,
        mid,
        [
          [0.139, 0.656, 0.569],
          [0.243, 0.682, 0.581],
          [0.47, 0.572, 0.494],
          [0.602, 0.417, 0.357],
          [0.691, 0.229, 0.195],
          [0.709, 0.066, 0.078],
        ],
        16
      );
      for (let j = -3; j <= 3; j++) bang(j * 0.16, j * 0.159, 0.054 + 0.021 * (j % 2), 0.138);
      break;
    case 'court': {
      fringe('short');
      flicks(7, 0.106, 0.252, 0.484);
      for (const [y, c, h] of [
        [0.226, main, 0.163],
        [0.225, cream, 0.053],
      ]) {
        const edge = c === cream ? 0.009 : 0;
        tube(g, c, 0, y, 0, 0.657 + edge, 0.667 + edge, h, 20).scale.z *= 1.031;
      }
      star(g, gold, 0.222, 0.226, 0.672, 0.071);
      break;
    }
    case 'spikes':
      fringe('short');
      flicks(7, -0.094, 0.349);
      for (const d of sides)
        for (let k = 0; k < 3; k++) {
          const x = (0.537 - 0.151 * k) * d,
            h = 0.29 + 0.083 * k;
          strand(
            [
              [x * 0.867, h - 0.121, -0.082, 0.139, 0.194],
              [x, h, -0.054, 0.142, 0.182],
              [(0.775 - 0.166 * k) * d, h + 0.217, -0.084, 0.014, 0.009],
            ],
            k === 2 ? dark : mid
          );
        }
      break;
    // 按性别补齐的四种组内造型
    case 'orbit':
      fringe('side', -1);
      sideswept(-0.19);
      for (let j = 0; j < 3; j++)
        star(
          g,
          j === 1 ? cream : gold,
          0.38 + j * 0.081,
          0.322 - 0.083 * j,
          0.504 - 0.086 * j,
          0.076 - j * 0.013
        );
      strand([
        [0.275, 0.452, 0.344, 0.198, 0.144],
        [0.436, 0.42, 0.351, 0.156, 0.128],
        [0.655, 0.318, 0.266, 0.098, 0.083],
        [0.746, 0.403, 0.202, 0.01, 0.009],
      ]);
      break;
    case 'pine':
      fringe('part');
      sideswept(-0.219);
      strand(
        [
          [-0.386, -0.053, -0.291, 0.175, 0.217],
          [-0.55, -0.16, -0.276, 0.107, 0.183],
          [-0.57, -0.347, -0.329, 0.156, 0.19],
          [-0.5, -0.592, -0.327, 0.121, 0.092],
          [-0.621, -0.71, -0.301, 0.011, 0.012],
        ],
        dark
      );
      strand([
        [-0.519, -0.19, -0.228, 0.073, 0.139],
        [-0.638, -0.387, -0.239, 0.086, 0.116],
        [-0.608, -0.506, -0.208, 0.047, 0.078],
        [-0.679, -0.592, -0.253, 0.016, 0.013],
      ]);
      tube(g, deep, -0.534, -0.186, -0.252, 0.147, 0.147, 0.091);
      for (let i = 0; i < 3; i++)
        curl(
          -0.639 - i * 0.038,
          -0.091 + i * 0.052,
          0.024,
          0.05,
          0.124,
          0.047,
          i === 1 ? main : light,
          -0.796
        );
      break;
    case 'sailor':
      fringe('side');
      sideswept(-0.126);
      for (let i = -2; i <= 2; i++)
        curl(i * 0.218, 0.537 - i * i * 0.021, 0.092, 0.223, 0.169, 0.327, mid, 0.581);
      for (let k = 0; k < 2; k++)
        box(g, '#7ce5dd', 0.484, 0.189 + k * 0.072, 0.435, 0.153, 0.025, 0.035, 0.231);
      break;
    case 'runner':
      fringe('side', -1);
      sideswept(-0.212);
      pony(1, 0.42, 0.763, 0.146);
      ribbon(0.569, 0.372, 0.085, 0.617, -0.638, light);
      for (let j = 0; j < 3; j++)
        strand(
          [
            [0.607, 0.37, -0.23, 0.093, 0.135],
            [0.772, 0.267 - j * 0.054, -0.208, 0.108, 0.132],
            [0.997, 0.275 - j * 0.187, -0.205, 0.009, 0.014],
          ],
          j === 1 ? dark : mid
        );
      break;
    // 16 个与默认居民不同性别的专属发型
    case 'architect':
      fringe('straight');
      sideswept(-0.39);
      bun(0.557, 0.171, -0.217, 0.299, 0.625);
      for (let j = 0; j < 2; j++) {
        const t = [0.798 - 0.109 * j, 0.543 + 0.078 * j, -0.107];
        rod(g, gold, [0.418, 0.084, -0.191], t, 0.018);
        box(g, shine, ...t, 0.087, 0.087, 0.07, PI / 4);
      }
      break;
    case 'stargazer':
      puff(0.144);
      tuft(-1);
      bang(0.207, 0.083, 0.067, 0.149);
      break;
    case 'commander':
      fringe('short');
      sideswept(-0.111);
      for (let i = -2; i <= 2; i++) {
        const x = i * 0.175,
          h = 0.748 - 0.029 * i * i;
        loft(
          g,
          i === -1 ? dark : mid,
          [
            [0.228, 0.105, 0.056, x, 0.493 - x * x * 0.524],
            [0.488, 0.144, 0.218, x, 0.289],
            [h - 0.109, 0.133, 0.284, x * 0.948, 0.124],
            [h, 0.077, 0.134, x * 0.851, -0.014],
          ],
          7
        );
      }
      break;
    case 'inventor':
      fringe('side');
      sideswept(-0.243);
      for (let k = 0; k < 5; k++)
        curl(
          -0.56 - 0.102 * Math.sin(k * 0.982),
          0.284 - k * 0.226,
          -0.163,
          0.216,
          0.229,
          0.253,
          k % 2 ? mid : dark,
          0.719
        );
      star(g, gold, -0.66, 0.199, 0.122, 0.104);
      break;
    case 'moonlight':
      fringe('part');
      sideswept(-0.416);
      halfLength(-0.981);
      plait(1, 6, 0.063);
      petal(g, pale, 0.577, -0.159, 0.214, 0.118);
      break;
    case 'meadow':
      fringe('fluffy');
      sideswept(-0.132);
      tuft(1);
      for (const d of sides)
        for (let j = 0; j < 2; j++) {
          const y = 0.106 - j * 0.136;
          strand(
            [
              [0.441 * d, y + 0.264, 0.083, 0.116, 0.178],
              [0.553 * d, y + 0.082, 0.069, 0.115, 0.173],
              [0.706 * d, y - 0.074, 0.058, 0.006, 0.011],
            ],
            j === 0 ? mid : dark
          );
        }
      break;
    case 'choir':
      fringe('side');
      waves(-1.151, 0.059);
      bun(0.035, 0.475, -0.394, 0.287);
      break;
    case 'traveler':
      fringe('short');
      flicks(6, 0.21, 0.337);
      tuft(-1);
      sideswept(-0.087);
      break;
    case 'conductor':
      fringe('straight');
      halfLength(-0.583);
      for (const d of sides) curl(d * 0.499, -0.171, 0.114, 0.124, 0.331, 0.161, mid, -d * 0.117);
      break;
    case 'baker':
      fringe('fluffy');
      sideswept(-0.083);
      for (let j = -2; j <= 2; j++)
        curl(j * 0.188, 0.311 - 0.017 * j * j, 0.41 - 0.019 * j * j, 0.164, 0.158, 0.167, mid, 0.237 * j);
      break;
    case 'manager':
      fringe('part');
      sideswept(-0.183);
      bun(0.262, 0.504, -0.342, 0.341);
      ribbon(0.511, 0.42, -0.081, 0.703, -0.638, deep);
      break;
    case 'host':
      fringe('side', -1);
      sideswept(-0.08);
      pompadour(-1, 0.628);
      break;
    case 'maker':
      fringe('short');
      sideswept(-0.299);
      for (const d of sides) {
        pony(d, -0.111, 0.642, 0.01);
        tube(g, accent, 0.641 * d, -0.113, -0.208, 0.177, 0.177, 0.079, 10);
      }
      break;
    case 'painter':
      fringe('part');
      sideswept(-0.192);
      tailLayers(-0.369);
      bang(-0.019, -0.181, 0.043, 0.121, mid);
      break;
    case 'skater':
      fringe('short');
      sideswept(-0.308);
      pony(-1, 0.563, 1.131, 0.148);
      ribbon(-0.518, 0.493, 0.137, 0.71, 0.172, accent);
      break;
    case 'musician':
      fringe('side');
      flicks(5, -0.231, 0.353, 0.531);
      sideswept(-0.056);
      break;
    default:
      throw new Error('未知发型 ' + model);
  }
}
