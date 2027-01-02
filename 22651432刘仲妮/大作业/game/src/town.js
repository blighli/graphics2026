// 街区坐标与碰撞形状均在这里定义，地图、鼠标寻路和键盘移动共享同一份数据。
const plaza = { x: 5, z: 2.05 };
function buildTown() {
  const root = group(),
    land = group(root),
    stuff = group(root),
    fx = group(root),
    walls = [],
    canopies = [],
    benches = [],
    lamps = [],
    farmWoods = group(root),
    garlands = [],
    random = rng(913);
  const stone = '#fcdfae',
    wood = '#a36743';
  const rect = (x, z, w, d, yaw = 0) =>
    walls.push({ x, z, w: w / 2, d: d / 2, cos: Math.cos(yaw), sin: Math.sin(yaw) });
  const circle = (x, z, r) => walls.push({ x, z, r });
  function path(x, z, w, d, c = '#f5d698', y = -0.037) {
    box(land, c, x, y, z, w, 0.092, d);
  }
  // 主路、河岸步道及广场。相邻路面错开高度以免共面闪烁。
  box(land, '#a7d966', 0, -0.404, -36, 260, 0.792, 96);
  path(0, 1.9, 44, 3.25);
  path(5, 1.4, 3.56, 15.4, '#f4d394', -0.041);
  path(0, 8.855, 44, 1.946, '#f4d495', -0.035);
  for (const [x, z, len] of [
    [door.x, -1.6, 4.94],
    [-15.82, -3, 8.1],
    [11.55, -3.38, 9.38],
    [17.83, -1.65, 7.28],
    [-11.68, 6.11, 6],
    [-1, 6, 6],
    [14.58, 6, 6],
  ]) {
    path(x, z, 1.945, len, '#f5d499', -0.04);
  }
  tube(land, '#f7d397', plaza.x, -0.051, plaza.z, 5.02, 5.02, 0.128, 32);
  tube(land, '#ffe3b2', plaza.x, -0.035, plaza.z, 4.24, 4.24, 0.1, 32);
  for (let i = 0; i < 29; i++) {
    const a = (TAU * i) / 29;
    box(
      land,
      i % 3 ? '#e9b688' : '#f5c697',
      plaza.x + 4.135 * Math.sin(a),
      0.017,
      plaza.z + 4.135 * Math.cos(a),
      0.853,
      0.019,
      0.25
    ).rotation.y = a;
  }
  for (let i = 0; i < 62; i++) {
    const x = i * 0.704 - 21.83;
    if (Math.abs(x - 5) < 4.16) continue;
    for (const s of [-1, 1]) {
      const z = 1.9 + s * 1.68;
      if (
        (s < 0 && [-15.82, door.x, farmLaneX, 11.55, 17.83].some((v) => Math.abs(v - x) < 1.34)) ||
        (s > 0 && [-11.68, -1, 14.58].some((v) => Math.abs(v - x) < 1.3))
      )
        continue;
      box(land, i % 3 ? '#e9bf83' : '#ebc885', x, 0.006, z, 0.662, 0.049, 0.17).rotation.y =
        (random() - 0.5) * 0.12;
    }
  }
  for (let i = 0; i < 176; i++) {
    const x = random() * 40 - 20,
      z = i % 2 === 1 ? 0.65 + random() * 2.47 : 8.06 + random() * 1.49;
    if (Math.abs(x - 5) < 4 && z < 5) continue;
    const tile = tube(
      land,
      i % 3 ? '#ffe3ad' : '#eac98c',
      x,
      0.011,
      z,
      0.052 + random() * 0.119,
      0.126,
      0.012,
      6
    );
    tile.scale.x *= 1.671;
  }
  for (let i = 0; i < 5; i++) {
    const step = tube(
      land,
      i % 2 ? '#ffefcb' : '#fff3d7',
      door.x + ((i % 2) - 0.5) * 0.21,
      0.033,
      -2.66 + i * 0.643,
      0.454,
      0.51,
      0.068,
      8
    );
    step.scale.x *= 1.39;
    step.scale.z *= 0.64;
  }
  function cottage(x, z, theme, index) {
    rect(x, z, 5.77, 4.83);
    shadow(root, x, z, 8.19, 6.37);
    const house = cottageModel(stuff, x, z, theme, index);
    if (index === 0) {
      makePostbox(stuff, x + 2.863, -2.342);
      circle(x + 2.863, -2.342, 0.373);
    }
    if (index === 0 || index === 2) keepLandmark(index === 0 ? 0 : 4, house);
    return house;
  }
  cottage(door.x, door.z - 2.32, ['#348f77', '#53af8c', '#285f56', '#fff0c7'], 0);
  cottage(-15.82, -9.14, ['#ab695f', '#eb8463', '#8b503a', '#ffebc3'], 1);
  cottage(5, -7.76, ['#cf7136', '#faad54', '#965538', '#ffecbe'], 2);
  cottage(11.56, -10.078, ['#567fa9', '#70b2ce', '#425678', '#f9eded'], 3);
  cottage(18, -7.153, ['#9461a7', '#b687c3', '#734b7d', '#ffeacd'], 4);
  // 围栏仅布置在路径外围，给门口留出入口。
  function gardenFence(x, z, n, angle = 0) {
    fence(stuff, x, z, n, 0.425, 0.838, angle);
    const len = (n - 1) * 0.425;
    rect(
      x + 0.5 * len * Math.cos(angle),
      z - 0.5 * len * Math.sin(angle),
      0.26 + Math.abs(len * Math.cos(angle)),
      0.189 + Math.abs(len * Math.sin(angle))
    );
  }
  gardenFence(-11.48, -0.48, 6);
  gardenFence(-6.13, -0.48, 4);
  gardenFence(-11.42, -0.627, 10, PI / 2);
  gardenFence(-2.042, -5.429, 9);
  gardenFence(-4.48, -8.88, 20, -PI / 2);
  gardenFence(-2.03, -5.334, 9, -PI / 2);
  gardenFence(-18.93, -0.54, 5);
  gardenFence(8.57, -0.49, 5);
  gardenFence(13, -0.51, 8);
  const farmScene = buildFarm(root, stuff, land, rect, circle, farmWoods);
  const shift = 1.66;
  const swing = group(root, shift - 1.851, 2.386, -3.872);
  homeGarden(
    group(stuff, shift),
    (x, ...args) => rect(x + shift, ...args),
    (x, ...args) => circle(x + shift, ...args),
    swing
  );
  for (const p of gardens) {
    box(stuff, '#a56a3c', p.x, 0.016, p.z, 1.735, 0.126, 1.74);
    box(stuff, '#cb8955', p.x, 0.079, p.z, 1.593, 0.061, 1.597);
    for (let i = -1; i <= 1; i++) box(stuff, '#b37246', p.x, 0.109, p.z + i * 0.424, 1.116, 0.017, 0.089);
    for (let j = 0; j < 7; j++)
      ball(
        stuff,
        '#e8ac69',
        p.x + random() * 1.155 - 0.585,
        0.112,
        p.z + random() * 1.178 - 0.58,
        0.055,
        0.037,
        0.054
      );
  }
  keepLandmark(1);
  // 喷泉与长椅
  const f = group(stuff, plaza.x, 0, plaza.z);
  const water = '#52c6d2',
    rim = '#f4e7cb';
  circle(plaza.x, plaza.z, 1.891);
  tube(f, '#c2bdaa', 0, 0.188, 0, 1.756, 1.922, 0.377, 24);
  tube(f, rim, 0, 0.412, 0, 1.791, 1.661, 0.325, 24);
  tube(f, water, 0, 0.566, 0, 1.606, 1.623, 0.081, 24);
  tube(f, '#d1cbb9', 0, 1.043, 0, 0.277, 0.414, 1.028, 12);
  tube(f, rim, 0, 1.494, 0, 0.957, 0.349, 0.412, 16);
  tube(f, '#6ad8e2', 0, 1.707, 0, 0.872, 0.892, 0.076, 16);
  tube(f, rim, 0, 1.96, 0, 0.158, 0.259, 0.502, 10);
  star(f, '#ffb930', 0, 2.451, 0, 0.469);
  for (let i = 0; i < 8; i++) {
    const a = (i * PI) / 4;
    for (let j = 0; j < 6; j++) {
      const pos = (k) => [
        (0.4 + k * 0.169) * Math.sin(a),
        1.76 + 0.167 * k - 0.059 * k * k,
        (0.4 + k * 0.169) * Math.cos(a),
      ];
      rod(f, '#a6f4f1', pos(j), pos(j + 1), 0.055, 0.064, 6);
    }
  }
  for (let j = 0; j < 32; j++) {
    const a = (TAU * j) / 32;
    box(
      f,
      j % 2 ? '#efcd99' : '#ffeac3',
      1.763 * Math.sin(a),
      0.611,
      1.763 * Math.cos(a),
      0.332,
      0.116,
      0.334
    ).rotation.y = a;
    if (j % 4 === 0) {
      const medallion = group(f, 1.856 * Math.sin(a), 0.341, 1.856 * Math.cos(a));
      medallion.rotation.y = a;
      disc(medallion, '#be915b', 0, 0, 0, 0.143, 0.16, 12);
      star(medallion, '#ffe3a2', 0, 0, 0.094, 0.124);
    }
  }
  for (let j = 0; j < 24; j++) {
    const a = (j * TAU) / 24;
    const o = group(f, 1.601 * Math.sin(a), 0.619, 1.601 * Math.cos(a));
    o.rotation.y = a;
    ball(o, '#b6f9ef', 0, 0, -0.16, 0.118, 0.015, 0.036);
  }
  tube(f, '#eab051', 0, 1.262, 0, 0.401, 0.396, 0.084, 16);
  tube(f, '#f9cb64', 0, 1.665, 0, 0.923, 0.87, 0.082, 20);
  ring(f, '#ffe4ac', 0, 1.652, 0, 0.888, 0.052).rotation.x = PI / 2;
  keepLandmark(2, f);
  function bench(x, z, a = 0) {
    benches.push({ x, z, a });
    const o = group(stuff, x, 0, z);
    o.rotation.y = a;
    for (const s of [-1, 1]) {
      box(o, '#526960', s * 0.804, 0.306, 0, 0.118, 0.611, 0.731);
      box(o, '#526960', s * 0.804, 0.721, -0.303, 0.102, 1.093, 0.118);
    }
    for (let j = -1; j <= 1; j++) {
      box(o, '#c57c40', 0, 0.638, j * 0.241, 2.175, 0.11, 0.219);
      box(o, '#e5a65e', 0, 1.005 + j * 0.197, -0.286, 2.168, 0.171, 0.122);
    }
    rect(x, z, 2.273, 0.904);
  }
  bench(-7.383, 4.821, 0);
  bench(10.234, 6.329, PI);
  bench(-15.72, 6.021, PI);
  function lamp(x, z) {
    const o = group(root, x, 0, z),
      iron = '#3c6760';
    tube(o, iron, 0, 1.317, 0, 0.061, 0.113, 2.64, 8);
    tube(o, iron, 0, 0.296, 0, 0.129, 0.229, 0.59, 8);
    tube(o, iron, 0, 2.335, 0, 0.209, 0.186, 0.121);
    tube(o, '#fff4b7', 0, 2.664, 0, 0.236, 0.179, 0.54, 6);
    tube(o, iron, 0, 3.081, 0, 0.069, 0.363, 0.3, 6);
    ball(o, '#edba52', 0, 3.271, 0, 0.105);
    circle(x, z, 0.205);
    fuse(o);
    lamps.push(o);
  }
  lamp(-12.407, -0.273);
  lamp(-4.045, 4.552);
  lamp(2.435, -1.97);
  lamp(8.682, -1.652);
  lamp(15.794, 4.257);
  lamp(farmLaneX - 1.33, -9.44);
  for (const d of [-1, 1]) {
    lamp(farmCenter.x + d * 1.31, farmCenter.z - 6.1);
    lamp(farmCenter.x + d * 7.67, farmCenter.z + 5.89);
  }
  // 欢迎彩旗
  function flags(x, z) {
    const o = group(root, x, 0, z);
    garlands.push(o);
    for (let i of [-1, 1]) {
      tube(o, wood, i * 2.496, 1.724, 0, 0.051, 0.067, 3.456);
      circle(x + 2.496 * i, z, 0.108);
    }
    const pos = (i) => [i * 0.556, 3.45 - 0.621 * Math.cos(i * 0.349), 0];
    for (let i = -4.5; i < 4; i++) {
      rod(o, wood, pos(i), pos(i + 1), 0.018);
      const [a, b] = pos(i + 0.5);
      tube(
        o,
        ['#ff7a69', '#fff1cd', '#5eb7ce', '#ffc250'][(i + 4.5) & 3],
        a,
        b - 0.172,
        0,
        0.231,
        0,
        0.417,
        4
      ).scale.z *= 0.137;
    }
  }
  flags(-14.736, 3.968);
  flags(10.556, 4.884);

  // 果树和花境。能遮住玩家的树冠单独保留，以便靠近时隐去。
  function fruitTree(x, z, s = 1, kind = 0) {
    circle(x, z, 0.313 * s);
    canopies.push(orchardTree(root, x, z, s, kind));
  }
  [
    [-1.104, -7.48, 1.014, 2],
    [0.256, -8.717, 0.997, 1],
    [-14, -2, 1, 2],
    [-18, 4.75, 1.31, 1],
    [-13.18, 6.228, 1, 0],
    [-8.93, 10.431, 0.776, 2],
    [-2.953, 6.687, 0.853, 1],
    [1.31, 10.33, 0.862, 0],
    [12.643, 6.165, 1.035, 2],
    [9.814, 10.245, 1, 1],
    [9.374, -3.4, 0.817, 0],
    [17.591, 6.178, 1.224, 0],
    [-18.788, -1.534, 1.125, 0],
  ].forEach((a) => fruitTree(...a));
  // 从南侧望向田埂时，前排选矮松，逐渐过渡到远处的高树。
  function trailPine(x, z, size) {
    const south = z - farmCenter.z;
    if (south > 0) size = Math.min(size, 0.175 * (south - 1.14));
    pine(farmWoods, x, z, size);
  }
  for (let i = 0; i < 59; i++) {
    const x = -20 + random() * 40,
      z = -11 - random() * 14;
    const size = 1.139 + random() * 1.866;
    if (
      !besideShortcut(x, z, 1.97) &&
      (x < farmCenter.x - 10.8 || x > farmCenter.x + 10.8) &&
      (z < -14 || x < 8)
    )
      trailPine(x, z, size);
  }
  const woods = rng(801);
  for (const d of [-1, 1])
    for (let i = 0; i < 32; i++) {
      const z = farmCenter.z - 12 + i * 0.644;
      const x = farmCenter.x + d * (10.25 + woods() * 1.83);
      const size = 0.91 + woods() * 1.05,
        r = 0.71 + woods() * 0.23;
      if (!besideShortcut(x, z, 1.37) && !(d > 0 && z < -25.45)) trailPine(x, z, size);
      const hedgeX = farmCenter.x + d * 9.01;
      if (!besideShortcut(hedgeX, z, 0.5)) shrub(stuff, hedgeX, 0, z, r);
    }
  for (let s of [-1, 1])
    for (let i = -63; i < 14; i += 2) {
      pine(stuff, s * (71 + random()), i, 1.084 + random() * 0.522);
      shrub(stuff, s * 70.48, 0, i, 0.981 + random() * 0.313);
    }
  for (let i = 0; i < 35; i++)
    pine(stuff, random() * 86 - 38, 20.528 + random() * 12, 1.287 + random() * 0.687);
  const flowers = ['#ff8172', '#fff9d2', '#ffbb31', '#ffb2b2', '#ffeeda'];
  for (const [x, z, count] of [
    [-10.05, -2.014, 11],
    [-6.35, -1.22, 7],
    [-9.74, 4.701, 7],
    [-5.416, 4.756, 6],
    [-1.728, 4.569, 8],
    [11, 4.19, 11],
    [-14.27, -0.63, 7],
    [16, -1, 14],
    [-15, 10.469, 9],
    [7.334, 10.539, 8],
    [6.767, -3.57, 7],
    [-16, 4.72, 6],
  ]) {
    for (let i = 0; i < count; i++)
      flower(
        stuff,
        x + random() * 1.687 - 0.896,
        0,
        z + random() * 1.006 - 0.502,
        flowers[i % 5],
        1.013 + random() * 0.623,
        random() - 0.533
      );
  }
  for (let i = 0; i < 333; i++) {
    const x = -20 + random() * 40,
      z = -4.623 + random() * 16.153;
    if (
      (z > -0.1 && z < 3.871) ||
      (z > 7.556 && z < 9.97) ||
      (x > -9.076 && x < 1.663 && z < 0) ||
      (x > 1 && x < 9) ||
      [-15.82, 11.55, -1, -11.68, 14.58, 17.83].some((u) => Math.abs(x - u) < 1.09)
    )
      continue;
    if (i % 4 === 0) grass(stuff, x, 0, z, 0.659 + random() * 0.567);
    else ball(land, i % 2 ? '#98cc5e' : '#b6de71', x, -0.014, z, 0.075 + random() * 0.184, 0.021, 0.132, 0);
  }
  for (const [x, z] of [
    [-1.633, -6.316],
    [-0.967, -6.389],
    [0.385, -6.269],
    [-10.442, -2.945],
    [-5.984, -2.866],
    [-9.22, 4.42],
    [-8.476, 10.653],
    [-3.842, 5.454],
    [-12.662, -1.629],
    [10.321, 4.465],
    [14.044, -1.309],
    [-17.522, 10.32],
    [11.053, 10.215],
    [15.857, 10.357],
  ]) {
    shrub(stuff, x, 0, z, 0.673);
    circle(x, z, 0.386);
  }
  // 河岸、浅滩、木码头
  box(land, '#55c9ce', 0, -0.35, 14.743, 260, 0.244, 6.52);
  box(land, '#93cb6c', 0, -0.357, 31.66, 260, 0.69, 28.4);
  box(land, '#d8a362', 0, -0.212, 11.972, 260, 0.367, 0.19);
  path(0, 11.892, 260, 0.552, '#f1d791', -0.099);
  for (let j = 0; j < 232; j++) {
    const x = -108 + j * 0.936;
    if (Math.abs(x - 4) < 2.17) continue;
    ball(
      stuff,
      j % 2 ? '#bbc8a1' : '#9da998',
      x,
      -0.193,
      12.21,
      0.437 + random() * 0.277,
      0.193 + random() * 0.141,
      0.454,
      0
    );
    if (j % 4 === 1) grass(stuff, x, 0, 11.758, 1.344);
  }
  const pier = group(stuff, 4, 0, 13.79);
  for (let j = 0; j < 10; j++) {
    const z = j * 0.443 - 2.034;
    box(pier, j % 2 ? '#d88c4a' : '#d0804a', 0, 0.03, z, 3.066, 0.172, 0.42);
    for (const d of [-1, 1]) tube(pier, '#805138', 1.072 * d, 0.121, z, 0.041, 0.047, 0.014, 6);
  }
  for (const d of [-1, 1]) {
    for (let j = 0; j < 3; j++) {
      const z = j * 1.731 - 1.791;
      tube(pier, wood, 1.311 * d, 0.186, z, 0.16, 0.185, 1.192);
      tube(pier, '#ffc576', 1.311 * d, 0.761, z, 0.174, 0.179, 0.119);
      tube(pier, '#f8eac2', 1.311 * d, 0.572, z, 0.173, 0.175, 0.097);
      if (j < 2) {
        const P = (k) => [1.311 * d, 0.544 - 0.21 * Math.sin((k * PI) / 6), z + (k * 1.731) / 6];
        for (let k = 0; k < 6; k++) rod(pier, '#e9be73', P(k), P(k + 1), 0.031);
      }
    }
  }
  keepLandmark(3, pier);
  keepLandmark(5);
  const scope = brassScope(stuff, 4.126, 0.114, 14.753);
  scope.telescope.scale.setScalar(0.869);
  const rowboat = riverBoat(root, 6.614, -0.128, 14.438, 1.02, 0.971);
  fuse(rowboat);
  for (const x of [-15.714, -9.62, -4.271, 0.372, 8.183, 12.669, 17.068]) {
    riverReeds(stuff, x, 12.18, 1.157);
    riverReeds(stuff, x + 0.61, 12.31, 0.936);
  }
  for (let j = 0; j < 60; j++)
    box(
      fx,
      '#9ae7d9',
      random() * 42 - 21,
      -0.218,
      12.49 + random() * 4.351,
      0.185 + random() * 0.935,
      0.021,
      0.061
    );
  for (let i = 0; i < 24; i++) {
    const x = random() * 40 - 20,
      z = random() * 3.78 + 13;
    if (x < 6 && x > 2) continue;
    tube(fx, '#6eb86b', x, -0.209, z, 0.264, 0.251, 0.031, 7);
    if (i % 3 === 0) petal(fx, '#ffd3db', x, -0.164, z, 0.136, 6).rotation.x = -1.33;
  }
  const streets = buildDistricts({ root, rect, circle, fruitTree, lamp, bench, flags, farmWoods });
  fuse(farmWoods);
  garlands.forEach((g) => fuse(g));
  fuse(land);
  fuse(stuff);
  fuse(fx);
  const bubbles = Array.from({ length: 8 }, (_, j) =>
    ball(root, '#d2ffff', 5, 1, 2, 0.082, 0.089, 0.087, 0)
  );
  const ringMat = new T.MeshBasicMaterial({
    color: 0xfff9c8,
    transparent: true,
    opacity: 0.96,
    depthWrite: false,
  });
  const cursor = ring(root, ringMat, 0, 0.132, 0, 0.359, 0.038, 24);
  cursor.rotation.x = -PI / 2;
  cursor.visible = false;
  const smoke = Array.from({ length: 3 }, (_, i) =>
    ball(root, '#fffcf3', -6.35, 5.668, -6.616, 0.153, 0.177, 0.171, 1)
  );
  function tick(t, x, z, other = null) {
    // 北岸经过谷仓时把林带的高树降至灌木后，避免遮住步道。
    farmWoods.position.y = -5.28 * clamp((-z - 28) / 3, 0, 1) * clamp((z + 42) / 7, 0, 1);
    rowboat.position.y = -0.129 + 0.042 * Math.sin(1.631 * t);
    rowboat.rotation.z = 0.046 * Math.cos(1.234 * t);
    fx.position.x = 0.364 * Math.sin(t * 0.564);
    fx.position.z = 0.16 * Math.sin(t * 0.463);
    cursor.scale.setScalar(0.36 + 0.04 * Math.sin(t * 6.323));
    for (let i = 0; i < 8; i++) {
      const p = (0.642 * t + i * 0.235) % 1,
        a = (i * PI) / 4;
      bubbles[i].position.set(
        5 + Math.sin(a) * (1.201 + p * 0.443),
        0.66 + 0.504 * Math.sin(PI * p),
        2.05 + Math.cos(a) * (1.201 + p * 0.443)
      );
    }
    for (let i = 0; i < smoke.length; i++) {
      const p = (0.246 * t + i / 3) % 1;
      smoke[i].position.set(-6.369 + 0.914 * p, 5.317 + p * 2.495, -6.61);
      smoke[i].scale.setScalar(0.321 * Math.sin(PI * p) * clamp((z + 11) / 2, 0, 1));
    }
    // 镜头转向聊天对象后，重新计算画面中树冠和灯柱是否挡住任何一方。
    const m = camera.matrixWorld.elements;
    function blocks(ox, oy, oz, r, ry) {
      const overlaps = (px, pz) => {
        const dx = ox - px,
          dy = oy - 1 / townUnit,
          dz = oz - pz;
        const u = m[0] * dx + m[2] * dz,
          v = m[4] * dx + m[5] * dy + m[6] * dz;
        const depth = m[8] * dx + m[9] * dy + m[10] * dz;
        return depth > 0.12 && Math.abs(u) < r + 0.422 / townUnit && Math.abs(v) < ry + 0.799 / townUnit;
      };
      return overlaps(x, z) || (other && overlaps(other.x, other.z));
    }
    for (const o of garlands) o.visible = !blocks(o.position.x, 2.88, o.position.z, 2.54, 0.54);
    farmScene(t, z, blocks);
    streets.tick(t, x, z, blocks);
    for (const a of canopies) {
      a.top.visible = !blocks(a.x, 2.69 * a.s, a.z, 1.54 * a.s, 1.47 * a.s);
      a.tree.visible = !blocks(a.x, 1.27 * a.s, a.z, 0.23 * a.s, 1.092 * a.s);
    }
    for (const o of lamps) o.visible = !blocks(o.position.x, 1.83, o.position.z, 0.286, 1.55);
  }
  return {
    root,
    tick,
    walls,
    cursor,
    scenery: { canopies, benches, swing },
    corners: streets.corners,
    obscured: streets.obscured,
    buildings: streets.buildings,
    ...nightLights(root, lamps, streets.obscured),
  };
}
// 一块地只在阶段切换时重建作物，浇水状态使用真实时间戳，可以跨存档生长。
function plantMesh(plot, p, stage) {
  const g = group(null, p.x, 0.127, p.z);
  if (stage === 0) return g;
  g.scale.set(1.094, 1.15, 1.094);
  if (stage >= 2) box(g, '#955b39', 0, -0.008, 0, 1.369, 0.018, 1.411);
  for (let j = 0; j < 3; j++) {
    const x = [-0.339, 0.281, 0.052][j],
      z = [0.139, 0.263, -0.34][j];
    if (stage === 1) {
      ball(g, '#ffda8c', x, 0.036, z, 0.094, 0.054, 0.061, 1);
      continue;
    }
    const s = stage === 2 ? 0.45 : stage === 3 ? 0.745 : 1;
    const sprig = group(g, x, 0, z);
    sprig.scale.setScalar(s);
    if (plot.crop >= 3) {
      tube(sprig, '#589237', 0, 0.272, 0, 0.026, 0.047, 0.58, 6);
      for (const d of [-1, 1]) ball(sprig, '#78b448', 0.138 * d, 0.258, 0, 0.09, 0.218, 0.055, 0, -d * 0.64);
      if (stage >= 3) {
        const col = stage === 4 ? crops[plot.crop].color : '#9fc953';
        if (plot.crop === 5) {
          for (let j = 0; j < 5; j++) ball(sprig, col, 0, 0.41 + 0.08 * j, 0, 0.115, 0.093, 0.109);
        } else if (plot.crop === 4) {
          for (let j = 0; j < 7; j++)
            ball(
              sprig,
              col,
              0.135 * Math.cos((TAU * j) / 7),
              0.206,
              0.135 * Math.sin((TAU * j) / 7),
              0.155,
              0.199,
              0.158
            );
        } else {
          for (const d of [-1, 1])
            ball(sprig, col, 0.123 * d, 0.452 + 0.073 * d, 0.067, 0.142, 0.139, 0.142, 1);
        }
      }
    } else if (plot.crop === 0) {
      if (stage >= 3) {
        tube(sprig, '#ff8c26', 0, 0.123, 0, 0.153, 0.086, 0.264, 8);
        ball(sprig, '#ff992d', 0, 0.251, 0, 0.144, 0.057, 0.141, 1);
      }
      for (let i = -1; i <= 1; i++)
        ball(sprig, '#4f9e3a', i * 0.119, stage === 2 ? 0.196 : 0.389, 0, 0.076, 0.246, 0.087, 0, -i * 0.49);
    } else if (plot.crop === 1) {
      for (let i = -1; i <= 1; i++)
        ball(sprig, '#459547', i * 0.174, 0.221, 0, 0.147, 0.22, 0.115, 0, -i * 0.653);
      if (stage === 4) {
        loft(
          sprig,
          '#fa4149',
          [
            [0.044, 0.027, 0.03, 0, 0.164],
            [0.236, 0.139, 0.139, 0, 0.157],
            [0.324, 0.103, 0.096, 0, 0.139],
          ],
          7
        );
        for (let s of [-1, 1]) ball(sprig, '#ffe69f', s * 0.052, 0.215, 0.276, 0.017);
        ball(sprig, '#479e32', 0, 0.337, 0.146, 0.13, 0.031, 0.094);
      } else if (stage === 3) petal(sprig, '#fff8f1', 0, 0.306, 0.124, 0.111);
    } else {
      tube(sprig, '#679934', 0, 0.412, 0, 0.025, 0.042, 0.833, 6);
      for (let s of [-1, 1])
        ball(sprig, '#529a43', s * 0.118, 0.362 + s * 0.116, 0, 0.101, 0.218, 0.076, 0, -s * 0.586);
      if (stage === 4) petal(sprig, '#ffc325', 0, 0.813, 0, 0.258, 10, '#a56937').rotation.x = -0.43;
      else ball(sprig, '#81bf44', 0, 0.772, 0, 0.129, 0.164, 0.122, 0);
    }
  }
  return fuse(g);
}

// 首页与街区复用同一套房屋、信箱和果树模型。
// 房屋前立面。斜面屋顶、檐边、窗格、花箱及遮阳篷均用几何体搭建。
function cottageModel(stuff, x, z, theme, index) {
  const wood = '#a36743',
    cream = '#fff2d2',
    leaf = '#65ad5c';
  const house = group(stuff, x, 0, z),
    [roof, light, edge, paintWall] = theme;
  const d = 2.32;
  box(house, '#bf8865', 0, 0.235, 0, 5.52, 0.47, 4.73);
  box(house, paintWall, 0, 1.566, 0, 5.3, 2.459, 4.57);
  box(house, cream, 0, 0.502, 0, 5.41, 0.162, 4.65);
  // 山墙和屋顶
  const gable = tube(house, paintWall, 0, 3.337, 0, 1, 1, 4.54, 3);
  gable.rotation.x = PI / 2;
  gable.rotation.y = PI;
  gable.scale.set(3.06, 4.54, 1.344);
  for (const s of [-1, 1]) {
    box(house, wood, s * 2.542, 1.62, d, 0.172, 2.45, 0.17);
    box(house, edge, s * 1.498, 3.59, 0, 3.676, 0.255, 5.47, -s * 0.572);
    for (let j = 0; j < 5; j++) {
      const u = j * 0.615 + 0.31;
      box(house, j % 2 ? roof : light, s * u, 4.695 - u * 0.647, 0, 0.802, 0.151, 5.568, -s * 0.572);
      box(house, roof, s * (u + 0.068), 4.735 - u * 0.647, 0, 0.646, 0.085, 5.597, -s * 0.572);
    }
    box(house, cream, s * 1.498, 3.573, 2.762, 3.66, 0.149, 0.136, -s * 0.572);
    box(house, edge, s * 1.525, 3.719, 2.825, 3.683, 0.154, 0.113, -s * 0.572);
    for (let i = 0; i < 4; i++) box(house, edge, s * 2.76, 2.584, i * 1.422 - 2.126, 0.185, 0.209, 0.211);
  }
  tube(house, light, 0, 4.714, 0, 0.167, 0.167, 5.75, 8).rotation.x = PI / 2;
  box(house, '#be7252', 1.427, 4.122, -1, 0.676, 1.883, 0.74);
  box(house, '#f4dda2', 1.427, 5.06, -1, 0.82, 0.205, 0.88);
  box(house, '#835543', 1.427, 5.196, -1, 0.677, 0.1, 0.71);
  for (const a of [0, PI / 2, -PI / 2]) {
    const frame = group(house);
    frame.rotation.y = a;
    for (const s of [-1, 1]) {
      const win = group(frame, s * (a ? 1.11 : 1.679), 1.699, a ? 2.675 : 2.318);
      box(win, wood, 0, 0, 0, 1.126, 1.172, 0.18);
      box(win, '#608c9a', 0, 0.013, 0.098, 0.94, 1.012, 0.048);
      box(win, '#a3d8d2', 0, 0.212, 0.125, 0.847, 0.431, 0.011);
      for (let k = -1; k <= 1; k++) {
        box(win, cream, k * 0.457, 0, 0.132, 0.069, 1.003, 0.049);
        box(win, cream, 0, k * 0.494, 0.128, 0.99, 0.07, 0.061);
      }
      box(win, cream, 0, -0.576, 0.111, 1.317, 0.123, 0.393);
      if (!a) {
        for (const k of [-1, 1]) box(win, light, k * 0.675, -0.014, 0.063, 0.186, 1.058, 0.091);
        if (index !== 2) {
          box(win, '#c5844b', 0, -0.702, 0.212, 1.168, 0.32, 0.395);
          box(win, '#dc985b', 0, -0.602, 0.224, 1.238, 0.095, 0.421);
          for (let j = -2; j <= 2; j++) {
            ball(win, leaf, j * 0.218, -0.532, 0.24, 0.186, 0.155, 0.136);
            petal(win, j % 2 ? '#ff7668' : '#ffe685', j * 0.205, -0.424, 0.343, 0.111, 5).rotation.x = -0.35;
          }
        }
      }
    }
  }
  // 圆窗、门把手与两级台阶
  disc(house, cream, 0, 3.518, 2.345, 0.474, 0.182, 24);
  disc(house, '#71a8af', 0, 3.518, 2.451, 0.372, 0.056, 24);
  box(house, cream, 0, 3.518, 2.484, 0.078, 0.792, 0.036);
  box(house, cream, 0, 3.518, 2.484, 0.781, 0.066, 0.031);
  disc(house, wood, 0, 1.988, 2.317, 0.785, 0.198, 20);
  box(house, wood, 0, 1.087, 2.339, 1.566, 1.876, 0.207);
  disc(house, light, 0, 1.981, 2.451, 0.641, 0.082, 20);
  box(house, light, 0, 1.142, 2.45, 1.291, 1.844, 0.106);
  for (let j = -2; j <= 2; j++) box(house, roof, j * 0.212, 1.099, 2.507, 0.029, 1.637, 0.025);
  disc(house, cream, 0, 1.956, 2.53, 0.353, 0.069);
  disc(house, '#87cac6', 0, 1.956, 2.584, 0.262, 0.054);
  box(house, cream, 0, 1.956, 2.61, 0.055, 0.577, 0.05);
  box(house, cream, 0, 1.956, 2.61, 0.554, 0.05, 0.05);
  ball(house, '#ffc54f', 0.42, 1.06, 2.586, 0.097, 0.101, 0.099, 1);
  box(house, '#d59861', 0, 0.105, 2.61, 2.136, 0.224, 1.039);
  box(house, '#ecbe89', 0, 0.255, 2.423, 1.895, 0.182, 0.809);
  if (index === 2 || index === 3) {
    for (let j = -5; j <= 5; j++) {
      const c = j % 2 ? cream : index === 2 ? '#de5f3e' : light;
      box(house, c, j * 0.45, 2.711, 2.806, 0.452, 0.114, 1.198).rotation.x = 0.291;
      ball(house, c, j * 0.45, 2.491, 3.368, 0.24, 0.211, 0.079, 1);
    }
  } else {
    for (let j = -1; j <= 1; j++) {
      box(house, wood, j * 0.675, 2.628, 2.522, 0.094, 0.092, 0.524);
    }
    box(house, cream, 0, 2.732, 2.607, 1.969, 0.124, 0.757).rotation.x = 0.15;
    box(house, roof, 0, 2.811, 2.616, 2.064, 0.131, 0.815).rotation.x = 0.15;
  }
  if (index === 0) {
    // 屋檐边的风铃
    const ornament = group(house, -0.935, 2.093, 2.863);
    tube(ornament, wood, 0, 0.224, 0, 0.022, 0.022, 0.584);
    tube(ornament, '#ffb339', 0, -0.025, 0, 0.091, 0.191, 0.207);
    ball(ornament, cream, 0, -0.144, 0, 0.059);
  }
  // 窗沿砖纹、烟囱和屋瓦接缝
  for (const d of [-1, 1]) {
    for (let i = 0; i < 4; i++)
      box(
        house,
        '#d9976f',
        d * (2.347 - (i % 2) * 0.098),
        0.685 + i * 0.381,
        2.312,
        0.301 + (i % 2) * 0.135,
        0.129,
        0.06
      );
    for (let row = 0; row < 5; row++) {
      const u = 0.383 + row * 0.615;
      for (let j = 0; j < 7; j++)
        box(
          house,
          light,
          d * u,
          4.796 - u * 0.647,
          -2.427 + j * 0.759 + (row % 2) * 0.319,
          0.667,
          0.037,
          0.054,
          -d * 0.575
        );
    }
  }
  for (let j = 0; j < 3; j++) box(house, '#efb17e', 1.428, 4.271 + j * 0.285, -1, 0.702, 0.049, 0.768);
  if (index === 2) {
    bakerySign(house, 0, 3.609, 2.622, 1.176);
    for (let d of [-1, 1]) {
      for (let i = -1; i <= 1; i++)
        bakeryLoaf(house, d * 1.678 + 0.349 * i, 1.222, 2.55, 0.574, i === 0 ? 4 : 0, 0.221);
      bouquet(house, 2.422 * d, 0, 2.89, 1.267, '#e66740', 1);
      creeper(house, d * 2.333, 2.56, 3.29, 0.784, 5);
    }
  }
  return house;
}

function makePostbox(parent, x, z) {
  const wood = '#a36743',
    cream = '#fff2d2';
  const post = group(parent, x, 0, z);
  post.rotation.y = -0.272;
  box(post, wood, 0, 0.551, 0, 0.16, 1.107, 0.16);
  box(post, '#dd5842', 0, 1.094, 0, 0.627, 0.434, 0.557);
  tube(post, '#f8714c', 0, 1.279, 0, 0.321, 0.321, 0.562, 12).rotation.x = PI / 2;
  box(post, cream, 0, 1.135, 0.289, 0.481, 0.081, 0.024);
  box(post, '#f8c249', 0.337, 1.447, 0, 0.06, 0.545, 0.056);
  box(post, '#ec5f3f', 0.435, 1.632, 0, 0.19, 0.16, 0.061);
  return post;
}
function orchardTree(root, x, z, s = 1, kind = 0) {
  const tree = group(root, x, 0, z);
  tree.scale.setScalar(s);
  tube(tree, '#95613d', 0, 0.976, 0, 0.144, 0.261, 2.078, 7);
  for (const u of [-1, 1]) rod(tree, '#8b5837', [0, 1.024, 0], [u * 0.609, 1.785, 0.061], 0.157, 0.083);
  const top = group(root, x, 0, z);
  top.scale.setScalar(s);
  const cols = [
    ['#589f4e', '#72b642', '#93c94b'],
    ['#db7b78', '#f89994', '#fcbda4'],
    ['#2f9565', '#53a956', '#76c264'],
    ['#8f76bd', '#b098dc', '#dbb7ee'],
    ['#da7340', '#f39b42', '#ffc652'],
  ][kind];
  ball(top, cols[0], 0, 2.368, 0, 1.42, 1.132, 1.311, 1);
  ball(top, cols[1], -0.655, 2.688, -0.153, 1.081, 0.963, 1.08, 1);
  ball(top, cols[1], 0.656, 2.547, -0.101, 1.036, 1.078, 1.051, 1);
  ball(top, cols[2], -0.085, 3.335, -0.154, 1.181, 1.033, 1.091, 1);
  if (kind === 3) {
    for (let i = 0; i < 9; i++) {
      const a = i * 2.399,
        xx = 1.382 * Math.sin(a),
        zz = 1.206 * Math.cos(a);
      for (let j = 0; j < 2 + (i % 3); j++)
        ball(top, j < 2 ? '#b995de' : '#ddb9ed', xx, 2.32 - j * 0.211, zz, 0.199 - j * 0.039, 0.23, 0.153);
    }
  }
  if (kind === 0 || kind === 2)
    for (let i = 0; i < 8; i++) {
      const a = i * 2.399,
        y = 2.045 + (i % 3) * 0.4,
        xx = 1.335 * Math.sin(a),
        zz = 1.12 * Math.cos(a);
      ball(top, kind === 2 ? '#ffb224' : '#ef5847', xx, y, zz, 0.212, 0.207, 0.223, 1);
      ball(top, '#497c38', xx + 0.052, y + 0.219, zz, 0.145, 0.057, 0.093, 0, 0.428);
    }
  shadow(root, x, z, 3.67 * s, 2.837 * s, 0.023);
  fuse(tree);
  fuse(top);
  return { x, z, s, top, tree, kind };
}
