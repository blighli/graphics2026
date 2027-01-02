// 两个可以从地图导航，或直接在街上走近的地点。
function placeControls(buttons) {
  el('room-tools').innerHTML =
    '<div class="placebar">' +
    buttons
      .map(([cmd, sym, title]) => '<button data-act="' + cmd + '">' + icon(sym, 19) + title + '</button>')
      .join('') +
    '<button data-act="leave">' +
    icon('arrow', 19) +
    '回街上</button></div>';
}
// 码头的低机位镜头。前景、桥墩和望远镜是三维模型，远处的天空跟随小镇时钟。
function makeLookout() {
  const root = group(scene),
    pier = group(root),
    actor = makeActor(state.actor),
    rand = rng(2039);
  const water = unlit('#53b4c6'),
    ridge = unlit('#7fb8b0'),
    ridgeNear = unlit('#62a6a4'),
    pinewood = unlit('#456e6b');
  const ripples = unlit('#a4e6df'),
    gleam = unlit('#fff0b9'),
    skyOrb = unlit('#fff7bf'),
    starlight = unlit('#fff5c9');
  const wood = '#ac6b45',
    edge = '#734530',
    brass = '#fdb447',
    barrel = '#37637f',
    metal = '#244659';
  const horizon = group(root),
    skyDots = group(root),
    clouds = group(root);
  const bgTop = new T.Color(),
    bgEdge = new T.Color(),
    cloudPaint = unlit('#f2f5e3');
  const skyX = () => Math.min(3.67, (camera.right - camera.left) * 0.274);
  const lake = waterSurface(root, water);
  // 远山、松林和云朵
  for (let i = -11; i <= 11; i++) {
    const x = i * 2.494;
    tube(horizon, ridge, x, 0.164, -11.54, 0, 2.73, 1.149 + rand() * 1.732, 6).scale.z *= 0.32;
    ball(horizon, ridgeNear, x - 0.483, -0.228, -9.941, 2.359, 0.743 + rand() * 0.687, 0.69, 1);
    for (let j = 0; j < 7; j++) {
      const xx = x - 1.22 + j * 0.391;
      const height = 0.728 + rand() * 0.966;
      const width = 0.173 + rand() * 0.192;
      const z = -8.814 + rand() * 0.376;
      for (let layer = 0; layer < 3; layer++) {
        const h = height * (0.77 - 0.085 * layer);
        tube(
          horizon,
          pinewood,
          xx,
          height * layer * 0.241 + h / 2 - 0.245,
          z,
          0,
          width * (1.28 - layer * 0.168),
          h,
          6
        );
      }
    }
  }
  box(horizon, pinewood, 0, -0.226, -8.65, 80, 0.335, 1.217);
  for (let i = 0; i < 8; i++) {
    const o = group(clouds, rand() * 29 - 14, 2.615 + rand() * 1.823, -5.298);
    for (let j = -1; j <= 1; j++)
      ball(o, cloudPaint, j * 0.817, 0.149 * (1 - Math.abs(j)), 0, 0.973, j ? 0.206 : 0.414, 0.263, 1);
  }
  const orb = disc(root, skyOrb, 3.9, 3.524, -6.027, 0.626, 0.071, 36);
  const aura = new T.Sprite(
    new T.SpriteMaterial({
      map: lightMap,
      color: '#fff5c1',
      transparent: true,
      opacity: 0.416,
      depthWrite: false,
      blending: T.AdditiveBlending,
    })
  );
  aura.material.userData.own = true;
  aura.scale.setScalar(3.65);
  root.add(aura);
  for (let i = 0; i < 79; i++) {
    const x = rand() * 23 - 11.5,
      y = 1.79 + rand() * 2.83;
    if (i % 7 === 0) star(skyDots, starlight, x, y, -6.657, rand() * 0.064 + 0.067, 4);
    else ball(skyDots, starlight, x, y, -6.74, 0.018 + rand() * 0.024);
  }
  const reflections = group(root),
    waves = group(root);
  for (let i = 0; i < 112; i++)
    box(
      waves,
      ripples,
      rand() * 34 - 17,
      -0.248,
      -8.41 + rand() * 15.53,
      rand() * 0.742 + 0.181,
      0.012,
      0.061 + rand() * 0.064
    );
  for (let i = 0; i < 28; i++) {
    const z = -8.358 + i * 0.421;
    box(
      reflections,
      gleam,
      (rand() - 0.5) * 1.389,
      -0.229,
      z,
      0.147 + rand() * 0.891,
      0.016,
      0.046 + rand() * 0.069
    );
  }
  // 木栈道、系船绳、两盏玻璃灯
  for (let i = 0; i < 18; i++) {
    box(pier, i % 3 ? '#cd8856' : '#bb784e', 0, 0.026, 2.051 + i * 0.497, 6.991, 0.234, 0.482);
    for (let s of [-1, 1]) tube(pier, edge, s * 2.97, 0.151, 2.07 + i * 0.497, 0.047, 0.047, 0.02, 6);
  }
  const coast = riverDetails(root, pier, metal);
  const lamps = [],
    lanternHalos = [];
  const glass = unlit('#ffda7e');
  for (let s of [-1, 1]) {
    for (let j = 0; j < 3; j++) {
      const x = s * 3.35,
        z = 2.059 + 2.437 * j;
      tube(pier, wood, x, 0.246, z, 0.27, 0.29, 1.997, 9);
      tube(pier, edge, x, 1.124, z, 0.286, 0.286, 0.086, 9);
      tube(pier, '#e69953', x, 1.246, z, 0.273, 0.296, 0.061, 9);
      if (j !== 0) {
        const p = (k) => [x, 0.977 - 0.31 * Math.sin((k * PI) / 8), z - (k * 2.437) / 8];
        for (let i = 0; i < 8; i++) rod(pier, '#efce87', p(i), p(i + 1), 0.046, 0.046, 5);
      }
      if (j === 0) {
        tube(pier, metal, x, 1.352, z, 0.243, 0.239, 0.121, 6);
        tube(pier, glass, x, 1.675, z, 0.227, 0.184, 0.561, 6);
        tube(pier, metal, x, 2.062, z, 0.073, 0.339, 0.238, 6);
        for (let k of [-1, 1]) {
          const d = k * 0.134;
          rod(pier, metal, [x + d, 1.411, z + 0.141], [x + d * 1.26, 1.938, z + 0.161], 0.018);
        }
        ring(pier, brass, x, 2.28, z, 0.088, 0.019, 12);
        const glow = glowSprite(root, '#ffd67f', x, 1.713, z + 0.214, 2, 0.481);
        lanternHalos.push(glow);
        glow.scale.setScalar(1.63);
        glow.position.set(x, 1.713, z + 0.214);
        root.add(glow);
        const l = new T.PointLight('#ffc176', 2.42, 5.293);
        l.position.set(x, 1.86, z + 0.41);
        root.add(l);
        lamps.push(l);
      }
    }
  }
  // 望远镜的仰角会随着观星动作改变。
  const { lens } = brassScope(root, 1.12, 0.164, 3.105);
  actor.root.position.set(-1.019, 0.163, 3.637);
  actor.root.rotation.y = 0.671;
  const key = new T.PointLight('#ffe3bd', 2.336, 6.184);
  key.position.set(-0.722, 2.273, 5.633);
  root.add(actor.root, key);
  const shooting = group(root);
  star(shooting, gleam, 0, 0, 0, 0.151, 5);
  for (let j = 0; j < 8; j++)
    ball(
      shooting,
      gleam,
      -0.139 - j * 0.139,
      0.069 + j * 0.068,
      0,
      0.122 - j * 0.01,
      0.045 - j * 0.004,
      0.027,
      0,
      -0.443
    );
  const flies = [];
  for (let i = 0; i < 18; i++) {
    flies.push(ball(root, starlight, (rand() - 0.5) * 16, 0.54 + rand(), -rand() * 4 + 0.285, 0.042));
  }
  for (const mat of [ridge, ridgeNear, pinewood]) fuse(horizon, mat);
  fuse(waves, ripples);
  fuse(reflections, gleam);
  fuse(clouds, cloudPaint);
  fuse(skyDots, starlight);
  fuse(shooting, gleam);
  fuse(pier);
  fuse(lens);
  let since = 99,
    nightNow = null;
  function resize() {
    ortho(Math.max(9.189, (7.646 * innerHeight) / innerWidth), 0.5, 0.496);
    camera.position.set(0, 7.371, 17.262);
    camera.lookAt(0, 1.684, 0);
    camera.updateMatrixWorld();
    orb.position.x = skyX();
    aura.position.x = orb.position.x;
    reflections.position.x = orb.position.x;
  }
  function sky() {
    const n = daylight.night;
    tint(bgTop, '#62c4e7', '#152453', '#c0788b');
    tint(bgEdge, '#fff2bc', '#6b6ca4', '#ffbd7a');
    document.body.style.setProperty('--sky1', '#' + bgTop.getHexString());
    document.body.style.setProperty('--sky2', '#' + bgEdge.getHexString());
    tint(water.color, '#38b6c1', '#234880', '#b67381');
    coast.sky(n);
    for (const glow of lanternHalos) glow.material.opacity = 0.043 + 0.713 * n;
    tint(glass.color, '#fff2b4', '#ffda7e', '#ffe38f');
    tint(ridge.color, '#9fd8ce', '#39497c', '#d49483');
    tint(ridgeNear.color, '#6dbfae', '#2e3c67', '#965770');
    tint(pinewood.color, '#4f9678', '#1a2c50', '#573f5f');
    tint(ripples.color, '#9cded5', '#476296', '#ffb786');
    tint(gleam.color, '#fff2ad', '#ffefc7', '#ffdd88');
    tint(skyOrb.color, '#fff6b2', '#fff7de', '#ffde85');
    tint(cloudPaint.color, '#e8faef', '#353e72', '#ffc997');
    skyDots.visible = n > 0.419;
    clouds.visible = n < 0.9;
    orb.position.y = 2.934 - daylight.orange * 0.796;
    aura.position.copy(orb.position);
    aura.position.z -= 0.133;
    for (const l of lamps) l.intensity = 0.351 + n * 4.05;
    key.intensity = 0.47 + 3.317 * n;
    const dark = n > 0.724;
    if (nightNow !== dark) {
      nightNow = dark;
      placeControls([
        ['observe', 'star', dark ? '看流星' : '等到夜晚'],
        ['clock', dark ? 'moon' : 'sun', '调整时间'],
      ]);
    }
  }
  function observe() {
    if (!nightNow) {
      // 同行到 21 点结束，结伴时提前两小时入夜，留出一起观测的时间。
      if (companion()) {
        state.minutes = Math.floor(state.minutes / minutesPerDay) * minutesPerDay + 19 * 60;
        updateTime(0, true);
        save();
      } else skipTime(3);
    }
    if (since < 1.534) return;
    since = 0;
    state.stars++;
    sharedMoment('star');
    save();
    chime(659, 784, 988, 1319);
    toast('看见了第 ' + state.stars + ' 颗流星，悄悄许个愿吧。', 2080);
  }
  function update(t, dt) {
    since += dt;
    lake(t);
    coast.animate(t);
    actor.animate(t, 0, Math.min(1, Math.max(0, 1.89 - since)));
    actor.head.rotation.x -= 0.217;
    lens.rotation.z = 0.421 + 0.072 * Math.sin(t * 0.713) + 0.177 * Math.max(0, 1.889 - since);
    clouds.position.x = Math.cos(t * 0.078) * 1.427;
    waves.position.x = 0.251 * Math.sin(t * 0.613);
    reflections.position.x = orb.position.x + 0.207 * Math.cos(t * 1.32);
    for (let j = 0; j < flies.length; j++) {
      const o = flies[j];
      o.visible = daylight.night > 0.6;
      o.position.y = 0.632 + 0.523 * Math.sin(j * 12.279 + t * 0.847);
      o.scale.setScalar(0.027 + 0.018 * Math.sin(t * 3.796 + j));
    }
    shooting.visible = since < 1.959;
    if (shooting.visible) {
      const f = since / 1.959;
      shooting.position.set(
        (f - 0.5) * Math.min(11, (innerWidth / innerHeight) * 10.5),
        4.131 - f * 1.991,
        -4.12
      );
      shooting.scale.setScalar(Math.sin(PI * f) * 1.264);
    }
  }
  return { root, actor, update, resize, sky, observe, click: observe };
}

// 水面按世界坐标调色。细波、远近深度与宽窄不同的反光带随时间缓慢移动。
function waterSurface(g, water) {
  const u = { clock: { value: 0 }, tint: { value: water.color } };
  const shader = new T.ShaderMaterial({uniforms:u}); // shaders/scene.frag
  shader.userData.own = true;
  const lake = solid(
    g,
    geom('s', () => new T.PlaneGeometry()),
    shader,
    0,
    -0.261,
    2.165,
    98,
    22.41
  );
  lake.rotation.x = -PI / 2;
  lake.castShadow = false;
  water.dispose();
  return (t) => (u.clock.value = t);
}
function riverDetails(root, pier, metal) {
  const g = group(root),
    coast = group(root),
    foams = group(root);
  const ivory = '#ffe7b8',
    red = '#db5c3d',
    rand = rng(576);
  const lit = unlit('#fff1ab'),
    reflected = unlit('#ffd479');
  const glow = glowSprite(root, '#ffcf71', -4.98, 2.102, -5.66, 2.21);
  const cone = unlit('#ffe296');
  cone.transparent = true;
  cone.opacity = 0.12;
  cone.depthWrite = false;
  // 以塔灯为支点转动光束。圆锥的顶点贴在支点上，几何体仍与其他模型共享。
  const light = group(root, -4.98, 2.052, -5.995);
  const beam = tube(light, cone, 0, 7.038 / 2, 0, 0.764, 0, 7.038, 24);
  beam.castShadow = false;
  // 左岸小灯塔。对岸的窗户和岸边反射共用开灯时刻。
  const tower = group(g, -4.98, 0, -6.08);
  for (let j = -4; j <= 4; j++) {
    const p = group(tower, j * 0.357, -0.155, 0);
    ball(p, '#737e7a', 0, 0, 0, 0.56, 0.306 + rand() * 0.14, 0.616, 1);
    if (Math.abs(j) > 1) shrub(p, 0, 0.256, 0.067, 0.282 + rand() * 0.109);
  }
  for (let j = 0; j < 4; j++)
    tube(
      tower,
      j % 2 ? red : ivory,
      0,
      0.349 + 0.403 * j,
      0,
      0.374 - 0.043 * j,
      0.417 - 0.043 * j,
      0.419,
      12
    );
  tube(tower, metal, 0, 1.831, 0, 0.406, 0.333, 0.131, 12);
  tube(tower, lit, 0, 2.098, 0, 0.237, 0.256, 0.415, 10);
  tube(tower, red, 0, 2.501, 0, 0.028, 0.425, 0.396, 12);
  for (let k = -1; k <= 1; k += 2) box(tower, metal, k * 0.173, 2.099, 0.166, 0.033, 0.402, 0.035);
  for (let j = 0; j < 3; j++) disc(tower, metal, 0, 0.559 + j * 0.421, 0.402 - j * 0.039, 0.066, 0.071, 10);
  ball(tower, ivory, 0, 2.726, 0, 0.069);
  for (let j = 0; j < 58; j++) {
    const x = -12.7 + j * 0.447;
    ball(coast, '#647971', x, -0.177, -7.339 + rand() * 0.281, 0.416, 0.213 + rand() * 0.071, 0.436);
    if (j % 4 === 1) pine(coast, x, -7.48, 0.252 + 0.113 * rand());
  }
  for (const [x, s] of [
    [-6.718, 0.614],
    [-3.312, 0.548],
    [-2.543, 0.423],
    [-0.561, 0.644],
    [0.258, 0.557],
    [1.149, 0.616],
    [2.074, 0.433],
    [4.201, 0.569],
    [4.967, 0.38],
    [5.762, 0.591],
    [6.633, 0.695],
  ]) {
    const home = group(coast, x, -0.107, -7.391 + rand() * 0.41);
    home.scale.setScalar(s);
    box(home, '#cf9162', 0, 0.423, 0, 1.138, 0.837, 0.826);
    box(home, red, 0.319, 1.024, 0, 0.857, 0.165, 1.064, -0.618);
    box(home, red, -0.319, 1.024, 0, 0.857, 0.165, 1.064, 0.618);
    box(home, '#7d615b', 0.354, 1.21, -0.21, 0.143, 0.454, 0.142);
    tube(home, '#ba7549', 0, 0.93, 0, 1, 1, 0.821, 3).rotation.x = -PI / 2;
    const peak = home.children[home.children.length - 1];
    peak.scale.set(0.674, 0.821, 0.401);
    for (const d of [-1, 1]) box(home, lit, 0.274 * d, 0.487, 0.442, 0.193, 0.265, 0.033);
    for (let j = 0; j < 5; j++)
      box(
        foams,
        reflected,
        x + (rand() - 0.5) * 0.24,
        -0.21,
        -6.633 + j * 0.227 + rand() * 0.107,
        0.057 + rand() * 0.217,
        0.016,
        0.044
      );
  }
  // 近景的菖蒲、浮叶和在水面轻摆的小船。
  for (let d of [-1, 1]) {
    for (let j = 0; j < 15; j++) {
      const x = d * (3.851 + 0.328 * j),
        z = 8.773 - rand() * 1.003;
      ball(g, '#718777', x, -0.117, z, 0.487, 0.27 + rand() * 0.338, 0.58);
      if (j % 2 === 0) riverReeds(g, x, z, 0.842 + rand() * 0.69);
      if (j % 2) flower(g, x, 0.116, z, rand() > 0.55 ? '#fffab9' : '#ec8b77', 1.945);
    }
    for (let i = 0; i < 17; i++) {
      const x = d * (3.986 + rand() * 3.863),
        z = 1.221 + rand() * 5.962;
      tube(g, i % 2 ? '#89b954' : '#599f72', x, -0.223, z, 0.166 + rand() * 0.171, 0.171, 0.046, 9);
      if (i % 4 === 0) petal(g, '#ffacbb', x, -0.159, z, 0.154, 8).rotation.x = -1.089;
    }
  }
  const boat = riverBoat(root, 5.427, -0.154, 0.574, 0.743, -0.385);
  for (let j = 0; j < 122; j++) {
    const x = rand() * 6.143 - 3.074,
      z = 2.134 + rand() * 6.547;
    ball(
      pier,
      j % 3 ? '#c68150' : '#975d3c',
      x,
      0.146,
      z,
      0.064 + rand() * 0.418,
      0.004,
      0.012 + rand() * 0.012
    );
  }
  const tubeRing = group(pier, -2.94, 0.719, 5.652);
  tubeRing.rotation.y = 0.364;
  tubeRing.rotation.x = -0.468;
  ring(tubeRing, red, 0, 0, 0, 0.446, 0.121, 24);
  for (let j = 0; j < 4; j++) {
    const a = (j * PI) / 2 + 0.623;
    ball(tubeRing, ivory, 0.447 * Math.sin(a), 0.447 * Math.cos(a), 0, 0.122, 0.157, 0.128, 1, -a);
  }
  const crate = group(pier, 2.573, 0.153, 5.891);
  for (let j = 0; j < 3; j++) box(crate, '#bc7143', 0, 0.126 + j * 0.191, 0, 0.988, 0.166, 0.8);
  for (let d of [-1, 1]) box(crate, '#82452e', d * 0.405, 0.322, 0.378, 0.116, 0.658, 0.118);
  bouquet(crate, 0.074, 0.612, 0.028, 0.786, metal, 1);
  fuse(boat);
  fuse(g);
  fuse(coast);
  fuse(coast, lit);
  fuse(foams, reflected);
  return {
    sky(n) {
      glow.material.opacity = 0.043 + 0.832 * n;
      cone.opacity = 0.092 * n;
      foams.visible = n > 0.55;
      tint(lit.color, '#8fc2ca', '#ffc675', '#f7cf74');
    },
    animate(t) {
      boat.position.y = -0.171 + 0.037 * Math.sin(t * 1.395);
      boat.rotation.z = 0.039 * Math.sin(t * 1.117);
      light.rotation.order = 'YXZ';
      light.rotation.z = -PI / 2 + 0.077;
      light.rotation.y = 0.291 + 0.247 * Math.sin(0.887 * t);
      foams.position.x = 0.058 * Math.sin(2.81 * t);
    },
  };
}
