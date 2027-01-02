// 麦穗面包屋。三维店堂宽 15 米，左边是烘焙区，中间陈列面包，右边是靠窗的茶座。
function makeBakery() {
  const root = group(scene),
    shell = group(root),
    oven = group(root),
    counter = group(root),
    dining = group(root),
    baker = makeActor(person.ISFJ),
    player = makeActor(state.actor);
  const walnut = '#86472e',
    honey = '#cd7e42',
    oak = '#a85d35',
    trim = '#f6bb72',
    milk = '#fff2ce',
    dark = '#285853',
    teal = '#458a78',
    mint = '#74b499',
    cherry = '#c85038',
    rust = '#d06543',
    glaze = '#ffcd62';
  const bulbs = unlit('#fff2b4'),
    glass = unlit('#9fdbe0'),
    light = unlit('#ffe0a1');
  const obstacles = [],
    hits = [],
    lights = [];
  function block(x, z, w, d) {
    obstacles.push({ x, z, w: w / 2, d: d / 2 });
  }
  function station(mesh, task) {
    mesh.userData.task = task;
    hits.push(mesh);
  }

  box(shell, walnut, 0, -0.31, 0, 15.53, 0.61, 8.77);
  box(shell, honey, 0, -0.133, 0, 15.59, 0.224, 8.806);
  box(shell, trim, 0, -0.112, 4.405, 15.47, 0.042, 0.044);
  box(shell, '#dda863', 0, 0.009, 0, 15.17, 0.038, 8.603);
  for (let i = 0; i < 20; i++)
    for (let j = 0; j < 11; j++) {
      const x = -7.126 + i * 0.75,
        z = -3.8 + j * 0.76;
      const border = i === 0 || j === 0 || i === 19 || j === 10;
      box(shell, border ? '#b87543' : (i + j) % 2 ? '#efc27d' : '#ffe5b4', x, 0.038, z, 0.741, 0.064, 0.749);
      if (border) box(shell, trim, x, 0.076, z, 0.203, 0.013, 0.203).rotation.y = PI / 4;
    }
  // 后墙和两侧切面。左面墙的挂架留出活动空间。
  for (const d of [0, -1, 1]) {
    const wall = group(shell, d * 7.59, 0, d ? 0 : -4.26);
    const w = d ? 8.81 : 15.345,
      h = d === 1 ? 1.05 : 4.955;
    wall.rotation.y = (-d * PI) / 2;
    box(wall, d === -1 ? '#fbd49c' : '#ffdea6', 0, h / 2, 0, w, h, 0.198);
    for (let i = 0; i < w / 0.4; i++) {
      const x = -w / 2 + 0.2 + i * 0.4;
      box(wall, i % 2 ? '#b66539' : '#c67545', x, 0.599, 0.12, 0.393, 1.15, 0.106);
      if (!d && i % 2)
        for (let j = 0; j < 5; j++)
          box(wall, '#f4c688', x, 1.689 + j * 0.635, 0.102, 0.093, 0.093, 0.011, PI / 4);
    }
    box(wall, walnut, 0, 0.164, 0.189, w, 0.226, 0.189);
    box(wall, honey, 0, 1.217, 0.207, w, 0.131, 0.223);
    box(wall, oak, 0, h, 0.05, w + 0.16, 0.241, 0.368);
    if (d !== 1) {
      box(wall, trim, 0, h - 0.196, 0.147, w, 0.126, 0.141);
      for (let j = -1; j <= 1; j++) box(wall, walnut, j * (w / 2 - 0.047), h / 2, 0.081, 0.206, h, 0.242);
    }
  }
  // 大窗、四周的绿叶与陶盆
  function windowSeat(x, width) {
    const pane = group(shell, x, 2.77, -4.01);
    box(pane, teal, 0, 0, 0, width + 0.315, 2.916, 0.243);
    box(pane, glass, 0, 0, 0.127, width, 2.641, 0.102);
    for (let j = -1; j <= 1; j++) {
      box(pane, milk, j * (width / 2 - 0.041), 0, 0.212, 0.078, 2.676, 0.129);
      box(pane, milk, 0, 1.284 * j + 0.132 * (1 - Math.abs(j)), 0.22, width, 0.084, 0.136);
    }
    for (const d of [-1, 1]) {
      for (let j = 0; j < 3; j++)
        loft(
          pane,
          '#fff4ca',
          [
            [-1.338, 0.131, 0.069, d * (width / 2 - 0.13 * j), 0.337],
            [-0.411, 0.092, 0.094, d * (width / 2 - 0.092 * j), 0.397],
            [1.44, 0.171, 0.099, d * (width / 2 - 0.16 * j - 0.083), 0.367],
          ],
          7
        );
      box(pane, rust, d * (width / 2 - 0.092), -0.441, 0.444, 0.411, 0.125, 0.172);
    }
    box(pane, oak, 0, -1.444, 0.231, width + 0.583, 0.155, 0.678);
    bouquet(pane, -width * 0.292, -1.366, 0.324, 0.826);
    bouquet(pane, width * 0.32, -1.366, 0.343, 0.553, rust, 2);
    for (let j = 0; j < 8; j++) {
      const v = width / 8;
      const x = (j - 3.5) * v,
        c = j % 2 ? milk : '#df6642';
      box(pane, c, x, 1.361, 0.479, v + 0.005, 0.137, 0.996).rotation.x = 0.38;
      ball(pane, c, x, 1.157, 0.904, v * 0.528, 0.188, 0.083, 1);
    }
  }
  windowSeat(5.36, 3.299);
  // 烤炉采用深色内膛，拱形砖环、烟囱、烤盘和柴火分别建模
  const firepit = group(oven, -5.728, 0, -2.78);
  block(-5.72, -2.67, 3.438, 2.34);
  box(firepit, walnut, 0, 0.719, 0, 3.148, 1.327, 2.209);
  box(firepit, '#663528', 0, 0.724, 1.113, 2.579, 0.853, 0.055);
  for (let k = -4; k <= 4; k++)
    for (let j = 0; j < 3; j++) {
      const x = k * 0.265 + (j % 2) * 0.091,
        y = 0.441 + j * 0.246;
      disc(firepit, j % 2 ? '#ae652e' : '#e6954f', x, y, 1.182, 0.119, 0.163, 8);
      disc(firepit, '#f1bf73', x, y, 1.268, 0.058, 0.014, 7);
    }
  box(firepit, trim, 0, 1.357, 0.068, 3.36, 0.207, 2.37);
  loft(
    firepit,
    rust,
    [
      [1.405, 1.56, 1.09],
      [2.112, 1.617, 1.212],
      [2.83, 1.28, 1.107],
      [3.415, 0.792, 0.577],
      [3.563, 0.643, 0.541],
    ],
    18
  );
  box(firepit, oak, 0, 4, -0.15, 1.311, 1.594, 0.866);
  for (let j = 0; j < 4; j++)
    box(firepit, j % 2 ? rust : '#b95139', 0, 3.69 + j * 0.291, -0.14, 1.382, 0.269, 0.953);
  disc(firepit, '#452624', 0, 1.762, 1.158, 0.99, 0.169, 24);
  box(firepit, '#452624', 0, 1.664, 1.174, 1.966, 0.404, 0.154);
  for (let j = 0; j <= 10; j++) {
    const a = ((j - 5) * PI) / 11;
    box(
      firepit,
      [trim, '#e98d51', '#f1a662'][j % 3],
      1.131 * Math.sin(a),
      1.733 + 1.132 * Math.cos(a),
      1.213,
      0.302,
      0.385,
      0.295,
      -a
    );
  }
  box(firepit, '#633731', 0, 1.276, 1.309, 2.095, 0.344, 0.315);
  box(firepit, '#e7a45f', 0, 1.427, 1.324, 2.197, 0.093, 0.546);
  for (let j = -2; j <= 2; j++)
    rod(firepit, walnut, [j * 0.327 - 0.134, 1.558, 1.294], [j * 0.327 + 0.151, 1.687, 1.346], 0.083);
  const flames = [];
  for (let i = -4; i < 5; i++) {
    const fire = group(root, -5.728 + i * 0.173, 1.57, -1.456);
    const red = unlit(i % 2 ? '#ff8536' : '#ff5722');
    ball(fire, red, 0, 0.16, 0, 0.124, 0.224, 0.065, 1);
    tube(fire, red, 0.021, 0.395, 0, 0.009, 0.123, 0.437, 7).rotation.z = -0.22;
    ball(fire, bulbs, 0, 0.093, 0.063, 0.069, 0.178, 0.051, 1, 0.15);
    flames.push(fire);
  }
  const blaze = glowSprite(root, '#ff8844', -5.71, 1.835, -1.27, 3.66, 0.653);
  const hearth = new T.PointLight('#ff9548', 3.1, 4.68);
  hearth.position.set(-5.73, 1.997, -1.005);
  root.add(hearth);
  for (let j = 0; j < 2; j++) {
    const stick = group(oven, -7.014 + j * 0.362, 0, -1.294);
    stick.rotation.z = -0.146 + j * 0.267;
    rod(stick, honey, [0, 0.126, 0], [0, 1.633, -0.071], 0.046);
    ball(stick, trim, 0, 1.742, -0.071, 0.227, 0.414, 0.066, 1);
  }
  // 面包架与果酱罐
  function jar(g, x, y, z, color, size = 1) {
    const o = group(g, x, y, z);
    o.scale.setScalar(size);
    tube(o, color, 0, 0.201, 0, 0.154, 0.162, 0.327, 12);
    tube(o, milk, 0, 0.217, 0, 0.163, 0.165, 0.115, 12);
    disc(o, color, 0, 0.22, 0.165, 0.043, 0.022, 9);
    tube(o, honey, 0, 0.401, 0, 0.175, 0.173, 0.084, 12);
    ball(o, trim, 0, 0.477, 0, 0.052, 0.038, 0.05);
  }
  function breadShelf(x, z, w, yaw) {
    const rack = group(shell, x, 0, z);
    rack.rotation.y = yaw;
    box(rack, walnut, 0, 1.936, -0.393, w, 3.615, 0.129);
    for (let d of [-1, 1]) box(rack, honey, d * (w / 2 - 0.043), 1.935, 0, 0.111, 3.617, 0.829);
    for (let i = 0; i < 5; i++) {
      const y = 0.476 + i * 0.797;
      box(rack, oak, 0, y, 0, w + 0.102, 0.131, 0.94);
      box(rack, trim, 0, y, 0.455, w + 0.143, 0.084, 0.068);
      if (i === 4) {
        bouquet(rack, -w * 0.281, y + 0.078, 0, 0.782, teal, 1);
        creeper(rack, w * 0.291, y + 0.091, 0.534, 0.864, 5);
        continue;
      }
      const m = i === 2 ? 6 : 3;
      for (let j = 0; j < m; j++) {
        const xx = ((j - (m - 1) / 2) * w) / (m + 0.124);
        if (i === 2) jar(rack, xx, y + 0.067, 0.088, [cherry, glaze, teal][j % 3], 1.04);
        else bakeryLoaf(rack, xx, y + 0.181, 0.019, w * 0.326, i === 3 ? 0 : 2, 0.154 * (j - 1));
      }
    }
  }
  breadShelf(-2.799, -3.523, 2.246, 0);
  breadShelf(-7.011, 1.007, 3.219, PI / 2);
  block(-7.03, 1.01, 1.204, 3.274);
  const board = group(shell, -0.064, 3.298, -3.873);
  box(board, walnut, 0, 0, 0, 2.659, 1.657, 0.184);
  boardFace(board, 0, 0, 0.106, 2.525, 1.528, [
    ['麦穗面包屋', 0.428, 0.253],
    ['W H E A T    •    B A K E R Y', 0.761, 0.082, '#fbd384'],
  ]);
  for (const d of [-1, 1]) earOfWheat(board, d * 0.867, -0.311, 0.14, 0.63, -d * 0.24);
  const menu = group(shell, 2.386, 2.971, -3.904);
  box(menu, oak, 0, 0, 0, 1.798, 2.137, 0.202);
  boardFace(
    menu,
    0,
    0,
    0.122,
    1.649,
    2.011,
    [
      ['今日新鲜出炉', 0.171, 0.14, '#ffda88'],
      ['胡萝卜面包', 0.406, 0.124],
      ['草莓小派', 0.607, 0.123],
      ['葵花籽饼干', 0.806, 0.122],
    ],
    '#374e49'
  );
  // 花边顶棚、垂下的绿叶与吊灯。
  for (let i = 0; i < 27; i++) {
    const x = (i - 13) * 0.562,
      c = i % 2 ? '#fff8e3' : '#dc5f3f';
    box(shell, c, x, 4.916, -3.696, 0.561, 0.148, 1.197).rotation.x = 0.303;
    ball(shell, c, x, 4.673, -3.153, 0.291, 0.229, 0.122, 1);
  }
  for (let x of [-7.097, -4.17, -1.518, 1.451, 3.513, 7.224]) {
    creeper(shell, x, 4.689, -3.001, 0.927, 5 + (Math.round(Math.abs(x)) % 5));
    creeper(shell, x - 0.23, 4.711, -3.018, 0.743, 5);
  }
  for (const x of [-3.912, 3.936, 6.727]) {
    const l = group(shell, x, 0, x > 5 ? 0.717 : -0.639);
    const reach = -3.74 - l.position.z;
    rod(l, walnut, [0, 4.997, reach], [0, 4.997, 0], 0.046);
    rod(l, walnut, [0, 4.997, reach], [0, 5.105, reach], 0.066);
    tube(l, walnut, 0, 4.546, 0, 0.024, 0.024, 0.956);
    tube(l, glaze, 0, 4.002, 0, 0.081, 0.132, 0.212);
    loft(
      l,
      teal,
      [
        [3.589, 0.469],
        [3.695, 0.447],
        [3.878, 0.214],
        [3.925, 0.187],
      ],
      14
    );
    tube(l, glaze, 0, 3.568, 0, 0.486, 0.488, 0.061, 14);
    ball(l, bulbs, 0, 3.502, 0, 0.166, 0.173, 0.167, 1);
    const a = glowSprite(root, '#ffd379', x, 3.427, l.position.z + 0.11, 1.972, 0.28);
    lights.push(a);
  }

  // 低柜台。两边装玻璃罩，中央留给安安接待客人。
  const bar = group(counter, -0.681, 0, -0.598);
  block(-0.681, -0.625, 7.63, 1.755);
  box(bar, dark, 0, 0.718, 0, 7.5, 1.333, 1.57);
  for (let j = -9; j <= 9; j++)
    box(bar, j % 2 ? mint : '#6ba58d', j * 0.386, 0.712, 0.784, 0.36, 1.144, 0.067);
  box(bar, walnut, 0, 0.216, 0.058, 7.613, 0.22, 1.613);
  box(bar, honey, 0, 1.283, 0, 7.748, 0.172, 1.795);
  box(bar, trim, 0, 1.373, 0, 7.791, 0.081, 1.833);
  bakerySign(bar, 0, 0.759, 0.842, 0.855);
  for (const x of [-2.471, 2.471]) {
    const tray = group(bar, x, 1.434, 0.045);
    for (const sign of [-1, 1]) {
      for (const side of [-1, 1]) box(tray, honey, sign * 1.125, 0.333, side * 0.644, 0.047, 0.716, 0.053);
      box(tray, trim, sign * 1.125, 0.709, 0, 0.058, 0.065, 1.365);
      box(tray, honey, 0, 0.719, sign * 0.644, 2.297, 0.063, 0.054);
    }
    const clear = new T.MeshBasicMaterial({
      color: '#bcefee',
      opacity: 0.106,
      transparent: true,
      depthWrite: false,
    });
    clear.userData.own = true;
    box(tray, clear, 0, 0.344, 0, 2.249, 0.728, 1.298).castShadow = false;
    for (let j = -1; j <= 1; j++) {
      for (const d of [-1, 1]) {
        const o = group(tray, j * 0.693, 0, d * 0.311);
        tube(o, milk, 0, 0.053, 0, 0.314, 0.285, 0.075, 12);
        const kind = x < 0 ? (d === 1 ? 2 : 0) : d === 1 ? 3 : 5;
        bakeryLoaf(
          o,
          0,
          0.099,
          -0.066,
          kind === 5 ? 0.858 : kind === 2 ? 0.653 : kind === 3 ? 0.872 : 0.716,
          kind
        );
      }
      box(tray, walnut, j * 0.687, 0.085, 0.741, 0.369, 0.199, 0.069);
      box(tray, milk, j * 0.687, 0.087, 0.779, 0.292, 0.117, 0.016);
      star(tray, honey, j * 0.687, 0.088, 0.79, 0.051, 4);
    }
  }
  bouquet(bar, -0.952, 1.423, -0.119, 0.847, rust, 1);
  for (let i = 0; i < 3; i++)
    jar(bar, 0.851 + (i % 2) * 0.391, 1.415, -0.338 + 0.334 * i, [cherry, honey, teal][i], 0.848);
  tube(bar, milk, 0, 1.495, 0.26, 0.263, 0.299, 0.134);
  tube(bar, milk, 0, 1.59, 0.26, 0.548, 0.474, 0.112, 20);
  const special = group(root, -0.681, 1.624, -0.338);
  function setDessert(id) {
    while (special.children.length) discard(special.children[0]);
    const food = group(special);
    makeDish(food, id);
    fuse(food);
  }
  setDessert(1);
  function basket(g, x, z, s) {
    const a = group(g, x, 0.091, z);
    a.scale.setScalar(s);
    tube(a, honey, 0, 0.466, 0, 0.512, 0.346, 0.889, 12);
    for (let i = 0; i < 6; i++)
      tube(a, i % 2 ? trim : oak, 0, 0.133 + 0.146 * i, 0, 0.386 + 0.027 * i, 0.378 + 0.027 * i, 0.053, 12);
    for (let k = -2; k <= 2; k++) {
      const b = bakeryLoaf(a, 0.194 * k, 1.253 + 0.057 * (k % 2), 0.138 * (k % 2), 0.91, 1);
      b.rotation.z = 1.566 - k * 0.19;
      b.rotation.y = k * 0.2;
    }
  }
  basket(oven, -5.047, 0.269, 1.053);
  basket(oven, -5.93, 0.526, 0.768);
  block(-5.348, 0.253, 1.767, 1.169);
  // 两套带靠背的木椅、格子桌布和茶壶，边上放一只长软座
  const steam = [];
  function teaTable(x, z, yaw, variant) {
    const t = group(dining, x, 0.073, z);
    t.rotation.y = yaw;
    obstacles.push({ x, z, r: 0.933 });
    for (const d of [-1, 1])
      obstacles.push({ x: x + d * 1.362 * Math.cos(yaw), z: z - d * 1.362 * Math.sin(yaw), r: 0.423 });
    tube(t, walnut, 0, 0.556, 0, 0.106, 0.134, 1.11);
    tube(t, honey, 0, 0.071, 0, 0.396, 0.479, 0.132, 12);
    tube(t, honey, 0, 0.986, 0, 0.941, 0.867, 0.168, 20);
    tube(t, milk, 0, 1.073, 0, 0.946, 0.935, 0.035, 24);
    const cloth = group(t, 0, 1.104, 0);
    cloth.rotation.y = 0.375;
    for (let i = -3; i <= 3; i++)
      for (let j = -3; j <= 3; j++)
        if (i * i + j * j < 13) {
          box(
            cloth,
            (i + j) % 2 === 0 ? milk : variant ? '#a8cfb7' : '#f9bc96',
            0.211 * i,
            0,
            0.214 * j,
            0.211,
            0.014,
            0.214
          );
        }
    for (const d of [-1, 1]) {
      const seat = group(t, 1.362 * d, 0, 0);
      for (const i of [-1, 1])
        for (const j of [-1, 1])
          rod(seat, walnut, [i * 0.281, 0.015, j * 0.28], [i * 0.201, 0.588, j * 0.204], 0.055, 0.044, 7);
      tube(seat, honey, 0, 0.599, 0, 0.44, 0.437, 0.134, 14);
      tube(seat, variant ? rust : teal, 0, 0.713, 0, 0.421, 0.44, 0.133, 14);
      for (let i = -1; i <= 1; i++)
        rod(seat, honey, [0.307 * d, 0.481, i * 0.245], [0.402 * d, 1.401, i * 0.245], 0.046);
      box(seat, oak, 0.394 * d, 1.29, 0, 0.096, 0.279, 0.824);
      box(seat, trim, 0.397 * d, 1.407, 0, 0.121, 0.082, 0.883);
      shadow(root, x + d * 1.362 * Math.cos(yaw), z - d * 1.362 * Math.sin(yaw), 1.272, 1.036, 0.08);
    }
    const cup = group(t, -0.379, 1.124, 0.161);
    tube(cup, milk, 0, 0.023, 0, 0.259, 0.226, 0.038, 16);
    tube(cup, teal, 0, 0.179, 0, 0.161, 0.109, 0.27, 16);
    ring(cup, teal, -0.17, 0.188, 0, 0.081, 0.027);
    tube(cup, walnut, 0, 0.311, 0, 0.144, 0.142, 0.015);
    const vapour = group(cup, 0, 0.332, 0);
    steam.push(Array.from({ length: 4 }, () => ball(vapour, unlit('#fffde9'), 0, 0, 0, 0.021)));
    bouquet(t, 0.057, 1.124, -0.463, 0.446, variant ? rust : teal);
    tube(t, milk, 0.347, 1.161, 0.138, 0.351, 0.31, 0.072, 16);
    bakeryLoaf(t, 0.356, 1.189, 0.154, variant ? 0.805 : 0.679, variant ? 4 : 2, -0.214);
    shadow(root, x, z, 2.824, 1.984, 0.082);
  }
  teaTable(5.415, -1.47, -0.201, 0);
  teaTable(4.789, 2.395, 0.261, 1);
  box(dining, walnut, 5.366, 0.37, -3.46, 3.891, 0.624, 0.939);
  box(dining, teal, 5.362, 0.746, -3.423, 3.918, 0.221, 1.073);
  for (let j = 0; j < 4; j++)
    box(
      dining,
      j % 2 ? milk : glaze,
      4.059 + j * 0.84,
      1.046,
      -3.637,
      0.601,
      0.574,
      0.217,
      0.125 - j * 0.09
    ).rotation.x = -0.267;
  block(5.366, -3.418, 3.89, 1.08);
  // 鲜花与入口地垫
  for (const [x, z, s] of [
    [-6.815, 3.272, 1.867],
    [6.956, 3.365, 1.424],
    [3.976, -3.206, 0.815],
  ]) {
    bouquet(shell, x, 0.076, z, s, rust);
    block(x, z, s * 0.666, s * 0.602);
  }
  const mat = group(shell, -1.48, 0, 2.985);
  for (const [i, w, c] of [
    [0, 4.423, walnut],
    [1, 4.305, teal],
    [2, 4.094, '#b2c697'],
    [3, 3.991, teal],
  ])
    box(mat, c, 0, 0.079 + i * 0.008, 0, w, 0.015, w - 2.573);
  for (let j = -6; j <= 6; j++)
    box(mat, j % 2 ? milk : trim, j * 0.281, 0.117, 0, 0.111, 0.015, 0.111).rotation.y = PI / 4;
  for (const d of [-1, 1])
    for (let j = 0; j < 11; j++) box(mat, milk, d * 2.274, 0.091, 0.137 * j - 0.681, 0.213, 0.036, 0.061);
  for (const object of [shell, oven, counter, dining]) fuse(object);
  station(oven, 'oven');
  station(counter, 'oven');
  station(dining, 'tea');
  player.root.position.set(-1.491, 0.124, 1.611);
  const onShift = () => play.residents[people.indexOf(person.ISFJ)].visit.inside === 'bakery';
  baker.root.visible = onShift();
  baker.root.position.set(-0.744, 0.455, -2.035);
  player.root.scale.setScalar(0.99);
  baker.root.scale.setScalar(1.083);
  player.root.rotation.y = 0.683;
  baker.root.rotation.y = 0.17;
  root.add(baker.root, player.root);
  shadow(root, -0.751, -2.069, 1.486, 1.061, 0.083);
  const feet = shadow(root, -1.49, 1.611, 1.686, 1.11, 0.129);
  station(baker.root, 'chat');
  station(special, 'oven');
  const nav = makeNavigation(obstacles, { x1: -6.739, x2: 6.746, z1: -2.378, z2: 3.725 });
  let route = [],
    sip = 0,
    order = 0,
    gait = walkingCycle(),
    pan = 0,
    previous = false;
  const chatting = () => !!el('overlay').querySelector('.conversation');
  function aim() {
    const talk = chatting(),
      x = talk ? -0.758 : pan;
    camera.position.set(x + 2.293, 11.14, 19.811);
    camera.lookAt(x, talk ? 1.528 : 1.963, 0);
    camera.updateMatrixWorld();
  }
  function resize() {
    const aspect = innerWidth / innerHeight;
    const chat = chatting();
    const h = chat ? Math.max(8.325, 7.52 / aspect) : Math.max(11.212, Math.min(14.95, 17.645 / aspect));
    ortho(h, 0.5, chat ? 0.317 : 0.496);
    aim();
  }
  function step(t, dt) {
    const k = play.keys,
      p = player.root.position;
    if (!el('overlay').hidden) {
      route = [];
      return 0;
    }
    const val = (a, b) => Number(k.has(a) || k.has(b));
    let x = val('KeyD', 'ArrowRight') - val('KeyA', 'ArrowLeft'),
      z = val('KeyS', 'ArrowDown') - val('KeyW', 'ArrowUp');
    let speed = travelSpeed(k, true);
    if (x || z) route = [];
    else if (route.length) {
      const goal = route[0];
      x = goal.x - p.x;
      z = goal.z - p.z;
      const dist = Math.hypot(x, z);
      if (dist <= speed * dt + 0.0001) route.shift();
      speed = Math.min(speed, dist / dt);
    }
    const length = Math.hypot(x, z);
    if (!length) return 0;
    const dx = (speed * dt * x) / length,
      dz = (speed * dt * z) / length;
    const oldX = p.x,
      oldZ = p.z;
    if (nav.clear(p.x + dx, p.z)) p.x += dx;
    if (nav.clear(p.x, p.z + dz)) p.z += dz;
    turn(player.root, Math.atan2(x, z), dt);
    return Math.hypot(p.x - oldX, p.z - oldZ) / dt;
  }
  function update(t, dt) {
    if (previous !== chatting()) {
      previous = chatting();
      resize();
    }
    const move = step(t, dt),
      p = player.root.position;
    const walking = gait(move, dt);
    player.animate(t, walking.amount, Math.max(0, Math.sin(sip * PI)), walking.phase);
    feet.position.set(p.x, 0.131, p.z);
    baker.root.visible = onShift();
    baker.animate(t, 0, 0.33 + 0.391 * Math.sin(t * 2));
    const span = Math.max(0, 8.526 - (camera.right - camera.left) * 0.5);
    pan += (clamp(p.x, -span, span) - pan) * (1 - Math.exp(-dt * 6));
    aim();
    sip = Math.max(0, sip - dt);
    order = Math.max(0, order - dt);
    special.position.y = 1.624 + 0.216 * Math.sin(order * PI);
    steam.forEach((mist, i) =>
      mist.forEach((o, j) => {
        const f = (j * 0.25 + t * 0.521 + i * 0.13) % 1;
        o.position.set(0.072 * Math.sin(f * 5 + t), f * 0.768, 0);
        o.scale.setScalar((0.051 + 0.014 * sip) * Math.sin(PI * f));
      })
    );
    for (let i = 0; i < flames.length; i++)
      flames[i].scale.y = 0.823 + 0.256 * Math.sin(i * 4.72 + t * 8) + 0.187 * Math.cos(i * 0.942 + t * 12);
    blaze.material.opacity = 0.649 + 0.037 * Math.cos(t * 10);
    hearth.intensity = 3.129 + 0.341 * Math.sin(t * 8);
  }
  function click(x, y) {
    groundRay.setFromCamera(new T.Vector2((2 * x) / innerWidth - 1, 1 - (2 * y) / innerHeight), camera);
    const hit = groundRay.intersectObjects(onShift() ? hits : hits.filter((o) => o !== baker.root), true)[0];
    if (hit) {
      let o = hit.object;
      while (o && !o.userData.task) o = o.parent;
      if (o) {
        serve(o.userData.task);
        return;
      }
    }
    const pt = groundPoint(x, y);
    if (pt)
      route = nav.path(player.root.position, {
        x: clamp(pt.x, -6.35, 6.35),
        z: clamp(pt.z, -2.16, 3.666),
      });
  }
  function interact() {
    serve(player.root.position.x > 2 ? 'tea' : player.root.position.x < -3.403 ? 'oven' : 'chat');
  }
  function sky() {
    tint(glass.color, '#9fdfe3', '#485781', '#ffb978');
    lights.forEach((o) => (o.material.opacity = 0.23 + 0.389 * daylight.night));
  }

  function serve(task) {
    route = [];
    if (task === 'chat') {
      if (onShift()) talk({ info: person.ISFJ });
      else gameAction('meet', String(people.indexOf(person.ISFJ)));
      return;
    }
    if (task === 'tea') {
      sip = 1;
      state.tea++;
      save();
      chime(440, 554, 659);
      toast(onShift() ? '安安端来了一杯热乎乎的蜂蜜茶。' : '给自己倒了一杯暖暖的蜂蜜茶。');
    }
    if (task === 'oven') kitchen();
  }
  function bake(i) {
    beginBake(i);
  }
  function showDish(i) {
    order = 1;
    setDessert(i);
  }
  placeControls([
    ['cafe:tea', 'heart', '喝杯茶'],
    ['cafe:oven', 'bread', '烤点心'],
    ['cafe:chat', 'chat', '找安安'],
  ]);
  return {
    root,
    update,
    resize,
    serve,
    bake,
    showDish,
    click,
    sky,
    interact,
    player,
    actor: player,
    nav,
    baker,
  };
}
