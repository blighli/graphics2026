// 首页。预览场景没有游戏逻辑和存档计时，进入游戏时移出渲染树。
let welcome;
function showTitle() {
  if (inGame() && !save(true)) return;
  if (!el('overlay').hidden) closeDialog();
  if (inGame()) {
    endVisit();
    play.stop();
    if (home) {
      home.hover?.(0, 0, false);
      discard(home.root);
      home = null;
    }
    scene.remove(play.root);
  } else if (mode === 'creator') {
    discard(preview?.root);
    preview = null;
    scene.remove(platform.g);
  }
  mode = 'title';
  document.body.className = 'title';
  el('toast').classList.remove('show');
  el('hud').hidden = true;
  el('titleScreen').hidden = false;
  activeSlot = pendingSlot = null;
  if (!welcome) {
    el('townLogo').innerHTML = titleLogo();
    welcome = welcomeGarden();
  }
  scene.background = null;
  scene.fog = new T.Fog('#c6efe1', 29, 46);
  scene.add(welcome.root);
  normalLight();
  hem.intensity = 2.03;
  sun.intensity = 1.95;
  back.intensity = 1.24;
  sunlight(0, -1.4, 11.5);
  sun.position.set(-9, 17, 10);
  sun.shadow.normalBias = 0.014;
  systemUI();
  resize();
}
function beginGame(slot, loading) {
  closeDialog();
  slotChoices = [];
  saveWarning = '';
  el('titleScreen').hidden = true;
  scene.remove(welcome.root);
  if (loading) {
    activeSlot = slot;
    state = slot.data;
    startTown();
  } else {
    pendingSlot = slot;
    state = newTown();
    creator();
  }
}
function titleLogo() {
  // 四个字分别呼应四组人格色。底层奶油色描边将字形连成一张贴纸。
  // [中心横坐标、纵坐标、倾角、表面色、侧面色、笔画宽度、手绘路径]
  const letters = [
    [94, 150, -7, '#9973c7', '#694884', 25, 'M-48 -10Q-7 -13 46 -11 M1 -52Q0 -3 1 42'],
    [
      222,
      134,
      -3,
      '#42ab70',
      '#23805b',
      22,
      'M-5 -54L1 -44 M-47 -24Q4 -27 49 -26 M-18 0Q-30 24 -44 37 M17 0Q29 22 45 36',
    ],
    [
      352,
      134,
      2,
      '#4eabdb',
      '#2a79a6',
      22,
      'M-37 -15Q-42 7 -54 20 M1 -53Q6 -2 2 39L-16 38 M36 -16Q44 -3 53 16',
    ],
    [
      500,
      149,
      6,
      '#ffad25',
      '#d57326',
      9.6,
      'M-43 -53Q-49 -35 -64 -24M-49 -37H-25M-52 -16H-28M-62 6H-24M-45 -13V43L-26 29 M-10 -46H56M22 -56V-29 M-2 27V-27H47V27 M-2 -13H47M-2 1H47M-2 14H47 M-15 28H61 M9 30L-8 46M35 31L54 46',
    ],
  ];
  const type = (layer) =>
    letters
      .map(([x, y, angle, color, base, width, path]) => {
        const c = layer === 0 ? '#fffdf2' : layer === 1 ? base : color;
        const depth = width < 12 ? 2.1 : 7;
        return `<path d="${path}" transform="translate(${x} ${y + (layer === 2 ? -depth : 0)}) rotate(${angle})" fill="none" stroke="${c}" stroke-width="${width + (layer === 0 ? 21 : 0)}"/>`;
      })
      .join('');
  return `<svg viewBox="0 0 610 304" aria-hidden="true" preserveAspectRatio="xMidYMid meet"><title>十六小镇</title>
   <g stroke-linecap="round" stroke-linejoin="round">
    <g>
     ${type(0)}${type(1)}${type(2)}
    </g>
    <path d="M294 80Q285 49 271 42Q309 26 311 69Q313 22 368 14Q367 70 319 73L314 81" fill="#fffbee" stroke="#fffbee" stroke-width="13"/>
    <path d="M310 78Q277 78 266 41Q310 33 310 78" fill="#65b749"/>
    <path d="M310 75Q303 17 367 14Q366 67 310 75" fill="#228c64"/>
    <path d="M310 75Q335 46 367 14Q366 67 310 75" fill="#60b957"/>
    <path d="M310 78L283 54M309 85Q314 62 338 41" fill="none" stroke="#387d4c" stroke-width="5"/>
    <g fill="#ffbd38" stroke="#fffceb" stroke-width="5">
      <path d="M80 41Q83 62 103 65Q83 68 80 89Q77 68 57 65Q77 62 80 41Z"/>
      <path d="M516 21Q517 38 532 41Q517 45 516 60Q513 45 498 41Q513 38 516 21Z"/>
    </g>
    <g stroke="#fff9e9" stroke-width="5">
      <path d="M99 228Q304 204 511 228L490 253L506 279Q301 260 106 279L120 254Z" fill="#236850"/>
      <path d="M148 214Q304 202 462 214L457 277Q304 265 152 277Z" fill="#258462"/>
    </g>
    <path d="M164 222Q304 212 446 222M164 267Q304 257 446 267" stroke="#d6edac" stroke-width="2" stroke-dasharray="6 7" fill="none"/>
    <text x="308" y="253" text-anchor="middle" font-family="Trebuchet MS,Verdana,sans-serif" font-size="31" font-weight="900" letter-spacing="6" fill="#fffbe8">MBTI TOWN</text>
    <circle cx="175" cy="244" r="5.3" fill="#ffcf58"/><circle cx="436" cy="244" r="5.3" fill="#ffcf58"/>
   </g>
  </svg>`;
}

// 有弧度的草坡边缘和小路沿 Z 方向各取两列采样点。
function welcomeGarden() {
  const root = group(),
    land = group(root),
    random = rng(1812);
  const color = ['#fff9e8', '#ff7463', '#ffc62d', '#ffabb1', '#fff3b8'];
  const pathX = (z) => 0.48 + Math.sin(z * 0.59) * 0.61 - z * 0.18;
  const pathRadius = (z) => 1.66 + 0.37 * Math.cos(z * 0.72) + z * 0.084;
  function strip(rows, material) {
    const pts = [],
      idx = [];
    rows.forEach(([x, y, z, right], i) => {
      const k = 2 * i;
      pts.push(x, y, z, right, y, z);
      if (i) idx.push(k - 2, k, k + 1, k - 2, k + 1, k - 1);
    });
    const geo = new T.BufferGeometry();
    geo.setAttribute('position', new T.Float32BufferAttribute(pts, 3));
    geo.setIndex(idx);
    solid(land, geo, material, 0, 0, 0);
  }
  const bank = (z) => -6.85 - 1.187 * z - 0.085 * z * z - 0.446 * Math.cos(0.81 * z);
  const meadow = Array.from({ length: 67 }, (_, i) => -8 + i * 0.38);
  strip(
    meadow.map((z) => [bank(z) - 0.215, -0.075, z, 25]),
    '#f5d18c'
  );
  strip(
    meadow.map((z) => [bank(z), -0.019, z, 25]),
    '#a9d94e'
  );
  strip(
    meadow
      .filter((z) => z >= -4.1)
      .map((z) => [pathX(z) - pathRadius(z), 0.007, z, pathX(z) + pathRadius(z)]),
    '#f8d791'
  );
  // 细沙中的扁石，和通往小屋的踏步。
  for (let j = 0; j < 109; j++) {
    const z = random() * 10 - 3.17,
      x = pathX(z) + (random() * 1.9 - 0.95) * pathRadius(z);
    const stone = tube(
      land,
      j % 4 ? '#ffe5a9' : '#edbf7d',
      x,
      0.009,
      z,
      0.04 + random() * 0.109,
      0.106,
      0.015,
      7
    );
    stone.scale.x *= 1.51;
    stone.scale.z *= 0.748;
    stone.rotation.y = random() * PI;
  }
  for (let j = 0; j < 5; j++) {
    const tile = tube(
      land,
      j % 2 ? '#fff0be' : '#ffecaa',
      1.11 + 0.086 * (j % 2) - j * 0.14,
      0.028,
      -3.13 + j * 0.549,
      0.395,
      0.44,
      0.077,
      8
    );
    tile.scale.x *= 1.64;
    tile.scale.z *= 0.661;
    tile.rotation.y = j * 0.057;
  }
  const house = cottageModel(land, 1.88, -5.26, ['#218772', '#51b292', '#245b51', '#fff0c2'], 0);
  house.scale.setScalar(0.79);
  house.rotation.y = -0.311;
  // 窗边的攀缘花和信箱
  creeper(house, 2.131, 2.778, 2.397, 0.95, 6);
  creeper(house, -2.17, 2.769, 2.42, 0.862, 7);
  const mail = makePostbox(land, 2.92, -0.648);
  mail.scale.setScalar(1.14);
  bouquet(land, 2.498, 0, -1.063, 0.91, '#f98b49', 1);
  fence(land, -4.87, -1.369, 7, 0.437, 0.866, 0.158);
  fence(land, 3.221, -0.953, 9, 0.439, 0.918, -0.251);
  for (const [x, z, s, c] of [
    [-2.475, -3.891, 0.706, 1],
    [4.871, -1.8, 1.224, 0],
    [6.362, -3.186, 1.34, 1],
  ]) {
    orchardTree(land, x, z, s, c);
  }
  for (const [x, z, s] of [
    [-1.778, -5.237, 0.815],
    [-0.866, -6.184, 0.943],
    [4.33, -5.361, 1.521],
    [5.807, -4.125, 1.096],
    [-3.81, -2.453, 0.511],
    [-3.365, -4.34, 0.584],
  ])
    pine(land, x, z, s);
  for (let i = 0; i < 22; i++) {
    const left = i % 2 === 0;
    const z = -2.9 + random() * 2.258;
    const x = left ? -1.535 - random() * 2.802 : 2.476 + random() * 3.382;
    shrub(land, x, 0, z, 0.32 + random() * 0.415, i % 3 ? '#5da94f' : '#20855b');
  }
  for (let j = 0; j < 210; j++) {
    const x = random() * 20 - 13,
      z = random() * 10 - 3;
    if (x < bank(z) + 0.09 || Math.abs(x - pathX(z)) < pathRadius(z)) continue;
    if (j % 4 === 0) grass(land, x, 0, z, 1 + random());
    else ball(land, j % 2 ? '#c7e35c' : '#95c843', x, -0.016, z, random() * 0.12 + 0.06, 0.03, 0.062);
  }
  // 花丛簇生在草地边缘，给人物正前方留出空隙。
  for (const [cx, cz, n, size] of [
    [-3.171, 0.355, 14, 1.52],
    [3.84, 0.28, 13, 1.71],
    [-2.809, 2.468, 14, 2.276],
    [2.384, 3.274, 14, 2.31],
    [-5.89, 4.322, 19, 2.921],
    [4.68, 4.341, 12, 3.28],
    [-8.609, 4.829, 16, 2.58],
    [-10.284, 4.976, 12, 3.24],
  ]) {
    for (let i = 0; i < n; i++) {
      const x = cx + (random() - 0.5) * 2.211,
        z = cz + (random() - 0.5) * 1.71;
      if (x < bank(z) || Math.abs(x - pathX(z)) < pathRadius(z) * 0.86) continue;
      flower(
        land,
        x,
        0,
        z,
        color[i % color.length],
        (0.64 + random() * 0.59) * size,
        random() * 0.917 - 0.368
      );
      grass(land, x + 0.121, 0, z + 0.092, 0.85 * size);
    }
  }
  for (const [x, z, s] of [
    [-2.183, 1.394, 1.27],
    [-2.49, 1.626, 1.815],
    [2.683, 1.399, 1.56],
    [3.109, 1.721, 1.03],
    [-5.51, 3.924, 2.784],
  ])
    mushroom(land, x, 0, z, s);
  for (let j = 0; j < 28; j++) {
    const z = (j % 2 ? 4.96 : 6.429) + random() * 2.15,
      x = j * 0.794 - 13;
    if (x > -2.76 && x < 1.046) continue;
    shrub(land, x, 0, z, 0.54 + random() * 0.774, j % 3 ? '#4fae5c' : '#6bbe47');
  }
  for (let i = 0; i < 64; i++) {
    const z = 6 + random() * 9,
      x = (i % 2 ? 1 : -1) * (1.83 + random() * 2.325);
    if (Math.abs(x - pathX(z)) < pathRadius(z) + 0.16) continue;
    if (i % 3 === 1) shrub(land, x, 0, z, 0.355 + random() * 0.58);
    else flower(land, x, 0, z, color[i % 5], 2.1 + random() * 1.27);
  }
  fuse(land);
  // 气流中缓慢翻飞的蝴蝶。
  const insects = [
    [-2.205, 2.191, 1.745, 1.2],
    [2.517, 2.757, 1.436, 0.912],
    [-3.869, 1.398, 2.524, 0.984],
  ].map(([x, y, z, s], i) => {
    const base = group(root, x, y, z);
    base.scale.setScalar(s);
    const wings = [-1, 1].map((d) => {
      const wing = group(base);
      ball(wing, i === 2 ? '#ff8769' : '#ffb21b', d * 0.099, 0.065, 0, 0.097, 0.133, 0.037, 1, -d * 0.534);
      ball(wing, i === 2 ? '#f6576a' : '#ff8125', d * 0.062, -0.052, 0, 0.065, 0.081, 0.034, 1, d * 0.251);
      return fuse(wing);
    });
    return (t) => {
      base.position.y = y + Math.cos(t * 1.618 + i) * 0.122;
      base.position.x = x + Math.sin(t * 1.186 + i) * 0.242;
      base.rotation.set(-0.35, 0.481 + 0.29 * Math.sin(t + i), i ? 0.592 : -0.428);
      wings[0].rotation.y = 0.341 + 0.724 * Math.sin(t * 8.5 + i);
      wings[1].rotation.y = -wings[0].rotation.y;
    };
  });
  // 两位迎宾居民只在构建首页时创建，读档不会改变阵容。
  const visitors = [
    [person.INFP, -0.858, 0.596, 1.158, 0.187],
    [person.INTJ, 1.013, 0.137, 1.066, -0.207],
  ].map(([who, x, z, scale, yaw]) => {
    const actor = makeActor(who);
    actor.root.name = who.id;
    actor.root.position.set(x, 0.038, z);
    actor.root.rotation.y = yaw;
    actor.root.scale.setScalar(scale);
    root.add(actor.root);
    return actor;
  });
  function resize() {
    const aspect = innerWidth / innerHeight;
    const compact = aspect <= 1.055;
    const h = compact ? Math.max(10.78, 6.55 / aspect) : Math.max(8.275, 12.37 / aspect);
    ortho(h, compact ? 0.5 : 0.704, compact ? 0.71 : 0.808);
    camera.position.set(0, 6.72, 24);
    camera.lookAt(0, 0, 0);
    camera.updateMatrixWorld();
  }
  function animate(t) {
    visitors.forEach((a, i) => {
      a.animate(t + i * 0.482, 0, i ? 0 : 0.799 * Math.max(0, Math.cos(0.813 * t - 0.926)) ** 2);
      a.head.rotation.x -= 0.092;
      a.head.rotation.y += Math.sin(t * 0.61 + i) * 0.098;
    });
    insects.forEach((f) => f(t));
  }
  return { root, resize, animate };
}
