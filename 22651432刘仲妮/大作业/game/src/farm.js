// 屋后农场。谷仓、风车、围栏和作物以同一个农场中心为基准。
function redBarn(g, x, y, z) {
  const o = group(g, x, y, z),
    red = '#ba4038',
    cream = '#fff0ce',
    teal = '#285966';
  box(o, red, 0, 1.38, 0, 5.001, 2.743, 3.554);
  for (let j = -9; j <= 9; j++)
    box(o, j % 2 ? '#d84b39' : '#cc4335', j * 0.26, 1.343, 1.782, 0.246, 2.64, 0.096);
  const roof = tube(o, '#db5440', 0, 3.135, 0, 1, 1, 3.548, 3);
  roof.rotation.x = PI / 2;
  roof.rotation.y = PI;
  roof.scale.set(2.864, 3.57, 1.037);
  box(o, cream, 0, 2.622, 1.838, 5.121, 0.122, 0.151);
  box(o, cream, 0, 1.134, 1.92, 2.449, 2.269, 0.126);
  for (const d of [-1, 1]) {
    const a = -d * 0.555;
    box(o, teal, d * 1.303, 3.439, 0, 3.268, 0.21, 4.099, a);
    for (let j = -4; j <= 4; j++)
      box(o, j % 2 ? '#437378' : '#36646b', d * 1.321, 3.553, j * 0.445, 3.272, 0.091, 0.429, a);
    box(o, cream, d * 1.342, 3.459, 2.077, 3.286, 0.16, 0.123, a);
    box(o, cream, d * 2.429, 1.348, 1.841, 0.144, 2.644, 0.131);
    box(o, '#a3382e', d * 0.558, 1.068, 2.024, 1.037, 2.085, 0.131);
    for (const k of [-1, 1]) box(o, cream, d * 0.56, 1.072, 2.101, 0.084, 2.2, 0.077, k * 0.436);
    box(o, cream, d * 1.752, 1.482, 1.846, 0.779, 0.87, 0.096);
    for (const k of [-1, 1])
      for (const j of [-1, 1])
        box(o, '#415a66', d * 1.752 + j * 0.157, 1.482 + 0.188 * k, 1.918, 0.259, 0.332, 0.061);
    ball(o, '#f6ce62', d * 0.168, 1.063, 2.218, 0.081);
  }
  box(o, cream, 0, 1.082, 2.113, 0.084, 2.181, 0.057);
  disc(o, cream, 0, 3.204, 1.833, 0.446, 0.128, 16);
  disc(o, teal, 0, 3.204, 1.912, 0.347, 0.082, 16);
  star(o, '#ffcc51', 0, 3.204, 1.967, 0.254, 5);
  return o;
}
// 用屋旁的同一条曲线铺设小路和路缘。两侧花篱留出绕过屋檐的转弯空间。
function farmApproach(g, ground, rect) {
  const { x, z } = farmCenter;
  const lane = farmLaneX;
  const trail = new T.CatmullRomCurve3(
    [
      [lane, 0.44],
      [lane, -5.2],
      [lane, z + 11.1],
      [lane - 0.44, z + 9.8],
      [x + 1.04, z + 7.55],
      [x, z + 6.56],
      [x, z + 5.4],
    ].map(([u, v]) => new T.Vector3(u, 0, v))
  );
  const random = rng(1165);
  function strip(half, y, color) {
    const points = [],
      indices = [];
    for (let j = 0; j <= 50; j++) {
      const p = trail.getPointAt(j / 50),
        d = trail.getTangentAt(j / 50);
      for (const side of [-1, 1]) points.push(p.x - side * half * d.z, y, p.z + side * half * d.x);
      const k = 2 * j;
      if (j > 0) indices.push(k - 2, k - 1, k, k, k - 1, k + 1);
      if (j % 2 || half > 1.1) continue;
      const dx = (random() - 0.5) * 1.53;
      ball(
        ground,
        j % 3 ? '#ffe6ae' : '#eabe82',
        p.x - dx * d.z,
        y + 0.003,
        p.z + dx * d.x,
        0.08 + random() * 0.115,
        0.012,
        0.075,
        0
      );
    }
    const geometry = new T.BufferGeometry();
    geometry.setAttribute('position', new T.Float32BufferAttribute(points, 3));
    geometry.setIndex(indices);
    geometry.computeVertexNormals();
    solid(ground, geometry, color, 0, 0, 0);
  }
  strip(1.113, 0.003, '#e8bd7c');
  strip(1.026, 0.008, '#f6d698');
  // 保留宅后围挡，穿过林带的支路在碰撞区留出等宽缺口。
  const wall = (l, r, a, b) => rect((l + r) / 2, (a + b) / 2, r - l, b - a);
  // 谷仓后留出林带，北岸步道从林带外通过。
  const west = lakePathX - trailHalfWidth,
    east = lakePathX + trailHalfWidth;
  wall(-21, west, -31.36, z - 7);
  wall(east, 22, -31.36, z - 7);
  wall(-21, lane - 1.42, z + 10.53, -5.48);
  wall(-21, lane - 2.09, z + 9.56, z + 10.53);
  wall(-21, lane - 2.74, z + 9.21, z + 9.56);
  wall(-21, x + 0.18, z + 8.94, z + 9.21);
  wall(-21, x - 1.55, z + 6.88, z + 8.94);
  wall(lane + 1.42, 22, z + 8.88, -5.48);
  wall(x + 4.47, 22, z + 7.83, z + 8.88);
  wall(x + 2.89, 22, z + 7.23, z + 7.83);
  wall(x + 1.57, 22, z + 6.88, z + 7.23);
  wall(-21, x - 9.08, z - 7, z - trailHalfWidth);
  wall(-21, x - 9.08, z + trailHalfWidth, z + 6.88);
  wall(x + 9.08, west, z - 7, z - trailHalfWidth);
  wall(east, 22, z - 7, z - trailHalfWidth);
  wall(x + 9.08, 22, z + trailHalfWidth, z + 6.88);
  for (let j = 0; j < 19; j++) {
    const u = (j + 14) / 34;
    const p = trail.getPointAt(u),
      d = trail.getTangentAt(u);
    for (const side of [-1, 1]) {
      const a = p.x - d.z * side * 1.56,
        b = p.z + d.x * side * 1.56;
      if (j % 2 === 0) shrub(g, a, 0, b, 0.63 + random() * 0.16);
      flower(g, a - 0.22 * side, 0.14, b + 0.18, j % 3 ? '#fff4d5' : '#ff9269', 1.42);
    }
  }
}
function buildFarm(root, g, ground, rect, circle, woods) {
  farmApproach(g, ground, rect);
  const x = farmCenter.x,
    z = farmCenter.z;
  const barn = redBarn(root, x, 0, z - 8.999);
  barn.scale.setScalar(0.932);
  const fenceColor = '#fff1c6',
    wood = '#9c5a36',
    iron = '#467e79',
    straw = '#ffc351',
    random = rng(2153);
  function rail(px, pz, len, angle = 0) {
    const o = group(g, px, 0, pz);
    o.rotation.y = angle;
    const n = Math.round(len / 1.117);
    for (let j = 0; j <= n; j++) {
      const u = len * (j / n - 0.5);
      box(o, fenceColor, u, 0.532, 0, 0.154, 1.045, 0.144);
      box(o, wood, u, 1.035, 0, 0.186, 0.092, 0.189);
    }
    for (const y of [0.386, 0.797]) box(o, fenceColor, 0, y, 0, len, 0.147, 0.093);
    rect(px, pz, angle ? 0.181 : len, angle ? len : 0.181);
  }
  for (const d of [-1, 1]) {
    rail(x + d * 4.602, z - 5.819, 6.159);
    rail(x + d * 7.644, z - 3.926, 3.864, PI / 2);
    rail(x + d * 7.644, z + 3.624, 3.95, PI / 2);
    rail(x + d * 4.594, z + 5.649, 6.189);
    for (let j = 0; j < 7; j++) {
      const px = x + d * (1.29 + j * 1.09);
      for (const v of [z - 6.249, z + 5.928]) {
        grass(g, px, 0, v, 1.52);
        flower(g, px + 0.211, 0, v, j % 2 ? '#fff0cd' : '#ff8862', 1.326);
      }
    }
  }
  box(ground, '#f2d18a', x, -0.021, z - 0.216, 2.214, 0.071, 14.176);
  box(ground, '#f3d094', x, -0.036, z, 17.66, 0.092, 2.366);
  for (let j = 0; j < 108; j++) {
    const px = x + random() * 16.4 - 8.2,
      pz = z + random() * 2.029 - 1.02;
    const tile = ball(
      g,
      j % 3 ? '#ffe6aa' : '#e8bb75',
      px,
      0.018,
      pz,
      0.052 + random() * 0.116,
      0.021,
      0.068
    );
    tile.rotation.y = random() - 0.5;
  }
  // 旋转的风车与仓库共用日夜光照。
  const mill = group(root, x + 5.804, 0, z - 9.319);
  tube(mill, '#ffedbe', 0, 1.546, 0, 0.687, 1.028, 3.104, 12);
  tube(mill, wood, 0, 3.073, 0, 0.871, 0.877, 0.184, 12);
  tube(mill, '#518c80', 0, 3.659, 0, 0.054, 1.028, 1.116, 12);
  for (let j = 0; j < 5; j++) box(mill, wood, 0, 1.014 + j * 0.135, 0.937, 0.482, 0.071, 0.057);
  const rotor = group(root, x + 5.804, 2.672, z - 8.227);
  for (let i = 0; i < 4; i++) {
    const o = group(rotor);
    o.rotation.z = (i * PI) / 2;
    box(o, wood, 0, 0.987, 0, 0.086, 2.02, 0.069);
    box(o, '#fff1cf', 0.198, 1.345, 0.057, 0.417, 1.273, 0.047);
    box(o, '#e56441', 0.211, 1.815, 0.087, 0.422, 0.174, 0.05);
    for (let j = 0; j < 4; j++) box(o, wood, 0.215, 0.785 + j * 0.394, 0.089, 0.456, 0.046, 0.066);
  }
  disc(rotor, wood, 0, 0, 0.078, 0.228, 0.171);
  disc(rotor, '#ffb534', 0, 0, 0.173, 0.126, 0.082);
  fuse(rotor);
  const hayStack = group(root);
  for (const [a, b, dy] of [
    [-5.31, -7.883, 0],
    [-3.81, -7.89, 0],
    [-4.517, -7.892, 1.078],
    [3.484, -7.674, 0],
  ]) {
    const bale = group(a < 0 ? hayStack : g, x + a, 0.567 + dy, z + b);
    box(bale, straw, 0, 0, 0, 1.447, 1.091, 1.291);
    for (let k = -3; k <= 3; k++)
      box(bale, k % 2 ? '#ffcf65' : '#e9a243', 0, k * 0.137, 0.633, 1.433, 0.074, 0.05);
    for (const k of [-1, 1]) box(bale, wood, k * 0.397, 0, 0, 0.088, 1.126, 1.343);
  }
  // 小屋右侧巷口的路牌和田边稻草人
  const sign = group(root, farmLaneX + 1.49, 1.43, -0.93);
  sign.scale.setScalar(0.77);
  box(sign, wood, 0, -0.692, 0, 0.187, 2.182, 0.161);
  box(sign, wood, 0, 0, 0, 2.058, 0.754, 0.167);
  boardFace(sign, 0, 0, 0.09, 1.963, 0.648, [['农 场  ↑', 0.536, 0.61]]);
  circle(farmLaneX + 1.49, -0.93, 0.212);
  for (const d of [-1, 1]) {
    const o = group(g, x + d * 7.621, 0, z - 2.004);
    tube(o, wood, 0, 0.891, 0, 0.054, 0.071, 1.801);
    box(o, wood, 0, 1.352, 0, 1.326, 0.083, 0.083);
    tube(o, iron, 0, 1.098, 0, 0.32, 0.432, 0.721, 9);
    ball(o, '#ffb745', 0, 1.767, 0, 0.394, 0.362, 0.373, 1);
    for (const s of [-1, 1]) {
      ball(o, '#433838', s * 0.127, 1.767, 0.35, 0.044, 0.058, 0.035);
      box(o, straw, s * 0.522, 1.308, 0, 0.307, 0.192, 0.167, -s * 0.22);
    }
    tube(o, '#d39234', 0, 2.038, 0, 0.625, 0.641, 0.077, 12);
    tube(o, '#f4c757', 0, 2.18, 0, 0.236, 0.377, 0.274, 10);
    tube(o, '#db5938', 0, 2.126, 0, 0.334, 0.39, 0.103, 10);
    petal(o, '#fff1c1', -0.269, 2.153, 0.232, 0.152);
    tube(o, '#dd5a30', 0, 1.449, 0, 0.323, 0.249, 0.14, 10);
    for (let j = 0; j < 3; j++) earOfWheat(o, 0.674 * d, 0.013, 0.21, 0.81 + j * 0.101, -0.314 * d * j);
  }
  // 北边现在是可行走的湖岸，松林止于谷仓后的灌木边界。
  for (let j = 0; j < 23; j++) {
    const px = x - 10.21 + random() * 21,
      s = 0.684 + random() * 0.39;
    if (Math.abs(px - (x + 5.804)) > 2.22) pine(woods, px, -30.61, s);
  }
  for (let j = 0; j < 13; j++) {
    const px = x + (j - 6) * 1.364;
    if (px > x - 1.8 && px < farmLaneX + 1.5) continue;
    shrub(g, px, 0, z + 7.012, 0.741);
    if (j % 2) flower(g, px, 0.29, z + 6.581, '#ffd35a', 1.766);
  }
  for (let j = 0; j < 18; j++) {
    const px = x - 8.631 + random() * 0.516,
      pz = z + (j < 9 ? -2.796 - j * 0.463 : 2.156 + (j - 9) * 0.397);
    grass(g, px, 0, pz, 1.58);
    flower(g, px, 0, pz, j % 3 ? '#fff4ca' : '#ff8d53', 1.41);
  }
  fuse(barn);
  fuse(mill);
  fuse(hayStack);
  return (t, pz, blocks) => {
    hayStack.visible = !state.life.farmLevel[1];
    rotor.rotation.z = -0.518 * t;
    barn.visible = pz > z - 10 || !blocks(x, 2, z - 9, 2.89, 3.01);
    rotor.visible = mill.visible = pz > z - 10 || !blocks(x + 5.804, 2.36, z - 9.319, 2.08, 2.82);
  };
}
// 原菜畦改为花架庭院，在小屋外保留休息与赏花的位置。
function homeGarden(g, rect, circle, swing) {
  const arch = group(g, -1.851, 0, -3.872);
  const oak = '#925532',
    mint = '#367f64',
    cream = '#fff1d2';
  for (const d of [-1, 1]) {
    box(arch, oak, 1.338 * d, 1.192, 0, 0.146, 2.358, 0.141);
    circle(-1.851 + d * 1.338, -3.872, 0.125);
    rod(arch, oak, [1.317 * d, 1.837, 0], [0.814 * d, 2.359, 0], 0.066, 0.066, 5, true);
  }
  box(arch, oak, 0, 2.411, 0, 3.267, 0.154, 0.129);
  for (let j = -4; j <= 4; j++) {
    box(arch, oak, 0.374 * j, 2.481, 0, 0.126, 0.128, 1.069);
    ball(arch, j % 2 ? '#51a45c' : '#80b956', j * 0.37, 2.562, 0.038, 0.316, 0.194, 0.452, 1);
    creeper(arch, 0.37 * j, 2.533, 0.48, 0.516, 2 + Math.abs(j));
    petal(arch, j % 3 ? '#fff5cb' : '#ff937b', 0.369 * j, 2.583, 0.439, 0.134, 6).rotation.x = -0.65;
  }
  const plank = group(swing, 0, -2.386, 0);
  for (const x of [-0.881, 0.881])
    for (const d of [-1, 1]) rod(plank, cream, [x, 2.386, d * 0.112], [x, 0.689, d * 0.284], 0.024);
  box(plank, '#ba7949', 0, 0.623, 0, 2.178, 0.147, 0.81);
  box(plank, mint, 0, 0.728, 0, 2.034, 0.132, 0.76);
  for (let k = -1; k < 2; k++)
    box(plank, k === 0 ? cream : '#ffca66', 0.539 * k, 0.887, -0.201, 0.41, 0.42, 0.173, k * 0.116);
  fuse(plank);
  rect(-1.851, -3.872, 2.193, 0.977);
  for (let j = 0; j < 20; j++) {
    const a = j * 1.841,
      x = -1.79 + 1.598 * Math.sin(a),
      z = -2.672 + 1.448 * Math.cos(a);
    if (Math.abs(x + 1.79) < 0.673) continue;
    const v = 1.211 + (j % 4) * 0.167;
    flower(g, x, 0, z, ['#fff7dc', '#fa927c', '#ffbf42'][j % 3], v);
    grass(g, x + 0.121, 0, z, 1.138);
  }
  for (let j = 0; j < 4; j++) {
    const o = tube(
      g,
      j % 2 ? '#fff0c5' : '#f5d99f',
      -1.935 + 0.174 * (j % 2),
      0.01,
      -0.334 - j * 0.684,
      0.364,
      0.376,
      0.035,
      9
    );
    o.scale.x *= 1.36;
    o.scale.z *= 0.759;
  }
  for (const d of [-1, 1]) bouquet(g, -1.847 + d * 1.287, 0, -2.581, 0.846);
}
