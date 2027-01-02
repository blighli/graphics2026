// 室内是独立的剖面小屋。可选区域按照 furniture 的顺序记录，点击模型或底部分类即可切换。
function enterRoom(place = 'room', i) {
  // 门锁最终在切换场景前判定，地图、手册、键盘和鼠标均经过这里。
  if (place === 'guest') {
    if (mode !== 'town' || !people[i]) return;
    const target = play.houses[i];
    if (distance(play.player.position, target) > target.range) return;
    if (!relation(people[i]).friend) return knock(i);
  }
  play.stop();
  play.hover(0, 0, false);
  scene.remove(play.root);
  save();
  mode = place;
  document.body.className = 'room ' + place;
  scene.fog = null;
  scene.background = null;
  sun.intensity = 1.655;
  hem.intensity = 2.19;
  back.intensity = 0.851;
  sunlight(0, 0, 8.621);
  sun.position.set(11, 21, 12);
  sun.shadow.normalBias = 0.014;
  el('controls').innerHTML = '';
  el('hint').innerHTML = '';
  home =
    place === 'venue'
      ? makeVenue(i)
      : place === 'bakery'
        ? makeBakery()
        : place === 'lookout'
          ? makeLookout()
          : makeRoom(place === 'guest' ? i : null);
  systemUI();
  statusBar();
  home.resize();
  updateTime(0, true);
  enterLifeRoom();
  chime(494, 659, 784);
}
function leaveRoom() {
  if (!home) return;
  endVisit();
  play.stop();
  home.hover?.(0, 0, false);
  discard(home.root);
  home = null;
  save();
  startTown();
}
function makeRoom(ownerIndex = null) {
  const owner = people[ownerIndex],
    visiting = !!owner;
  const decor = visiting
    ? [
        [3, 0, 1, 2][owner.group],
        ownerIndex % 4,
        (owner.group + ownerIndex) % 4,
        [2, 1, 3, 0][owner.group],
        [1, 0, 2, 1][ownerIndex % 4],
      ]
    : state.decor;
  const root = group(scene),
    pieces = [],
    stand = group(root),
    avatar = makeActor(state.actor);
  const gold = '#f2a530',
    beech = '#d29157',
    oak = '#9b5b35',
    cream = '#fff0cf',
    linen = '#fff9df',
    green = '#519367';
  const series = ['#d06659', '#769ab7', '#5b9675', '#f8d284', '#ad6656', cream];
  const W = 4.49,
    D = 3.48;
  let selected = 0,
    starLight = null;
  const planks = ['#e8b87c', '#e1ae76', '#efbf88', '#e9b779', '#f2c286'];
  box(stand, oak, 0, -0.309, 0, 9.314, 0.557, 7.33);
  box(stand, beech, 0, -0.126, 0, 9.426, 0.19, 7.418);
  for (let i = 0; i < 14; i++) {
    const x0 = [-1.614, 0.538, 1.973, -0.786][i % 4],
      z = -3.315 + i * 0.51;
    box(stand, planks[i % 5], (x0 - W) * 0.5, -0.043, z, W + x0 - 0.01, 0.091, 0.502);
    box(stand, planks[(i + 2) % 5], (x0 + W) * 0.5, -0.043, z, W - x0 - 0.01, 0.091, 0.502);
  }
  for (const s of [-1, 1]) {
    box(stand, beech, s * 4.548, 1.993, -3.602, 0.172, 4.093, 0.288);
    box(stand, beech, -4.551, 1.995, s * 3.527, 0.269, 4.101, 0.19);
  }
  box(stand, oak, -4.544, 4.068, 0, 0.306, 0.15, 7.382);
  box(stand, oak, 0, 4.068, -3.558, 9.365, 0.15, 0.361);
  for (const h of [0.137, 1.123]) {
    box(stand, beech, 0, h, -3.384, 9, 0.129, 0.146);
    box(stand, beech, -4.38, h, 0, 0.14, 0.129, 7.18);
  }
  for (let i = 0; i < 22; i++)
    box(stand, i % 2 ? '#e5a972' : '#efb376', i * 0.407 - 4.277, 0.587, -3.444, 0.401, 0.946, 0.108);
  for (let i = 0; i < 18; i++)
    box(stand, i % 2 ? '#e5a972' : '#efb376', -4.43, 0.587, i * 0.391 - 3.325, 0.125, 0.946, 0.382);
  // 窗外的天空、云层、窗台和束起的窗帘
  const win = group(stand, -2.412, 2.536, -3.278);
  box(win, oak, 0, 0, 0, 2.518, 2.218, 0.195);
  // 窗外景物单独保留材质，让昼夜切换时窗框和屋内灯光仍然温暖。
  const glass = unlit('#93d8e1'),
    hill = unlit('#85bf73'),
    cloud = unlit('#effff6');
  box(win, glass, 0, 0, 0.11, 2.353, 2.062, 0.079);
  const clouds = group(win),
    stars = group(win),
    silver = unlit('#fff6ce');
  disc(stars, silver, 0.52, 0.48, 0.17, 0.197, 0.016, 20);
  for (const [x, y] of [
    [-0.82, 0.48],
    [-0.51, 0.71],
    [-0.36, 0.32],
    [0.17, 0.79],
    [0.82, 0.25],
    [-0.66, -0.27],
    [0.32, -0.24],
  ]) {
    disc(stars, silver, x, y, 0.168, 0.034, 0.012, 4);
  }
  for (let i = -2; i <= 2; i++) {
    ball(win, hill, i * 0.491, -0.838, 0.155, 0.466, 0.276 + 0.077 * (i % 3), 0.041, 1);
    if (i <= 0) ball(clouds, cloud, i * 0.29, 0.502 + i * 0.049, 0.165, 0.291, 0.147, 0.029, 1);
  }
  function sky() {
    // 分针停在十二点，时针跟顶部的整点读数同步。
    hourHand.rotation.z = -TAU * ((wholeHour(state.minutes) % 12) / 12);
    tint(glass.color, '#93d8e1', '#384579', '#ffa672');
    tint(hill.color, '#85bf73', '#253867', '#807351');
    tint(cloud.color, '#effff6', '#9aa4d7', '#ffde99');
    stars.visible = daylight.night > 0.68;
    clouds.visible = !stars.visible;
  }
  for (let i = -1; i <= 1; i++) {
    box(win, linen, i * 1.146, 0, 0.226, 0.083, 2.126, 0.094);
    box(win, linen, 0, i, 0.224, 2.373, 0.092, 0.091);
  }
  box(win, cream, 0, -1.133, 0.228, 2.919, 0.142, 0.617);
  rod(win, oak, [-1.678, 1.167, 0.314], [1.678, 1.167, 0.314], 0.043);
  for (let s of [-1, 1]) {
    ball(win, gold, 1.709 * s, 1.161, 0.308, 0.092);
    for (let j = 0; j < 3; j++) {
      loft(
        win,
        visiting ? roofPairs[ownerIndex][j % 2] : j % 2 ? '#76ac91' : '#88c2a0',
        [
          [-1.008, 0.12, 0.065, s * (0.961 + 0.171 * j), 0.375],
          [-0.291, 0.096, 0.061, s * (1.183 + 0.122 * j), 0.422],
          [1.173, 0.199, 0.121, s * (0.791 + 0.283 * j), 0.362],
        ],
        6
      );
    }
    box(win, gold, s * 1.277, -0.257, 0.457, 0.446, 0.099, 0.131);
  }
  function books(g, x, y, z, n) {
    for (let i = 0; i < n; i++) {
      const h = 0.367 + ((i * 7) % 5) * 0.045;
      box(g, series[i % series.length], x + i * 0.144, y + h * 0.5, z, 0.136, h, 0.347);
      box(g, cream, x + i * 0.144, y + 0.09, z + 0.178, 0.102, 0.032, 0.014);
    }
  }
  function shelf(g, x, z, rows = 3) {
    const h = 0.671 * rows + 0.234,
      unit = group(g, x, 0, z);
    box(unit, oak, 0, h * 0.5, -0.229, 1.41, h, 0.107);
    for (let s of [-1, 1]) box(unit, beech, s * 0.682, h * 0.5, 0, 0.132, h, 0.667);
    for (let j = 0; j <= rows; j++) {
      box(unit, beech, 0, 0.161 + j * 0.671, 0, 1.483, 0.103, 0.653);
      if (j < rows) books(unit, -0.518, 0.223 + j * 0.671, 0.089, j % 2 ? 7 : 5);
    }
    box(unit, oak, 0, h + 0.006, 0, 1.546, 0.097, 0.722);
    return h + 0.061;
  }
  function pot(g, x, y, z, s = 1, tall = false) {
    const o = group(g, x, y, z);
    o.scale.setScalar(s);
    tube(o, '#c7714c', 0, 0.251, 0, 0.331, 0.234, 0.504, 9);
    tube(o, cream, 0, 0.462, 0, 0.371, 0.355, 0.132, 9);
    tube(o, '#71402f', 0, 0.534, 0, 0.315, 0.323, 0.037, 9);
    for (let j = 0; j < 9; j++) {
      const leaf = group(o);
      leaf.rotation.y = (TAU * j) / 9;
      const h = (tall ? 0.925 : 0.353) + 0.229 * (j % 3);
      rod(leaf, green, [0, 0.517, 0], [0.186, h + 0.44, 0], 0.026, 0.017, 5);
      ball(
        leaf,
        j % 3 === 0 ? '#8cba58' : j % 3 === 1 ? '#4e9a64' : '#6bae68',
        0.274,
        h + 0.487,
        0,
        0.149,
        0.374,
        0.223,
        0,
        -0.84
      );
    }
  }
  const shelfH = shelf(stand, 3.371, -2.803, 4);
  pot(stand, 3.537, shelfH, -2.875, 0.65);
  // 墙上的画和时钟
  const deco = group(stand, -4.299, 2.468, -0.528);
  deco.rotation.y = PI / 2;
  box(deco, oak, 0, 0, 0, 2.041, 1.514, 0.125);
  box(deco, linen, 0, 0, 0.068, 1.914, 1.369, 0.043);
  if (!owner && state.trips.framed) {
    picturePlane(deco, 0, 0, 0.13, 1.786, 1.178, state.trips.framed);
  } else {
    box(deco, '#a6d9d5', 0, 0, 0.098, 1.654, 1.184, 0.047);
    disc(deco, gold, -0.422, 0.281, 0.135, 0.157, 0.036);
    for (let i = 0; i < 3; i++)
      tube(
        deco,
        ['#8dc56a', '#589d7c', '#a3c965'][i],
        i * 0.485 - 0.459,
        -0.316,
        0.175 + i * 0.029,
        0,
        0.382,
        0.515 + 0.177 * (i % 2),
        4
      ).scale.z *= 0.044;
  }
  const wallClock = group(root),
    mantel = group(root);
  disc(wallClock, oak, 1.385, 2.819, -3.385, 0.584, 0.197, 20);
  disc(wallClock, cream, 1.385, 2.819, -3.265, 0.481, 0.092, 20);
  for (let i = 0; i < 12; i++)
    disc(
      wallClock,
      beech,
      1.385 + 0.413 * Math.sin((i * PI) / 6),
      2.819 + 0.413 * Math.cos((i * PI) / 6),
      -3.202,
      0.02,
      0.034,
      6
    );
  const hourHand = group(wallClock, 1.385, 2.819, -3.194);
  const minuteHand = group(wallClock, 1.385, 2.819, -3.172);
  box(hourHand, oak, 0, 0.121, 0, 0.056, 0.268, 0.019);
  box(minuteHand, oak, 0, 0.165, 0, 0.036, 0.352, 0.017);
  disc(wallClock, gold, 1.385, 2.819, -3.162, 0.053, 0.044, 8);
  box(mantel, oak, -0.038, 2.232, -3.268, 1.24, 0.107, 0.364);
  books(mantel, -0.481, 2.293, -3.197, 4);
  pot(mantel, 0.272, 2.29, -3.252, 0.454);
  fuse(mantel);
  // 左侧单人床
  const bed = group(stand, -3.318, 0, 1.437);
  box(bed, beech, 0, 0.34, 0, 1.831, 0.482, 3.377);
  box(bed, linen, 0, 0.65, 0, 1.819, 0.272, 3.331);
  box(bed, oak, 0, 0.754, -1.647, 1.944, 1.157, 0.124);
  box(bed, visiting ? roofPairs[ownerIndex][0] : '#e78758', 0, 0.783, 0.429, 1.89, 0.222, 2.401);
  for (let j = -2; j <= 2; j++)
    box(
      bed,
      visiting ? roofPairs[ownerIndex][1] : '#f9b661',
      0,
      0.809,
      0.343 + j * 0.426,
      1.914,
      0.196,
      0.064
    );
  box(bed, cream, 0, 0.892, -0.566, 1.917, 0.117, 0.293);
  ball(bed, linen, 0, 0.885, -1.116, 0.766, 0.211, 0.421, 1);
  const stool = group(stand, 3.664, 0, 2.426);
  if (!visiting) pot(stool, 0, 0, 0, 1.102, true);
  const treasure = visiting ? keepsake(root, ownerIndex) : null;
  // 床侧的明信片、窗边绿植和织物花纹，随房间一起合并。
  const line = group(stand, -4.291, 2.886, 1.991);
  line.rotation.y = PI / 2;
  const pinPoint = (x) => [x, 0.201 * x * x, 0.021];
  for (let j = -4; j < 4; j++) rod(line, oak, pinPoint(j * 0.315), pinPoint((j + 1) * 0.315), 0.016);
  for (let j = -1; j <= 1; j++) {
    const photo = group(line, j * 0.716, -0.333 + 0.103 * Math.abs(j), 0.035);
    photo.rotation.z = [0.127, -0.088, -0.145][j + 1];
    box(photo, linen, 0, 0, 0, 0.552, 0.689, 0.036);
    box(photo, ['#81c4a1', '#80bbd6', '#ffbe84'][j + 1], 0, 0.032, 0.025, 0.482, 0.483, 0.02);
    if (!j) {
      disc(photo, cream, 0.111, 0.139, 0.044, 0.077, 0.015);
      for (let k of [-1, 1])
        tube(
          photo,
          k < 0 ? green : '#82b564',
          k * 0.087,
          -0.079,
          0.067 + k * 0.011,
          0,
          0.153,
          0.264,
          4
        ).scale.z *= 0.119;
    } else if (j === 1) star(photo, cream, 0, 0.033, 0.049, 0.191);
    else petal(photo, cream, 0, 0.037, 0.059, 0.143);
    box(photo, beech, 0, 0.321, 0.076, 0.067, 0.146, 0.061);
  }
  creeper(stand, 4.041, shelfH, -2.384, 0.864, 9);
  if (!owner && state.trips.bouquet >= 0)
    flowerVase(stand, 2.887, shelfH, -2.791, 0.67, state.trips.bouquet);
  else bouquet(stand, 2.931, shelfH, -2.782, 0.594, '#fcbd6a');
  for (let x of [-0.704, 0.704]) box(bed, '#ffca78', x, 0.902, 0.593, 0.036, 0.017, 2.054);
  for (let k = 0; k < 4; k++)
    for (let j = -1; j <= 1; j++) {
      const flower = petal(bed, cream, j * 0.509, 0.898, -0.291 + k * 0.426, 0.073, 5);
      flower.rotation.x = -PI / 2;
    }
  shadow(stand, -3.32, 1.577, 2.74, 4.307);
  shadow(stand, 3.377, -2.748, 2.398, 1.515);
  shadow(stand, 0.579, -2.255, 4.227, 2.297);
  shadow(stand, 3.661, 2.426, 1.217, 1.059);
  // 私宅共用木构房间。门楣纹章、窗帘、床品、桌面和摆设按屋主变化。
  if (visiting) {
    emblem(stand, ownerIndex, -0.472, 3.141, -3.091, 1.037);
    boardFace(
      stand,
      0.143,
      2.025,
      -3.01,
      1.382,
      0.388,
      [[addresses[ownerIndex].title, 0.5, 0.59]],
      owner.colors[0]
    );
    if (ownerIndex % 4 === 2)
      for (let j = 0; j < 3; j++)
        star(stand, owner.colors[1], 2.578 + j * 0.526, 3.589 + 0.172 * (j % 2), -3.073, 0.125);
  }
  fuse(stand);
  avatar.root.position.set(-1.218, 0.068, 1.579);
  avatar.root.rotation.y = 0.449;
  avatar.root.scale.setScalar(0.898);
  root.add(avatar.root);
  const host = visiting ? makeActor(owner) : null;
  const present = () =>
    visiting && (companion()?.i === ownerIndex || play.residents[ownerIndex].visit.inside === 'home');
  if (host) {
    root.add(host.root);
    host.root.visible = present();
    host.root.scale.setScalar(0.904);
    host.root.position.set(1.836, 0.069, 0.824);
    host.root.rotation.y = -0.627;
    avatar.root.rotation.y = 1.149;
  }
  const mats = [
    ['#49896b', '#7cb68a', '#a6d299'],
    ['#bf5e34', '#ef8750', '#ffa86c'],
    ['#3c6f9c', '#78a9c6', '#94cbd7'],
    ['#b66070', '#e48593', '#ffa6ab'],
  ];
  function buildPart(i) {
    discard(pieces[i]);
    const g = (pieces[i] = group(root)),
      v = decor[i];
    if (i === 0) {
      const [shade, base, high] = mats[v],
        sofa = group(g, 0.569, 0, -2.286);
      for (let s of [-1, 1]) {
        for (let q of [-1, 1]) tube(sofa, oak, s * 1.334, 0.196, q * 0.48, 0.088, 0.071, 0.39);
        box(sofa, base, s * 1.506, 0.792, 0, 0.341, 0.749, 1.377);
        box(sofa, high, s * 1.504, 1.128, 0, 0.343, 0.134, 1.385);
        box(sofa, high, s * 0.659, 0.743, 0.104, 1.291, 0.261, 1.134);
        box(sofa, base, s * 0.65, 1.204, -0.41, 1.278, 1.004, 0.403).rotation.x = -0.159;
        const pillow = box(
          sofa,
          s === 1 ? cream : '#fdbb5e',
          s * 1.023,
          1.139,
          0.041,
          0.553,
          0.57,
          0.235,
          -s * 0.185
        );
        pillow.rotation.x = -0.335;
        const embroidery = group(sofa, pillow.position.x, pillow.position.y, pillow.position.z);
        embroidery.rotation.copy(pillow.rotation);
        if (s < 0) petal(embroidery, linen, 0, 0, 0.124, 0.117, 6, shade);
        else star(embroidery, base, 0, 0, 0.124, 0.153);
        ball(sofa, shade, s * 0.656, 1.383, -0.17, 0.043);
      }
      box(sofa, shade, 0, 0.426, 0, 3.228, 0.362, 1.324);
      box(sofa, shade, 0, 1.082, -0.598, 3.28, 1.249, 0.331);
    } else if (i === 1) {
      const rug = group(g, 0.471, 0.025, 0.567);
      if (v === 0 || v === 2) {
        [v === 0 ? '#e7aa6d' : '#589672', cream, v === 0 ? '#efce92' : '#90c17e'].forEach((c, k) => {
          const mat = tube(rug, c, 0, 0.008 * k, 0, 2.317 - k * 0.142, 2.317 - k * 0.142, 0.025, 32);
          mat.scale.z *= 0.847;
        });
        for (let j = 0; j < 15; j++) {
          const a = (j / 15) * TAU;
          if (v === 2)
            petal(rug, linen, 1.741 * Math.sin(a), 0.052, 1.465 * Math.cos(a), 0.151).rotation.x = -PI / 2;
          else
            box(rug, cream, 1.876 * Math.sin(a), 0.03, 1.593 * Math.cos(a), 0.18, 0.01, 0.078).rotation.y =
              a;
        }
      } else {
        const colors = v === 1 ? ['#4687ad', '#88c6d5'] : ['#bd7255', '#e89567'];
        box(rug, colors[0], 0, 0, 0, 4.258, 0.038, 3.539);
        for (let j = -4; j <= 4; j++)
          box(rug, j % 3 ? colors[1] : cream, 0, 0.023, j * 0.375, 4.223, 0.018, 0.169);
        for (let j = -10; j <= 10; j++)
          for (const s of [-1, 1]) box(rug, linen, 2.205 * s, 0.006, j * 0.159, 0.186, 0.025, 0.063);
      }
    } else if (i === 2) {
      const o = group(g, -2.969, 0, -2.202);
      if (v === 0) pot(o, 0, 0, 0, 1.232, true);
      if (v === 1) {
        const h = shelf(o, 0, 0, 2);
        pot(o, 0.368, h, 0, 0.46);
      }
      if (v === 2) {
        tube(o, oak, 0, 0.089, 0, 0.366, 0.483, 0.176, 12);
        tube(o, beech, 0, 1.232, 0, 0.054, 0.079, 2.4);
        tube(o, '#ffbf57', 0, 2.167, 0, 0.401, 0.631, 0.724, 12);
        tube(o, cream, 0, 1.844, 0, 0.621, 0.656, 0.086, 12);
        ball(o, '#ffefa3', 0, 1.904, 0, 0.21);
      }
      if (v === 3) {
        tube(o, '#e87753', 0, 0.314, 0, 0.441, 0.296, 0.628, 9);
        tube(o, cream, 0, 0.614, 0, 0.467, 0.46, 0.105, 9);
        for (let j = -1; j <= 1; j++) {
          const h = 1.94 - Math.abs(j) * 0.37;
          rod(o, green, [0, 0.614, 0], [j * 0.435, h, 0], 0.039);
          petal(o, '#ffb62e', j * 0.435, h, 0, 0.394, 11, oak).rotation.x = -0.22;
        }
      }
    } else if (i === 3) {
      const c = ['#ffebc1', '#b4d9bb', '#fbc7ba', '#bbd5e7'][v];
      box(g, c, 0, 2, -3.562, 9.193, 4, 0.219);
      box(g, c, -4.558, 2, 0, 0.21, 4, 7.187);
    } else {
      const o = group(g, 0.533, 0.074, 0.325);
      if (v === 0) {
        for (let j = 0; j < 3; j++)
          tube(
            o,
            oak,
            0.469 * Math.sin((TAU * j) / 3),
            0.328,
            0.469 * Math.cos((TAU * j) / 3),
            0.062,
            0.075,
            0.623
          );
        tube(o, beech, 0, 0.697, 0, 0.872, 0.822, 0.125, 16);
        pot(o, -0.21, 0.769, 0, 0.511);
      }
      if (v === 1) {
        for (let j = 0; j < 5; j++) {
          const b = group(o, 0, j * 0.142, 0);
          b.rotation.y = j * 0.277;
          box(b, series[j], 0, 0.067, 0, 0.645, 0.129, 0.842);
          box(b, cream, 0, 0.066, 0.029, 0.608, 0.086, 0.826);
        }
      }
      if (v === 2) {
        for (let s of [-1, 1])
          for (let k of [-1, 1]) box(o, oak, 0.779 * s, 0.337, k * 0.349, 0.111, 0.689, 0.111);
        box(o, oak, 0, 0.667, 0, 1.848, 0.104, 1.137);
        box(o, '#f6c18b', 0, 0.726, 0, 0.44, 0.022, 1.145);
        bouquet(o, 0, 0.743, -0.292, 0.429);
        for (let s of [-1, 1]) {
          tube(o, linen, s * 0.443, 0.869, 0, 0.123, 0.086, 0.282);
          tube(o, oak, s * 0.443, 1.013, 0, 0.107, 0.101, 0.013);
          ring(o, cream, s * 0.562, 0.883, 0, 0.084, 0.022);
        }
      }
    }
    fuse(g);
  }
  for (let j = 0; j < 5; j++) buildPart(j);
  function reward() {
    if (visiting || starLight || !allDone()) return;
    starLight = group(root, -0.94, 2.979, -2.432);
    star(starLight, '#ffb829', 0, 0, 0, 0.286);
    star(starLight, '#fff4a5', 0, 0, 0.071, 0.201);
    rod(root, oak, [-0.94, 3.869, -2.432], [-0.94, 3.182, -2.432], 0.012);
    starLight.add(new T.PointLight(0xffca42, 1.734, 3.05));
  }
  reward();
  function panel() {
    if (visiting) {
      placeControls([
        present()
          ? ['host', 'chat', '和' + owner.name + '聊聊']
          : ['meet:' + ownerIndex, 'pin', '去找' + owner.name],
        ['story', 'house', present() ? '听故事' : '看留言'],
      ]);
      return;
    }
    const a = furniture[selected];
    el('room-tools').innerHTML =
      `<div class="roompanel"><div class="parts">${furniture.map((f, i) => '<button data-act="furnish:' + i + '" class="' + (i === selected ? 'selected' : '') + '">' + f[0] + '</button>').join('')}</div>
   <div class="variant"><button data-act="variant:-1" aria-label="上一款">${icon('left', 19)}</button><span>${a[state.decor[selected] + 1]}</span><button data-act="variant:1" aria-label="下一款">${icon('right', 19)}</button></div></div>
   <button class="exitBtn" data-act="leave">${icon('house', 19)} 出门</button>`;
  }
  function select(i) {
    if (visiting) return;
    selected = i;
    if (learn(state.life.guide, 'decorSelect')) save();
    panel();
    refreshGuide();
  }
  function change(dir) {
    if (visiting) return;
    const n = furniture[selected].length - 1;
    state.decor[selected] = (state.decor[selected] + dir + n) % n;
    state.decorated = true;
    const taught = guiding(state.life.guide, 'decor');
    learn(state.life.guide, 'decor');
    const justEarned = !starLight && allDone();
    buildPart(selected);
    reward();
    panel();
    save();
    chime(440, 659);
    refreshGuide();
    if (justEarned) toast('入住心愿全部达成，星灯点亮了！');
    else if (taught) toast('布置好啦！出门后也会保留。');
  }
  function resize() {
    ortho(Math.max(11.855, (12.4 * innerHeight) / innerWidth), 0.5, 0.444);
    camera.position.set(7.85, 12.394, 17.3);
    camera.lookAt(0, 1.403, 0);
    camera.updateMatrixWorld();
  }
  function click(x, y) {
    groundRay.setFromCamera(new T.Vector2((x / innerWidth) * 2 - 1, 1 - (y / innerHeight) * 2), camera);
    if (host) {
      if (host.root.visible && groundRay.intersectObject(host.root, true).length) chat();
      else if (groundRay.intersectObject(treasure, true).length) story();
      return;
    }
    const hit = groundRay.intersectObjects(pieces, true)[0];
    if (!hit) return;
    let o = hit.object;
    while (o && o.parent !== root) o = o.parent;
    const i = pieces.indexOf(o);
    if (i !== -1) select(i);
  }
  function chat() {
    if (present()) talk({ info: owner });
    else if (host) gameAction('meet', String(ownerIndex));
  }
  function story() {
    if (!host) return;
    if (!present()) {
      const v = play.residents[ownerIndex].visit;
      dialog(
        owner.name + '的留言',
        '<p>' +
          addresses[ownerIndex].greeting +
          '</p><p class="note">现在 · ' +
          v.status +
          '</p>' +
          choice('meet:' + ownerIndex, '去找' + owner.name),
        '',
        'book'
      );
      return;
    }
    say(
      owner,
      addresses[ownerIndex].greeting,
      answer('host', '再聊聊', icon('chat')) + answer('close', '我再看看～'),
      '朋友'
    );
  }
  function update(t) {
    if (host && host.root.visible !== present()) {
      host.root.visible = present();
      panel();
    }
    host?.animate(t, 0, Math.sin(t * 1.263) > 0.782 ? 0.803 : 0);
    avatar.animate(t, 0, Math.sin(t * 1.376) > 0.865 ? 0.905 : 0);
    if (starLight) starLight.rotation.y = 0.524 * Math.sin(t * 2.125);
  }
  panel();
  if (host && !present()) toast(owner.name + '出门了，留了一张小纸条。');
  return {
    root,
    wallClock,
    mantel,
    actor: avatar,
    update,
    resize,
    click,
    select,
    change,
    sky,
    host,
    chat,
    story,
    ownerIndex,
  };
}

// 屋主珍藏。单独合批方便射线选中，点物件与「听故事」调用相同对白。
function keepsake(parent, i) {
  const unit = group(parent, 3.561, 0, 1.815);
  unit.rotation.y = 0.163;
  const [dark, base, light, pale] = people[i].colors,
    oak = '#a55c35',
    gold = '#f6b22c',
    cream = '#fff2c7',
    red = '#ec654d';
  const table = () => {
    for (const side of [-1, 1])
      for (const row of [-1, 1]) box(unit, oak, side * 0.602, 0.399, row * 0.369, 0.127, 0.824, 0.129);
    box(unit, oak, 0, 0.726, 0, 1.474, 0.134, 0.989);
    box(unit, '#efb575', 0, 0.824, 0, 1.55, 0.098, 1.032);
    box(unit, base, 0, 0.875, 0, 0.832, 0.024, 1.05);
    return group(unit, 0, 0.893, 0);
  };
  if (i === 0) {
    const g = table();
    box(g, cream, 0, 0.499, 0, 0.732, 1, 0.636);
    tube(g, base, 0, 1.304, 0, 0.044, 0.702, 0.641, 4).rotation.y = PI / 4;
    ball(g, gold, 0, 1.668, 0, 0.081);
    emblem(g, 0, 0, 0.682, 0.347, 0.561);
    box(g, oak, 0, 0.177, 0.33, 0.206, 0.329, 0.042);
  }
  if (i === 1) brassScope(unit, 0, 0, 0).telescope.scale.setScalar(0.953);
  if (i === 2) {
    const g = table();
    riverBoat(g, 0, 0.062, 0, 0.332, -0.02);
    tube(g, oak, -0.065, 0.676, 0, 0.033, 0.041, 1.325);
    for (const d of [-1, 1])
      tube(g, d > 0 ? cream : red, d * 0.227, 0.701, 0, 0.035, 0.294, 0.782, 4).scale.z = 0.086;
    box(g, base, 0.073, 1.271, 0, 0.269, 0.154, 0.049);
  }
  if (i === 3) {
    const g = table();
    box(g, base, 0, 0.407, 0, 0.843, 0.682, 0.689);
    box(g, gold, 0, 0.824, 0, 0.948, 0.165, 0.748);
    for (const d of [-1, 1]) {
      disc(g, cream, d * 0.174, 0.498, 0.353, 0.126, 0.043);
      disc(g, dark, d * 0.174, 0.498, 0.399, 0.061, 0.045);
      rod(g, oak, [0, 0.907, 0], [d * 0.344, 1.247, 0], 0.024);
      ball(g, red, d * 0.344, 1.247, 0, 0.113);
    }
    box(g, dark, 0, 0.231, 0.349, 0.332, 0.073, 0.072);
  }
  if (i === 4) {
    makePostbox(unit, 0, 0).scale.setScalar(1.283);
    for (let j = 0; j < 3; j++)
      box(unit, cream, 0.052 * j, 1.441 + j * 0.034, 0.4, 0.405, 0.192, 0.035, j * 0.241).rotation.x = -0.71;
  }
  if (i === 5) {
    const g = table();
    bouquet(g, 0, 0, 0, 1.187, '#7fb0b1', 0);
    for (let j = -1; j <= 1; j++) flower(g, j * 0.267, 0.482, -0.077, '#fffdf1', 3.51 - Math.abs(j) * 0.926);
  }
  if (i === 6) {
    tube(unit, dark, 0, 0.09, 0, 0.257, 0.524, 0.164);
    tube(unit, oak, 0, 0.711, 0, 0.044, 0.065, 1.34);
    const stand = group(unit, 0, 1.417, 0);
    stand.rotation.x = -0.391;
    box(stand, oak, 0, 0, 0, 1.337, 0.887, 0.153);
    for (const d of [-1, 1]) {
      box(stand, cream, d * 0.309, 0, 0.101, 0.583, 0.76, 0.045);
      for (let j = -2; j <= 2; j++) box(stand, dark, d * 0.304, 0.061 * j, 0.132, 0.53, 0.015, 0.012);
      for (let j = -1; j <= 1; j++)
        disc(stand, dark, d * 0.31 + j * 0.171, d * j * 0.059, 0.153, 0.037, 0.022);
    }
  }
  if (i === 7) {
    for (let j = 0; j < 2; j++) {
      const g = group(unit, 0, 0.395 + j * 0.81, 0);
      g.rotation.y = -0.382 * j;
      box(g, j ? light : oak, 0, 0, 0, 1.309, 0.746, 0.75);
      for (const d of [-1, 1]) box(g, cream, d * 0.437, 0, 0, 0.121, 0.771, 0.775);
      box(g, gold, 0, 0.389, 0, 0.381, 0.193, 0.124);
      star(g, cream, 0, -0.048, 0.384, 0.209);
    }
  }
  if (i === 8) {
    const g = table();
    box(g, base, 0, 0.346, 0, 1.291, 0.367, 0.562);
    box(g, light, -0.387, 0.775, 0, 0.555, 0.567, 0.56);
    box(g, dark, -0.387, 1.085, 0, 0.712, 0.082, 0.671);
    box(g, cream, -0.387, 0.79, 0.28, 0.357, 0.347, 0.059);
    tube(g, dark, 0.413, 0.697, 0, 0.146, 0.086, 0.337);
    for (let j = -1; j <= 1; j++) {
      disc(g, dark, j * 0.424, 0.18, 0.306, 0.17, 0.093);
      disc(g, gold, j * 0.424, 0.18, 0.358, 0.072, 0.02);
    }
  }
  if (i === 9) {
    const g = table();
    for (let j = 0; j < 2; j++) {
      tube(g, cream, 0, 0.073 + 0.441 * j, 0, 0.616 - 0.126 * j, 0.603 - 0.126 * j, 0.098, 12);
      for (let d of [-1, 1])
        bakeryLoaf(g, d * (0.292 - 0.093 * j), 0.127 + j * 0.441, 0, 0.669 - j * 0.123, j, 0.219 * d);
    }
    tube(g, gold, 0, 0.561, 0, 0.03, 0.035, 1.03);
    ring(g, gold, 0, 1.11, 0, 0.12, 0.025);
  }
  if (i === 10) {
    box(unit, dark, 0, 0.876, 0, 1.272, 1.751, 0.826);
    for (let k = 0; k < 4; k++) {
      const y = 0.264 + k * 0.404;
      box(unit, k % 2 ? base : light, 0, y, 0.436, 1.197, 0.378, 0.095);
      box(unit, cream, 0, y, 0.488, 0.362, 0.121, 0.05);
      box(unit, oak, 0, y, 0.52, 0.267, 0.033, 0.04);
    }
    bouquet(unit, 0, 1.754, 0, 0.627);
  }
  if (i === 11) {
    const g = table();
    ball(g, pale, 0, 0.441, -0.084, 0.394, 0.361, 0.372, 1);
    tube(g, base, 0, 0.805, -0.084, 0.127, 0.318, 0.115);
    ball(g, gold, 0, 0.929, -0.084, 0.087);
    ring(g, base, 0.387, 0.479, -0.102, 0.229, 0.051);
    rod(g, base, [-0.274, 0.317, 0], [-0.612, 0.704, 0], 0.145, 0.085);
    for (const d of [-1, 1]) tube(g, cream, d * 0.43, 0.125, 0.308, 0.174, 0.107, 0.25);
  }
  if (i === 12) {
    const g = table();
    box(g, red, 0, 0.206, 0, 1.137, 0.419, 0.718);
    box(g, dark, 0, 0.398, 0, 1.17, 0.076, 0.77);
    for (let d of [-1, 1]) {
      box(g, gold, d * 0.403, 0.357, 0.391, 0.095, 0.148, 0.061);
      box(g, oak, d * 0.3, 0.684, 0, 0.098, 0.787, 0.102, -d * 0.227);
    }
    box(g, '#6d8590', -0.376, 1.078, 0, 0.548, 0.19, 0.246, 0.227);
    tube(g, gold, 0.39, 1.093, 0, 0.153, 0.077, 0.354).rotation.z = -0.23;
  }
  if (i === 13) {
    for (const d of [-1, 1]) rod(unit, oak, [0.661 * d, 0, 0], [0, 2.211, 0], 0.051);
    box(unit, oak, 0, 1.352, 0.116, 1.362, 0.887, 0.097);
    const easel = group(unit, 0, 0.584, -0.553);
    easel.scale.setScalar(0.4);
    seasonalDisplay(easel, 2, 1);
  }
  if (i === 14) {
    const deck = group(unit, 0, 1.137, 0);
    deck.rotation.z = -0.22;
    box(deck, red, 0, 0, 0, 0.642, 1.714, 0.177);
    star(deck, gold, 0, 0, 0.127, 0.27);
    for (const d of [-1, 1]) {
      disc(deck, red, 0, d * 0.867, 0, 0.321, 0.177);
      for (const j of [-1, 1]) disc(deck, dark, 0.361 * j, d * 0.584, 0, 0.146, 0.221);
    }
  }
  if (i === 15) {
    const g = group(unit, -0.259, 0.537, 0);
    g.rotation.z = -0.303;
    box(g, oak, 0, 0.98, 0, 0.199, 1.628, 0.172);
    for (const d of [-1, 1]) ball(g, base, 0, 0.209 + d * 0.255, 0, 0.468 - d * 0.075, 0.466, 0.152, 1);
    disc(g, dark, 0, 0.283, 0.144, 0.165, 0.046);
    box(g, red, 0, 1.736, 0, 0.361, 0.426, 0.177);
    for (let j = -1; j <= 1; j++) box(g, cream, j * 0.057, 0.674, 0.181, 0.012, 1.929, 0.014);
  }
  return fuse(unit);
}
