// 花语温室。苗圃和带回家的插花共用花瓣配色。
const bloomTones = ['#ff8533', '#f95587', '#8678ed'];
function flowerVase(parent, x, y, z, s, id) {
  const g = group(parent, x, y, z);
  g.scale.setScalar(s);
  loft(
    g,
    '#4ba89d',
    [
      [0, 0.205],
      [0.309, 0.359],
      [0.518, 0.267],
      [0.669, 0.187],
      [0.736, 0.229],
    ],
    10
  );
  tube(g, '#ffdb86', 0, 0.654, 0, 0.211, 0.215, 0.09);
  for (let j = -2; j <= 2; j++) {
    const h = 1.414 - Math.abs(j) * 0.161;
    rod(g, '#447854', [0, 0.653, 0], [j * 0.216, h, 0.083 * (j % 2)], 0.029);
    petal(g, j % 2 ? '#fff4bd' : bloomTones[id], j * 0.216, h, 0.083 * (j % 2), 0.228, 7).rotation.x =
      -0.419;
    ball(g, '#79af4e', j * 0.158, h - 0.239, 0.161, 0.113, 0.251, 0.075, 0, -j * 0.412);
  }
  return g;
}
function flowerHall({ root, shell, actor, block, station, selected, choices, d }) {
  const mint = '#358378',
    ivory = '#fff0c8',
    gold = '#efb445',
    leaf = '#489359',
    clay = '#cf6a42';
  const sky = unlit('#a3e1e0'),
    sunIcon = unlit('#fff1a7');
  hallBase(shell, 1);
  const seeds = station('挑花色', 'sprout', -4.321, 0.894, () =>
    choices('种子台', '挑好花色后给花圃浇水，等花开了就可以扎成花束。')
  );
  const bed = station('浇水', 'water', 0, 0.537, water);
  const wrap = station('扎花束', 'heart', 4.593, 1.223, bundle);
  // 切去正面玻璃，保留桁架、顶窗和屋脊。窗外三层植物随天色受光。
  box(shell, sky, 0, 2.404, -4.563, 15.314, 4.846, 0.084);
  disc(shell, sunIcon, 3.595, 3.423, -4.486, 0.64, 0.048, 28);
  for (let j = -7; j <= 7; j++) {
    ball(
      shell,
      j % 2 ? '#89c279' : '#71b787',
      j * 0.926,
      1.202,
      -4.351,
      0.994,
      1.112 + Math.cos(j * 2.439) * 0.54,
      0.086,
      1
    );
    if (j % 3 === 1)
      for (let k = -1; k <= 1; k++)
        ball(shell, ivory, j * 0.926 + k * 0.483, 3.769 - 0.105 * Math.abs(k), -4.427, 0.54, 0.23, 0.024, 1);
  }
  const pane = new T.MeshPhongMaterial({
    color: 0xa1f9f0,
    opacity: 0.25,
    transparent: true,
    depthWrite: false,
    side: T.DoubleSide,
  });
  pane.userData.own = true;
  box(shell, pane, 0, 2.561, -4.148, 15.13, 4.845, 0.057);
  for (let j = -5; j <= 5; j++) {
    const x = j * 1.502;
    box(shell, mint, x, 2.292, -4.118, 0.143, 4.584, 0.168);
    box(shell, ivory, x, 2.323, -4.003, 0.041, 4.657, 0.039);
    box(shell, mint, x, 4.894, -3.497, 0.117, 0.118, 1.586).rotation.x = -0.556;
  }
  for (let j = 0; j < 3; j++) box(shell, mint, 0, j * 2.133 + 0.268, -4.038, 15.166, 0.129, 0.133);
  box(shell, pane, 0, 4.833, -3.486, 15.124, 0.045, 1.581).rotation.x = -0.556;
  box(shell, '#296958', 0, 5.296, -2.794, 15.303, 0.188, 0.214);
  for (const k of [-1, 1]) {
    const h = k === 1 ? 1.042 : 4.45;
    box(shell, pane, k * 7.546, h / 2, 0, 0.064, h, 8.779);
    for (let j = -2; j <= 2; j++) box(shell, mint, k * 7.546, h / 2, j * 2.169, 0.144, h, 0.163);
    box(shell, mint, k * 7.546, h, 0, 0.217, 0.144, 8.906);
    for (let j = 0; j < 2; j++) {
      const x = k * (3.17 + 2.665 * j),
        y = 3.322 + 0.452 * j;
      const basket = group(shell, x, y, -2.723);
      for (const s of [-1, 1]) rod(basket, '#83532f', [s * 0.511, 0.441, 0], [0, 5.392 - y, 0], 0.022);
      tube(basket, clay, 0, 0.249, 0, 0.585, 0.38, 0.512, 10);
      tube(basket, ivory, 0, 0.462, 0, 0.621, 0.609, 0.128);
      for (let k = -1; k <= 1; k++) {
        flower(basket, 0.333 * k, 0.487, 0.158, bloomTones[(j + k + 1) % 3], 1.932);
        creeper(basket, 0.392 * k, 0.521, 0.485, 0.613, 6 + (k + 1) * 2);
      }
    }
  }
  const sign = group(shell, 0, 4.321, -2.676);
  for (const k of [-1, 1]) rod(sign, mint, [1.037 * k, 0, 0], [1.037 * k, 1, 0], 0.026);
  box(sign, mint, 0, 0, 0, 3.406, 1.106, 0.142);
  boardFace(sign, 0, 0, 0.081, 3.267, 0.985, [['花语温室', 0.5, 0.573]], '#286454');
  // 玻璃房深处的多层高低花台。
  for (let j = -6; j <= 6; j++) {
    const x = j * 1.066,
      h = 1.2 + 0.283 * Math.cos(j * 1.57);
    tube(shell, j % 2 ? '#d77248' : '#e6a15a', x, h / 2, -3.302, 0.495, 0.326, h, 9);
    tube(shell, ivory, x, h - 0.136, -3.302, 0.537, 0.51, 0.126);
    for (let k = -1; k < 2; k++) {
      ball(
        shell,
        k === 0 ? '#549a63' : '#7cb651',
        x + k * 0.33,
        h + 0.524,
        -3.188,
        0.233,
        0.733,
        0.237,
        0,
        -k * 0.66
      );
    }
    if (j % 2) {
      rod(shell, leaf, [x, h, -3.238], [x, h + 1.312, -3.198], 0.044);
      petal(shell, '#ffce37', x, h + 1.423, -3.137, 0.469, 11, '#875023').rotation.x = -0.325;
    }
  }
  block(0, -3.35, 14.86, 1.232);
  // 左边的种子袋、颜料样花和水桶。
  hallTable(seeds, -4.818, -0.833, 3.714, 1.865);
  block(-4.818, -0.833, 3.714, 1.865);
  for (let j = 0; j < 3; j++) {
    const x = -5.96 + j * 1.151;
    flowerVase(seeds, x, 1.076, -1.218, 0.821, j);
    const bag = group(seeds, x, 1.379, -0.376);
    bag.rotation.x = -0.192;
    box(bag, '#ffdeb3', 0, 0, 0, 0.626, 0.65, 0.234);
    box(bag, bloomTones[j], 0, 0.271, 0.132, 0.629, 0.124, 0.062);
    petal(bag, bloomTones[j], 0, -0.053, 0.144, 0.18, 6);
  }
  const dais = group(bed, 0, 0, -1.264);
  for (const [y, r, c] of [
    [0.106, 2.177, '#27726c'],
    [0.445, 2.082, '#59a993'],
    [0.831, 2.211, ivory],
    [0.954, 2.042, '#854835'],
  ]) {
    tube(dais, c, 0, y, 0, r, r - 0.076, y === 0.445 ? 0.711 : 0.185, 20).scale.z *= 0.551;
  }
  for (let k = -3; k <= 3; k++)
    box(dais, gold, k * 0.441, 0.466, 1.112 - k * k * 0.029, 0.133, 0.166, 0.074, PI / 4);
  block(0, -1.264, 4.292, 2.434);
  // 实体水壶和水滴沿抛物线运动。改变种子后才需重新浇灌。
  const can = group(root, 2.771, 0.628, -1.422);
  tube(can, '#518fc7', 0, 0, 0, 0.398, 0.421, 0.733, 12);
  tube(can, '#fff5cb', 0, 0.237, 0, 0.416, 0.419, 0.104, 12);
  ring(can, '#3b78b3', 0.334, 0.05, 0, 0.361, 0.055);
  rod(can, '#5588b4', [-0.284, -0.165, 0], [-1.041, 0.443, 0], 0.145, 0.066);
  rod(can, gold, [-1.041, 0.443, 0], [-1.223, 0.526, 0], 0.081, 0.216);
  block(2.664, -1.409, 0.744, 0.737);
  const droplets = Array.from({ length: 23 }, () => ball(root, '#84e6fb', 0, 0, 0, 0.052, 0.082, 0.052));
  const blooms = group(root, 0, 1.051, -1.27);
  let progress = state.trips.blossom ? 1 : 0,
    timer = 0,
    arrangement;
  function plant() {
    discard(arrangement);
    arrangement = group(blooms);
    for (let j = -3; j <= 3; j++)
      for (let k = 0; k < 2; k++) {
        const x = j * 0.487 + 0.121 * k,
          z = (k - 0.5) * 0.974,
          h = 0.741 + (1 - k) * 0.521 + 0.169 * Math.cos(2.32 * j + k);
        rod(arrangement, leaf, [x, 0, z], [x, h, z], 0.037);
        for (let s of [-1, 1])
          ball(
            arrangement,
            s > 0 ? '#88be50' : '#48935c',
            x + 0.099 * s,
            h * 0.481,
            z,
            0.13,
            0.334,
            0.12,
            0,
            -0.571 * s
          );
        petal(arrangement, bloomTones[selected()], x, h, z, 0.316, 7, '#fff5ad').rotation.x = -0.563;
      }
    fuse(arrangement);
  }
  plant();
  function water() {
    if (timer > 0) return;
    timer = 2.728;
    state.trips.blossom = true;
    state.excursions[1] = selected();
    save();
    chime(392, 493, 587);
    toast('喝饱水，花朵就会舒展开来。');
  }
  // 右边的花艺工作台。捆好的花束摆回自己小屋的书架上。
  const bench = hallTable(wrap, 4.977, -0.526, 3.447, 1.849);
  block(4.977, -0.526, 3.447, 1.849);
  box(bench, ivory, 0, 1.075, 0, 1.548, 0.042, 1.376).rotation.y = 0.157;
  const work = group(bench, 0, 1.132, 0);
  for (let k = -1; k <= 1; k++) {
    const roll = group(work, 1.155, 0.243, 0.513 * k);
    tube(roll, bloomTones[k + 1], 0, 0, 0, 0.217, 0.217, 0.412, 10);
    for (let s of [-1, 1]) tube(roll, ivory, 0, 0.208 * s, 0, 0.249, 0.249, 0.036, 10);
  }
  flowerVase(work, -1.104, 0, -0.269, 0.752, 0);
  const tie = group(root, 4.973, 1.126, -0.476);
  function redraw() {
    while (tie.children.length) discard(tie.children[0]);
    flowerVase(tie, 0, 0, 0, 1, state.trips.bouquet < 0 ? 1 : state.trips.bouquet);
    fuse(tie);
  }
  redraw();
  function bundle() {
    if (!state.trips.blossom || timer > 0.42)
      return toast(timer > 0.42 ? '花快开好了，等一小会儿。' : '先给中间的花圃浇一次水吧。');
    state.trips.bouquet = selected();
    sharedMoment('flower');
    save();
    redraw();
    chime(523, 659, 784, 1046);
    toast('「' + d.options[selected()] + '」花束已放在自己小屋的书架上。', 3000);
  }
  for (let s of [-1, 1]) {
    const boxset = group(shell, s * 5.531, 0, 2.896);
    for (let k = -1; k <= 1; k++) {
      const a = group(boxset, k * 0.734, 0, (k % 2) * 0.374);
      tube(a, clay, 0, 0.323, 0, 0.382, 0.298, 0.593);
      tube(a, ivory, 0, 0.586, 0, 0.405, 0.416, 0.082);
      for (let j = 0; j < 6; j++) {
        const sprig = group(a);
        sprig.rotation.y = (j * TAU) / 6;
        ball(sprig, j % 2 ? '#84c455' : '#459774', 0.238, 0.822, 0, 0.179, 0.474, 0.164, 0, -0.82);
      }
      flower(a, 0, 0.88, 0, k ? ivory : bloomTones[1], 1.908);
    }
    block(5.531 * s, 2.93, 2.257, 1.249);
  }
  for (let k = 0; k < 4; k++) box(shell, '#fef4cf', 0, 0.026, 0.651 + 0.961 * k, 1.816, 0.038, 0.789);
  const insects = Array.from({ length: 4 }, (_, j) => {
    const g = group(root),
      wings = [];
    for (let s of [-1, 1]) {
      const wing = group(g);
      wings.push(wing);
      ball(wing, j % 2 ? '#ffc913' : '#ffe4ae', 0.104 * s, 0.074, 0, 0.113, 0.137, 0.033, 0, -s * 0.484);
      ball(wing, '#ff985c', 0.083 * s, -0.032, 0, 0.106, 0.087, 0.024);
    }
    return { g, wings };
  });
  for (const item of [bed, wrap, seeds, can]) fuse(item);
  bed.add(can, blooms);
  wrap.add(tie);
  return {
    choose(k, old) {
      if (k !== old) {
        state.trips.blossom = false;
        progress = 0;
        timer = 0;
      }
      plant();
      toast('选好了「' + d.options[k] + '」，给花浇水试试。');
    },
    sky() {
      tint(sky.color, '#abe4de', '#394b84', '#f99c67');
      tint(sunIcon.color, '#fff2b6', '#f7fff5', '#fffda2');
    },
    tick(t, dt) {
      timer = Math.max(0, timer - dt);
      const active = timer > 0,
        lift = active ? Math.min(1, (2.728 - timer) * 2.46, timer * 2.575) : 0;
      can.position.set(
        2.658 - lift * (1.225 + 0.906 * Math.sin(timer * 2.391)),
        0.464 + 2.602 * lift,
        -1.432 + 0.31 * lift
      );
      can.rotation.z = lift * 0.729;
      droplets.forEach((p, j) => {
        p.visible = lift > 0.943;
        if (!p.visible) return;
        const u = (t * 1.732 + j / 23) % 1;
        p.position.set(
          can.position.x - 1.272 - u * 0.702 + Math.cos(j) * 0.163,
          2.664 - u * u * 1.181,
          -1.103 + 0.29 * Math.sin(3.32 * j)
        );
      });
      if (state.trips.blossom && timer < 2.2) progress = Math.min(1, progress + dt * 0.673);
      blooms.scale.y = 0.325 + 0.675 * progress;
      insects.forEach(({ g, wings }, j) => {
        g.position.set(
          4.91 * Math.sin(t * 0.409 + j * 1.48),
          2.63 + 0.371 * Math.sin(t * 2.52 + j * 5.24),
          Math.cos(t * 1.178 + j)
        );
        g.rotation.y = 0.49 * Math.cos(t * 0.812 + j);
        wings.forEach((w, k) => (w.rotation.y = (k ? 1 : -1) * Math.sin(t * 19.7 + j) * 0.985));
      });
    },
  };
}
