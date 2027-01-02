// 四个街区。住宅单独合批，经过背面时可独立淡化。门楣纹章也会挂在主人家里。
const roofPairs = [
  ['#735b99', '#ab93d3'],
  ['#955785', '#ce85aa'],
  ['#60447c', '#9c7cc9'],
  ['#854675', '#d27898'],
  ['#538665', '#83b676'],
  ['#739936', '#b6ce61'],
  ['#297e6d', '#53b7aa'],
  ['#379570', '#85d89b'],
  ['#47749c', '#89b3db'],
  ['#4497a6', '#83d8d8'],
  ['#396383', '#62a6c2'],
  ['#4980b5', '#77c9f2'],
  ['#af641f', '#eba345'],
  ['#d68425', '#f9be65'],
  ['#da5f26', '#ffa748'],
  ['#e8a31b', '#ffda59'],
];
function emblem(parent, i, x, y, z, s) {
  const g = group(parent, x, y, z),
    [dark, , light] = people[i].colors,
    cream = '#ffefbb',
    gold = '#ffbd37';
  g.scale.setScalar(s);
  disc(g, dark, 0, 0, 0, 0.56, 0.14, 16);
  ring(g, cream, 0, 0, 0.082, 0.495, 0.038, 16);
  const bar = (x, y, w, h, r = 0, c = cream) => box(g, c, x, y, 0.138, w, h, 0.056, r);
  const bead = (x, y, r, c = gold) => disc(g, c, x, y, 0.138, r, 0.084);
  if (i === 0 || i === 8) {
    bead(0, 0, 0.328, cream);
    bar(0, 0.109, 0.056, 0.232, 0, dark);
    bar(i === 0 ? 0.085 : -0.085, -0.05, 0.225, 0.05, i === 0 ? -0.54 : 0.54, dark);
    bead(0, 0, 0.05);
    if (i === 8) for (const d of [-1, 1]) bar(d * 0.244, 0.26, 0.194, 0.077, -d * 0.78);
  }
  if (i === 1 || i === 7) {
    ring(g, light, 0, 0, 0.099, 0.302, 0.024);
    star(g, gold, 0, 0, 0.16, 0.268, i === 1 ? 5 : 4);
    bead(0.26, 0.16, 0.063, cream);
  }
  if (i === 2) {
    bar(0, 0.044, 0.038, 0.578);
    bar(0.134, 0.158, 0.254, 0.215, 0, gold);
    bar(0, -0.239, 0.49, 0.087);
  }
  if (i === 3) {
    bar(0, 0, 0.48, 0.1, 0, gold);
    for (const d of [-1, 1]) bar(-0.079 * d, d * 0.136, 0.372, 0.128, 0.96, gold);
  }
  if (i === 4) {
    bar(0, 0, 0.6, 0.393);
    for (const d of [-1, 1]) box(g, dark, d * 0.143, 0.073, 0.189, 0.36, 0.043, 0.033, d * 0.58);
  }
  if (i === 5) petal(g, cream, 0, 0, 0.144, 0.313, 7);
  if (i === 6 || i === 15) {
    for (const d of i === 6 ? [-1, 1] : [0]) {
      bead(d * 0.191 - 0.052, -0.155 + d * 0.059, 0.111);
      bar(d * 0.191 + 0.037, 0.014 + d * 0.059, 0.054, 0.404);
    }
    bar(i === 6 ? 0.032 : 0.127, 0.21, i === 6 ? 0.434 : 0.237, 0.08, i === 6 ? 0.3 : -0.31);
  }
  if (i === 9) bakeryLoaf(g, 0, -0.088, 0.208, 0.78, 0, 0.16);
  if (i === 10)
    for (let k = 0; k < 3; k++)
      bar((k - 1) * 0.199, 0.069 * (k - 1), 0.135, 0.215 + 0.146 * k, 0, k === 1 ? gold : cream);
  if (i === 11) {
    ring(g, gold, 0.208, 0, 0.132, 0.108, 0.034);
    bar(-0.034, 0, 0.409, 0.262);
    bar(0, -0.19, 0.56, 0.042);
    bar(-0.06, 0.249, 0.034, 0.13, -0.24);
  }
  if (i === 12) {
    bar(-0.06, -0.08, 0.091, 0.55, -0.57, gold);
    bar(0.063, 0.144, 0.501, 0.167, -0.57);
  }
  if (i === 13) {
    bead(0, 0, 0.31, cream);
    for (let k = 0; k < 4; k++)
      disc(
        g,
        ['#f57260', gold, '#4a9b80', '#77b2dc'][k],
        0.205 * Math.sin(k * 1.2),
        0.2 * Math.cos(k * 1.2),
        0.205,
        0.068,
        0.066
      );
  }
  if (i === 14) {
    bar(0, 0.033, 0.669, 0.11, 0.25);
    for (let d of [-1, 1]) bead(0.18 * d, -0.1 + 0.05 * d, 0.067);
  }
}
function makeResidence(parent, i) {
  const p = people[i],
    a = addresses[i],
    theme = [...roofPairs[i], p.colors[0], i % 2 ? '#fff0cf' : p.colors[3]];
  const model = cottageModel(parent, a.centerX, a.centerZ, theme, i % 4 === 3 ? 3 : 1);
  model.rotation.y = a.yaw;
  emblem(model, i, 0, 3.518, 2.565, 1.03);
  for (const d of [-1, 1]) {
    if (i % 4 === 0) creeper(model, d * 2.21, 2.73, 2.64, 0.89, 7);
    if (i % 4 === 1) bouquet(model, d * 1.464, 0, 3.05, 1.34, p.colors[2], 1);
    if (i % 4 === 2) {
      rod(model, '#976543', [2.57 * d, 3.067, 2.78], [2.57 * d, 4.377, 2.78], 0.035);
      box(model, p.colors[2], 2.57 * d + 0.27, 4.06, 2.78, 0.541, 0.45, 0.074);
      star(model, '#ffe69b', 2.57 * d + 0.255, 4.07, 2.831, 0.152);
    }
    if (i % 4 === 3) creeper(model, d * 2.396, 2.648, 3.34, 0.71, 6);
  }
  dressRoof(model, i);
  keepLandmark(10 + i, model);
  return fuse(model);
}
// 从远处也能认出不同街区。所有挂饰都在原有屋檐和屋顶范围内，保留门前的通路。
function dressRoof(model, i) {
  const [dark, light] = roofPairs[i],
    cream = '#fff2c4',
    gold = '#ffb839';
  if (i < 4) {
    // 钟表、天文与发明工坊的采光窗和观测塔。
    const g = group(model, -1.372, 3.723, 0.052);
    tube(g, cream, 0, 0.364, 0, 0.661, 0.642, 1.516, 8);
    tube(g, light, 0, 0.963, 0, 0.703, 0.703, 0.109, 8);
    const height = i % 2 ? 0.493 : 0.968;
    if (i % 2) ball(g, dark, 0, 1.061, 0, 0.735, 0.582, 0.736, 1);
    else tube(g, dark, 0, 1.524, 0, 0.035, 0.823, height, 8);
    for (let j = 0; j < 8; j++) {
      const win = group(g);
      win.rotation.y = ((j + 0.5) * PI) / 4;
      box(win, '#698da3', 0, 0.671, 0.609, 0.245, 0.407, 0.055);
      box(win, '#f2cb99', 0, 0.69, 0.65, 0.271, 0.041, 0.032);
    }
    star(g, gold, 0, 1.176 + height, 0, 0.176, 4);
  } else if (i < 8) {
    // 铃兰径的攀缘花枝。
    for (const side of [-1, 1]) {
      for (let j = 0; j < 11; j++) {
        const a = 0.45 + 0.23 * j;
        const y = 4.816 - a * 0.648;
        ball(model, j % 2 ? '#569450' : '#75ad52', a * side, y, 2.723, 0.246, 0.197, 0.236);
        if (!(j % 3)) petal(model, j % 2 ? '#ff8c86' : cream, a * side, y + 0.043, 2.921, 0.178, 5);
      }
      creeper(model, 2.852 * side, 2.965, 2.884, 0.883, 6 + (i % 4));
    }
  } else if (i < 12) {
    // 海盐街的舷窗与鱼形风向标。
    const weathervane = group(model, 0, 4.787, 0.617);
    tube(weathervane, dark, 0, 0.389, 0, 0.044, 0.061, 0.901, 8);
    ball(weathervane, gold, 0, 0.111, 0, 0.117);
    const fish = group(weathervane, 0, 0.838, 0);
    fish.rotation.y = i % 2 ? 0.357 : PI - 0.357;
    ball(fish, light, 0, 0, 0, 0.508, 0.228, 0.152, 1);
    tube(fish, dark, -0.465, 0, 0, 0.277, 0.023, 0.386, 5).rotation.z = PI / 2;
    for (const k of [-1, 1]) ball(fish, cream, 0.273, 0.073, k * 0.122, 0.045);
    for (const k of [-1, 1]) {
      disc(model, cream, k * 1.289, 3.213, 2.359, 0.329, 0.132);
      disc(model, '#468ba0', k * 1.289, 3.213, 2.437, 0.252, 0.053);
      box(model, cream, k * 1.289, 3.213, 2.482, 0.045, 0.486, 0.036);
    }
  } else {
    // 向阳路的彩旗从两侧檐角垂下。
    for (const k of [-1, 1]) {
      rod(model, '#a9653d', [k * 2.81, 2.982, 2.926], [0, 2.628, 2.926], 0.027);
      for (let j = 0; j < 5; j++) {
        const x = k * (0.363 + j * 0.542);
        tube(
          model,
          [gold, cream, '#dd5343', '#5abaa7'][(j + i) % 4],
          x,
          2.483 + 0.124 * Math.abs(x),
          2.981,
          0.266,
          0.009,
          0.377,
          3
        );
      }
    }
  }
}
// 开架书廊、玻璃花房与画摊共用木构骨架。
function arcade(parent, i) {
  const wood = '#915438',
    trim = '#fff0c8',
    roof = ['#317473', '#4ea487', '#dc6150'][i],
    edge = ['#194a52', '#387456', '#a14938'][i];
  const g = group(parent),
    glass = i === 1;
  box(g, wood, 0, 0.154, 0, 6.67, 0.298, 4.49);
  box(g, '#e4af74', 0, 0.346, 0, 6.78, 0.128, 4.62);
  box(g, trim, 0, 0.178, 2.466, 2.855, 0.351, 0.714);
  box(g, glass ? '#8bdbd8' : i === 2 ? '#ffda99' : '#684635', 0, 1.912, -1.94, 6.247, 3.161, 0.139);
  for (const d of [-1, 1]) {
    for (const z of [-2, 0, 2]) {
      box(g, glass ? trim : edge, d * 3.146, 1.908, z, 0.228, 3.255, 0.228);
      box(g, trim, d * 3.146, 0.626, z, 0.345, 0.495, 0.345);
    }
    if (glass) box(g, '#83d1cb', d * 3.114, 1.95, 0, 0.064, 3.046, 4);
    box(g, edge, 1.757 * d, 4.356, 0, 4.133, 0.245, 5.318, -d * 0.49);
    for (let j = 0; j < 5; j++) {
      const u = 0.353 + j * 0.706;
      box(
        g,
        glass ? (j % 2 ? '#82d6d0' : '#9fe1d7') : roof,
        d * u,
        5.493 - u * 0.534,
        0,
        0.865,
        0.11,
        5.345,
        -d * 0.49
      );
      box(g, glass ? trim : edge, d * u, 5.545 - u * 0.534, 0, 0.065, 0.073, 5.365, -d * 0.49);
    }
    for (let j = -3; j <= 3; j++)
      box(g, glass ? trim : roof, 1.759 * d, 4.604, j * 0.88, 4.032, 0.077, 0.094, -d * 0.49);
    box(g, trim, 1.764 * d, 4.418, 2.69, 4.128, 0.188, 0.193, -d * 0.49);
  }
  tube(g, trim, 0, 5.498, 0, 0.128, 0.128, 5.49).rotation.x = PI / 2;
  box(g, edge, 0, 3.505, 0, 6.78, 0.315, 4.837);
  box(g, trim, 0, 3.612, 2.412, 6.667, 0.087, 0.122);
  const badge = group(g, 0, 4.22, 2.57);
  disc(badge, edge, 0, 0, 0, 0.807, 0.22, 18);
  ring(badge, '#ffd078', 0, 0, 0.105, 0.783, 0.067, 18);
  if (i === 0) {
    for (const d of [-1, 1]) {
      box(badge, '#f9b253', d * 0.265, 0, 0.151, 0.538, 0.711, 0.12, d * 0.18);
      box(badge, trim, d * 0.251, 0.058, 0.22, 0.483, 0.624, 0.088, d * 0.18);
      for (let r = 0; r < 3; r++)
        box(badge, wood, d * 0.247, 0.208 - r * 0.122, 0.282, 0.29, 0.021, 0.035, d * 0.18);
    }
    const books = ['#85c2bc', '#e9965e', '#8f6a85', '#fcdc84', '#d66c49', '#70a46d', '#74a5c7'];
    for (let d of [-1, 0, 1]) {
      const shelf = group(g, d * 1.954, 0.427, d === 0 ? -0.791 : 0.68);
      box(shelf, '#724932', 0, 1.43, -0.339, 1.919, 2.88, 0.226);
      for (let k of [-1, 1]) box(shelf, wood, k * 0.906, 1.418, 0, 0.126, 2.831, 0.945);
      for (let r = 0; r < 4; r++) {
        const y = 0.081 + r * 0.717;
        box(shelf, '#c48650', 0, y, 0, 1.954, 0.117, 0.948);
        for (let j = 0; j < 9; j++) {
          const h = 0.37 + (((j + 5 * r + d + 1) * 3) % 5) * 0.061;
          box(
            shelf,
            books[(j + 3 * r + 2 * d + 7) % 7],
            j * 0.183 - 0.739,
            y + h / 2 + 0.054,
            0.103,
            0.17,
            h,
            0.519
          );
          box(shelf, trim, j * 0.183 - 0.739, y + 0.174, 0.367, 0.126, 0.04, 0.014);
        }
      }
    }
    box(g, wood, 0, 0.851, 1.826, 1.26, 0.953, 0.654);
    box(g, '#e4ac6b', 0, 1.327, 1.852, 1.747, 0.112, 0.898);
    for (const d of [-1, 1]) {
      box(g, trim, d * 0.33, 1.506, 1.855, 0.66, 0.198, 0.78, d * 0.195);
      creeper(g, d * 2.916, 3.55, 2.65, 1.12, 8);
      bouquet(g, d * 2.518, 0.412, 1.934, 1.242, roof);
    }
  } else if (glass) {
    petal(badge, '#ffd238', 0, 0, 0.149, 0.592, 9, '#c86c32');
    for (const d of [-1, 1]) {
      for (let j = 0; j < 3; j++) {
        const x = d * (1.042 + 0.99 * j);
        box(g, trim, x, 1.924, -1.793, 0.1, 3.2, 0.11);
        box(g, trim, x, 1.924, 2.003, 0.121, 3.2, 0.12);
        bouquet(g, x, 0.42, -0.579, 1.614, j % 2 ? roof : '#ef804f', 1);
        rod(g, '#69a841', [x, 0.55, -0.04], [x, 2.2 + j * 0.22, -0.04], 0.065);
        petal(g, j === 1 ? '#fff5b4' : '#ffc93f', x, 2.19 + j * 0.23, 0.029, 0.421, 9, '#915332');
        for (let k of [-1, 1])
          ball(g, '#55ac52', x + k * 0.19, 1.797 + k * 0.13, 0, 0.291, 0.121, 0.168, 0, k * 0.6);
      }
      box(g, '#cc8055', 2.009 * d, 0.72, 1.839, 2.291, 0.646, 0.863);
      box(g, '#f9b878', 2.009 * d, 1.004, 1.839, 2.371, 0.154, 0.943);
      creeper(g, d * 1.696, 3.556, 2.642, 1.168, 6);
    }
    box(g, trim, 0, 2.174, -1.828, 6.3, 0.112, 0.116);
  } else {
    for (let j = -6; j <= 6; j++) {
      const c = j % 2 ? trim : roof;
      box(g, c, j * 0.521, 3.281, 2.178, 0.521, 0.13, 1.371).rotation.x = 0.342;
      ball(g, c, j * 0.521, 3.012, 2.815, 0.274, 0.232, 0.081, 1);
    }
    for (const d of [-1, 1]) {
      rod(g, wood, [1.74 * d, 0.395, 1.5], [0.777 * d, 3.226, 1.452], 0.085, 0.085, 6, true);
      bouquet(g, d * 2.53, 0.422, 0.616, 1.532, '#8cbdaf');
      tube(g, '#428f93', d * 2.39, 0.777, 1.834, 0.411, 0.302, 0.798);
      for (let k = -1; k <= 1; k++) {
        rod(g, '#e59b49', [d * 2.39, 0.778, 1.834], [d * 2.39 + k * 0.426, 2.14 - k * 0.209, 1.834], 0.062);
        ball(
          g,
          ['#dd6759', '#ebb550', '#347c94'][k + 1],
          d * 2.39 + k * 0.426,
          2.211 - k * 0.209,
          1.834,
          0.139,
          0.264,
          0.154,
          0,
          -0.36 * k
        );
      }
    }
    box(g, wood, 0, 1.926, 1.721, 3.38, 2.165, 0.239);
    box(g, trim, 0, 1.926, 1.853, 3.236, 2.01, 0.063);
    box(g, wood, 0, 0.795, 1.748, 3.841, 0.117, 0.523);
    emblem(badge, 13, 0, 0, 0.213, 1.321);
  }
  return g;
}

function seasonalDisplay(parent, i, v, strokes = []) {
  const g = group(parent);
  if (i === 1) {
    const c = ['#ff8937', '#f15888', '#7e81ed'][v];
    for (const d of [-1, 1])
      for (let k = 0; k < 5; k++) {
        const x = d * (1.14 + k * 0.435),
          h = 1.336 + 0.205 * (k % 2);
        rod(g, '#579e3c', [x, 1.04, 1.993], [x, h, 2.308], 0.032);
        ball(g, '#72bc58', x, 1.19, 2.089, 0.31, 0.216, 0.32);
        petal(g, c, x, h, 2.321, 0.298, 6, '#fff5af').rotation.x = -0.55;
      }
  } else if (i === 2) {
    // 将画架上的实际笔迹也画在街边的画框里。
    picturePlane(g, 0, 1.93, 1.923, 3.046, 1.841, { sky: v, strokes });
  }
  return fuse(g);
}
const parkLights = [
  ['#fff5c8', '#ffc237'],
  ['#ff5184', '#ffb778'],
  ['#64fff9', '#bf91ff'],
];
function carnival(holder) {
  const frame = group(holder),
    mid = 4.022,
    r = 3.02,
    iron = '#316974',
    gold = '#ffb929',
    cream = '#fff2c8';
  const wheel = group(holder, 0, mid, 0),
    cabins = [];
  for (const d of [-1, 1]) {
    for (const k of [-1, 1]) {
      rod(frame, iron, [2.14 * d, 0, 1.02 * k], [0, mid, 0.83 * k], 0.191, 0.129);
      box(frame, '#e86a52', 2.128 * d, 0.267, 1.027 * k, 0.789, 0.541, 0.728);
    }
    ring(wheel, '#d74442', 0, 0, d * 0.439, r, 0.106, 32);
    ring(wheel, cream, 0, 0, d * 0.439, r - 0.324, 0.084, 32);
    fence(frame, d * 2.266 - 1.24, 2.114, 7, 0.402, 0.845);
    for (let j = 0; j < 3; j++) {
      const x = 3.016 * d + j * 0.368 - 0.359,
        y = 1.989 + 0.456 * (j % 2);
      rod(frame, iron, [3.081 * d, 0, 1.928], [x, y, 1.931], 0.014);
      ball(frame, ['#f96053', gold, '#8bcfec'][j], x, y, 1.927, 0.29, 0.396, 0.283, 1);
    }
  }
  const bulbs = [unlit('#feeed2'), unlit('#ffc524')];
  for (let j = 0; j < 8; j++) {
    const a = (j * TAU) / 8,
      x = Math.sin(a) * r,
      y = Math.cos(a) * r;
    rod(wheel, cream, [0, 0, 0], [x, y, 0], 0.109, 0.086);
    disc(wheel, iron, x, y, 0, 0.091, 1.421);
    for (let k = 0; k < 4; k++) {
      const u = a + (k * TAU) / 32;
      ball(wheel, bulbs[k % 2], r * Math.sin(u), r * Math.cos(u), 0.568, 0.087);
    }
    const g = group(holder, x, mid + y, 0),
      c = ['#e95249', '#fab83b', '#48b593', '#aa74c3'][j % 4];
    cabins.push({ a, g });
    box(g, c, 0, -0.671, 0, 0.979, 0.41, 0.814);
    box(g, cream, 0, -0.472, 0, 1.027, 0.079, 0.875);
    box(g, '#8cdee1', 0, -0.281, 0, 0.882, 0.315, 0.732);
    box(g, c, 0, -0.083, 0, 1.056, 0.129, 0.893);
    for (const d of [-1, 0, 1]) box(g, cream, d * 0.413, -0.286, 0.385, 0.056, 0.391, 0.058);
    star(g, cream, 0, -0.699, 0.422, 0.128);
  }
  disc(frame, iron, 0, mid, 0, 0.52, 2.05);
  disc(frame, gold, 0, mid, 1.047, 0.72, 0.179);
  star(frame, '#fff8c9', 0, mid, 1.185, 0.529);
  box(frame, '#cf5942', 0, 0.16, 1.476, 2.48, 0.314, 1.54);
  keepLandmark(9, holder);
  fuse(wheel);
  fuse(frame);
  for (const b of bulbs) fuse(wheel, b);
  cabins.forEach(({ g }) => fuse(g));
  return (t, v) => {
    const angle = t * 0.254;
    wheel.rotation.z = -angle;
    for (const { a, g } of cabins) g.position.set(r * Math.sin(a + angle), mid + r * Math.cos(a + angle), 0);
    const colors = parkLights[v];
    bulbs.forEach((b, j) => b.color.set(colors[(Math.floor(t * 1.5) + j) % 2]));
  };
}

// 沿道路中心线挤出两条不同宽度的带状网格，露出窄窄的土色路肩。
function layPaths(g, drawRandom) {
  const trailRandom = rng(908);
  townPaths.forEach(({ points, kind, width }, index) => {
    if (kind === 'center') return;
    const entry = kind === 'entry',
      random = kind === 'trail' ? trailRandom : drawRandom;
    function ribbon(inset, h, color) {
      const vertices = [],
        indices = [];
      const radius = width / 2 - inset;
      points.forEach(([x, z], j) => {
        const [a, b] = points[Math.max(0, j - 1)],
          [u, v] = points[Math.min(points.length - 1, j + 1)];
        const s = radius / Math.hypot(u - a, v - b);
        for (const d of [-1, 1]) vertices.push(x - d * (v - b) * s, h, z + d * (u - a) * s);
        const k = j * 2;
        if (k) indices.push(k - 2, k - 1, k, k, k - 1, k + 1);
      });
      const geometry = new T.BufferGeometry();
      geometry.setAttribute('position', new T.Float32BufferAttribute(vertices, 3));
      geometry.setIndex(indices);
      geometry.computeVertexNormals();
      solid(g, geometry, color, 0, 0, 0);
    }
    ribbon(0, 0.001, '#dfb774');
    ribbon(0.103, (entry ? 0.005 : 0.011) + index * 0.000073, entry ? '#ffe0a8' : '#f5d698');
    for (const j of [0, points.length - 1]) {
      const [x, z] = points[j];
      const radius = width * 0.445;
      solid(
        g,
        geom('roadCap', () => new T.CircleGeometry(1, 20)),
        entry ? '#ffe0a8' : '#f5d698',
        x,
        entry ? 0.004 : 0.008,
        z,
        radius,
        radius,
        1
      ).rotation.x = -PI / 2;
    }
    eachSegment({ points }, (a, b, u, v) => {
      const len = Math.hypot(u - a, v - b),
        dx = (u - a) / len,
        dz = (v - b) / len;
      for (let d = 0.26; d < len; d += 0.68 + random() * 0.42) {
        const offset = (random() - 0.5) * (width - 0.33);
        const x = a + d * dx - offset * dz,
          z = b + d * dz + offset * dx;
        ball(
          g,
          random() < 0.33 ? '#ebc081' : '#ffe9b7',
          x,
          0.014,
          z,
          0.065 + random() * 0.101,
          0.008,
          0.062,
          0
        );
      }
    });
  });
}
// 水面分层，桥中央保留通行带。湖岸碰撞由一排窄矩形近似椭圆。
function northLake(parent, rect, lamp, bench, random) {
  const g = group(parent);
  const z = -45;
  for (const [rx, rz, h, c] of [
    [11.83, 7.45, 0.014, '#f3d697'],
    [11.25, 6.96, 0.019, '#95e3d5'],
    [10.73, 6.56, 0.022, '#56c9c8'],
    [8.7, 5.25, 0.025, '#49bebe'],
  ]) {
    const water = tube(g, c, 0, h - 0.022, z, rx, rx, 0.044, 40);
    water.scale.z *= rz / rx;
  }
  for (const side of [-1, 1]) {
    for (let j = 0; j < 20; j++) {
      const x = 1.28 + j * 0.5;
      rect(side * (x + 0.25), z, 0.5, 13.7 * Math.sqrt(1 - (x / 11.12) ** 2));
    }
    for (let j = 0; j < 9; j++) {
      const p = z - 7.5 + 1.875 * j;
      box(g, '#945136', 1.28 * side, 0.393, p, 0.15, 0.946, 0.15);
      box(g, '#ffdfa2', 1.28 * side, 0.881, p, 0.2, 0.106, 0.2);
    }
    box(g, '#cb8150', side * 1.28, 0.679, z, 0.115, 0.142, 15.126);
    rect(side * 1.28, z, 0.14, 15.12);
    lamp(side * 1.91, z + 7.51);
    bench(side < 0 ? -6.2 : 9.28, -32.91, PI);
    for (let j = 0; j < 28; j++) {
      const a = (random() - 0.5) * 2.571,
        r = 0.53 + random() * 0.41;
      const x = side * Math.cos(a) * 10.94 * r,
        p = z + Math.sin(a) * 6.69 * r;
      if (Math.abs(x) < 1.85) continue;
      if (j % 4) box(g, '#b1f7e5', x, 0.031, p, 0.187 + random() * 0.56, 0.008, 0.049);
      else {
        tube(g, '#67ab60', x, 0.039, p, 0.29, 0.28, 0.025, 8);
        petal(g, j % 8 ? '#ff93a3' : '#ffebcf', x, 0.098, p, 0.165, 6).rotation.x = -1.431;
      }
    }
    for (const t of [-0.93, -0.85, -0.076, 0.38, 0.45, 1.06]) {
      const x = side * 11.32 * Math.cos(t),
        p = z + 6.99 * Math.sin(t);
      ball(g, '#b8af95', x, 0.122, p, 0.423, 0.318, 0.456, 0);
      grass(g, x - 0.317, 0, p + 0.144, 1.844);
      grass(g, x + 0.321, 0, p - 0.256, 1.176);
    }
  }
  for (let j = -17; j <= 17; j++)
    box(g, j % 3 ? '#db985a' : '#e6aa6d', 0, 0.018, z + j * 0.437, 2.818, 0.052, 0.416);
  keepLandmark(26, g);
}
function buildDistricts({ root, rect, circle, fruitTree, lamp, bench, flags, farmWoods }) {
  const random = rng(812),
    landscape = group(root);
  layPaths(landscape, random);
  northLake(landscape, rect, lamp, bench, random);
  // 背景林带位于行走边界外，路边果树则拥有独立的树干碰撞及树冠遮挡检测。
  for (let j = 0; j < 122; j++)
    pine(landscape, random() * 164 - 82, -59 - random() * 11, 1.171 + random() * 2.17);
  for (let j = 0; j < 44; j++) {
    const x = -20.6 + random() * 41;
    if (Math.abs(x - farmCenter.x) > 4.5) {
      const z = -27.43 - random() * 2.76,
        size = 1.01 + random() * 1.191;
      // 给谷仓左侧的果树和鸡舍留出空地，保留两侧林带和北岸的灌木。
      if (
        !besideShortcut(x, z, 1.6) &&
        Math.abs(x - (farmCenter.x + 5.8)) > 2.05 &&
        Math.abs(x - (farmCenter.x - 5.9)) > 4
      )
        pine(farmWoods, x, z, size);
    }
    const radius = 0.8 + random() * 0.34;
    if (!besideShortcut(-21 + j, -30.98, 0.51)) shrub(landscape, -21 + j, -0.1, -30.98, radius);
  }
  // 田埂边缘点缀一片野花，留出横穿草地的空间。
  const meadow = rng(116);
  for (const [x, z] of [
    [9.6, -24.4],
    [13.5, -25.9],
    [18.1, -23.6],
    [19.2, -24.3],
    [8.4, -17.7],
    [-21.6, -23.8],
  ]) {
    for (let j = 0; j < 10; j++) {
      const px = x + (meadow() - 0.5) * 2.2,
        pz = z + (meadow() - 0.5) * 1.19;
      if (j % 3 === 0) grass(landscape, px, 0, pz, 0.8 + meadow() * 0.9);
      else
        flower(
          landscape,
          px,
          0,
          pz,
          ['#ffbb36', '#fff5d3', '#fc9877', '#fff5d3'][j % 4],
          0.81 + meadow() * 0.67
        );
    }
    if (x > 10) shrub(landscape, x + 0.44, -0.075, z - 0.57, 0.43 + meadow() * 0.18);
  }
  const corners = buildCorners(root, rect);
  const sites = [...addresses, ...districts];
  const segments = [];
  for (const path of townPaths)
    eachSegment(path, (x, z, a, b) => segments.push([x, z, a - x, b - z, path.width / 2]));
  function lawn(x, z, r) {
    if (Math.abs(x) < 22 && z > -32) return false;
    for (const c of streetCorners)
      if (
        Math.abs(c.x - x) < c.width / 2 + r + 0.29 &&
        z > c.cz - c.depth / 2 - r - 0.48 &&
        z < c.z + r + 0.31
      )
        return false;
    if (r > 1 && Object.values(townStops).some(([, u, v]) => Math.hypot(x - u, z - v) < 3.1)) return false;
    if (((z + 45) / (7.65 + r)) ** 2 + (x / (12 + r)) ** 2 < 1) return false;
    for (const a of sites)
      if (
        Math.abs((a.centerX ?? a.x) - x) < (a.lots ? 4 : 3.7) + r &&
        z > a.z - 6.79 - r &&
        z < a.z + 2.84 + r
      )
        return false;
    for (const [a, b, dx, dz, w] of segments) {
      const u = clamp(((x - a) * dx + (z - b) * dz) / (dx * dx + dz * dz), 0, 1);
      if ((x - a - dx * u) ** 2 + (z - b - dz * u) ** 2 < (w + r) ** 2) return false;
    }
    return true;
  }
  const trees = [];
  for (let j = 0; j < 1340; j++) {
    const x = random() * 136 - 68,
      z = -56.76 + random() * 67.79;
    const north = z < -23,
      west = x < 0;
    const groupIndex = west ? (north ? 0 : 1) : north ? 3 : 2;
    if (j < 440) {
      if (!lawn(x, z, 1.41) || trees.some(([u, v]) => (x - u) ** 2 + (z - v) ** 2 < 18)) continue;
      if (Math.abs(z + 32.91) < 1.9 && Math.abs(x) < 9) continue;
      trees.push([x, z]);
      const colors = [
        [3, 0, 3, 3],
        [1, 1, 0, 1],
        [2, 0, 2, 0],
        [4, 2, 4, 0],
      ][groupIndex];
      fruitTree(x, z, 0.82 + random() * 0.388, colors[j % colors.length]);
      if (groupIndex === 0 && j % 3 === 0) {
        mushroom(landscape, x - 0.64, 0, z + 0.32, 1.23);
        mushroom(landscape, x - 0.81, 0, z + 0.46, 0.72);
      }
      shrub(landscape, x + 0.46, -0.1, z + 0.267, 0.55);
    } else if (lawn(x, z, 0.31)) {
      if (j % 3 === 0) grass(landscape, x, 0, z, 0.877 + random() * 0.68);
      else if (j % 5 === 0) shrub(landscape, x, -0.08, z, 0.31 + random() * 0.39);
      else {
        const tone = j % 2 ? '#fff4d2' : ['#c38adb', '#ff9391', '#74baff', '#ffbf2b'][groupIndex];
        flower(landscape, x, 0, z, tone, 0.857 + random() * 0.584);
        if (j % 4 === 1) flower(landscape, x + 0.315, 0, z - 0.071, '#fff7d2', 0.895);
      }
    }
  }
  for (const d of [-1, 1]) {
    for (let j = 0; j < 40; j++)
      pine(landscape, d * (22 + random() * 49), 19.06 + random() * 9, 1.031 + random() * 1.075);
    for (let j = 0; j < 82; j++) {
      const x = d * (22 + random() * 47);
      if (j % 8 === 0) riverReeds(landscape, x, 12.215, 1.1);
      box(
        landscape,
        j % 4 ? '#ffebb1' : '#ffeccc',
        x,
        -0.213,
        12.59 + random() * 4.199,
        0.13 + random() * 0.5,
        0.015,
        0.042
      );
    }
  }
  for (const [x, z] of [
    [lakePathX - 1.93, -25.84],
    [lakePathX + 1.95, -30.67],
    [16.22, farmCenter.z + 1.94],
    [-19.71, farmCenter.z - 1.96],
    [-24.5, 4.48],
    [24.5, 4.46],
    [-42.84, -22.07],
    [32.58, -22.12],
    [-31, -41.24],
    [39.2, -38.77],
    [-18, -37.7],
    [17, -34.7],
    [-64, 6.8],
    [66, 3.6],
    [-47, 6.44],
    [51, 5.67],
  ])
    lamp(x, z);
  for (const [x, z] of [
    [-24.67, -5.46],
    [24.98, -4.77],
    [-39.75, -18.33],
    [50.72, -19.63],
  ])
    flags(x, z);
  // 路牌放在分岔处，沿南北向的小路可以步行到另一个街区。
  for (const [x, z, line1, line2] of [
    [lakePathX + 2.43, farmCenter.z - 1.98, '↑  湖心桥', '→  向阳路'],
    [-21.92, farmCenter.z + 1.93, '←  铃兰径', '→  农场'],
    [-22.05, -1.01, '↑  森林书屋', '↖  花语温室'],
    [22.17, -1.01, '↑  星光乐园', '→  河畔画坊'],
    [-43.1, -30.24, '↖  森林书屋', '→  湖心桥'],
    [46.74, -28.63, '←  湖心桥', '↗  星光乐园'],
  ]) {
    box(landscape, '#a46139', x, 1.02, z, 0.174, 2.065, 0.174);
    box(landscape, '#af7044', x, 1.718, z, 2.67, 1.248, 0.162);
    boardFace(landscape, x, 1.72, z + 0.09, 2.53, 1.123, [
      [line1, 0.296, 0.333],
      [line2, 0.706, 0.333],
    ]);
    circle(x, z, 0.225);
  }
  fuse(landscape);
  const buildings = [],
    obscured = new Set();
  for (const [id, a] of addresses.entries()) {
    const model = makeResidence(root, id);
    buildings.push(model);
    const yard = group(root);
    shadow(root, a.centerX, a.centerZ, 7.919, 6.396);
    rect(a.centerX, a.centerZ, 5.721, 4.83, a.yaw);
    for (const d of [-1, 1]) {
      const hx = a.x + 2.138 * d;
      const bushZ = a.z + 0.17 + Math.max(0, -1.81 * d * Math.sin(a.yaw));
      shrub(yard, hx, -0.07, bushZ, 0.622);
      circle(hx, bushZ, 0.401);
      if (
        segments.some(([x, z, dx, dz, w]) => {
          const f = clamp(((hx - x) * dx + (a.z + 1.581 - z) * dz) / (dx * dx + dz * dz), 0, 1);
          return w > 1 && (hx - x - f * dx) ** 2 + (a.z + 1.581 - z - f * dz) ** 2 < (w + 0.41) ** 2;
        })
      )
        continue;
      fence(yard, hx - 0.83, a.z + 1.581, 5, 0.418, 0.761);
      rect(hx, a.z + 1.581, 1.78, 0.207);
      for (let j = 0; j < 5; j++)
        flower(
          yard,
          hx - 0.805 + 0.402 * j,
          0,
          a.z + 1.168 - random() * 0.235,
          j % 2 ? people[id].colors[2] : '#fff6db',
          1.43
        );
    }
    fuse(yard);
  }
  const update = districts.map(({ x, z }, i) => {
    const g = group(root, x, 0, z - 3.162),
      yard = group(root);
    buildings.push(g);
    rect(x, z - 3.162, 6.87, 4.657);
    shadow(root, x, z - 3.162, 9.1, 6.855);
    let wheel,
      display,
      last = -1,
      lastDrawing = null;
    if (i === 3) wheel = carnival(g);
    else {
      const shell = arcade(g, i);
      if (i) display = seasonalDisplay(g, i, 0);
      keepLandmark(6 + i, g);
      fuse(shell);
    }
    for (const d of [-1, 1]) {
      lamp(x + d * 3.281, z + 1.983);
      shrub(yard, x + d * 3.136, -0.032, z + 0.42, 0.917);
      circle(x + d * 3.136, z + 0.42, 0.58);
      for (let j = 0; j < 10; j++)
        flower(
          yard,
          x + d * (2.14 + random() * 1.728),
          0,
          z + 1.02 + random() * 0.59,
          ['#ad88d6', '#ef847e', '#69b6e6', '#ffb728'][i],
          1.451
        );
    }
    fuse(yard);
    return (t) => {
      const v = Math.max(0, state.excursions[i]);
      wheel?.(t, v);
      if (display && (last !== v || (i === 2 && state.trips.strokes !== lastDrawing))) {
        discard(display);
        lastDrawing = state.trips.strokes;
        display = seasonalDisplay(g, i, v, lastDrawing);
      }
      last = v;
    };
  });
  // 玩家走到建筑背面时，只淡化挡住镜头的那一栋，保留地面阴影和碰撞。
  const ghost = mergedMat.clone();
  ghost.transparent = true;
  ghost.opacity = 0.083;
  const original = new WeakMap();
  function tick(t, x, z, blocks) {
    corners.tick(t, x, z, blocks);
    for (const fn of update) fn(t);
    buildings.forEach((model, id) => {
      const { x: cx, z: cz } = model.position;
      const large = id >= addresses.length;
      const covered = cz > z + 0.25 && blocks(cx, 2.48, cz, large ? 4.56 : 3.841, large ? 4.53 : 3.62);
      if (!!covered === obscured.has(id)) return;
      if (covered) obscured.add(id);
      else obscured.delete(id);
      model.traverse((o) => {
        if (!o.isMesh) return;
        if (covered) {
          original.set(o, o.material);
          if (o.material === mergedMat) o.material = ghost;
          else o.visible = false;
        } else if (original.has(o)) {
          o.material = original.get(o);
          o.visible = true;
          original.delete(o);
        }
      });
    });
  }
  return { tick, obscured, corners, buildings };
}
