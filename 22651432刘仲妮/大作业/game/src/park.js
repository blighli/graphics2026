// 星光乐园是穿过门楼后的独立露天场景。灯光主题和街道上看到的摩天轮一致。
function festivalPark({ root, shell, actor, block, station, selected, choices, d }) {
  const gold = '#ffb836',
    red = '#ef574c',
    cream = '#fff2c9',
    mint = '#46b99c',
    teal = '#296775',
    blue = '#668ccb';
  const paintwork = [red, gold, mint, '#b577cf', blue, '#ff8974', '#30a9b9', '#f17baa'];
  const lights = [unlit('#fff8bf'), unlit('#ffd045')];
  const booth = station('换灯光', 'sun', -5.992, 0.826, () =>
    choices('灯光小屋', '给乐园挑一套灯光。回到街上也可以看到同样的颜色。')
  );
  const wheel = station('摩天轮', 'star', 0, 1.032, () => board(1));
  const carousel = station('旋转木马', 'play', 5.817, 1.64, () => board(2));
  // 砖面步道、花坛、围栏和气球。
  box(shell, teal, 0, -0.379, 0, 17.854, 0.693, 9.787);
  box(shell, gold, 0, -0.234, 0, 17.919, 0.105, 9.845);
  box(shell, '#93bc63', 0, -0.077, 0, 17.644, 0.178, 9.595);
  for (let j = 0; j < 10; j++)
    for (let k = -10; k <= 10; k++) {
      const x = 0.797 * k,
        z = 0.791 * j - 3.115;
      if ((Math.abs(x) > 3.2 && j >= 8) || Math.abs(x) > 7.74) continue;
      box(shell, (j + k) % 2 ? '#ffc486' : '#ffdc9e', x, 0.006, z, 0.782, 0.079, 0.772);
    }
  for (const s of [-1, 1]) {
    pine(shell, s * 7.961, -3.783, 1.312);
    pine(shell, s * 4.354, -4.066, 0.828);
    pine(shell, s * 8.49, -2.345, 0.832);
    fence(shell, s * 5.913 - 2.329, 4.531, 13, 0.389, 0.836);
    for (let k = -3; k <= 3; k++) {
      const x = s * 5.967 + 0.724 * k;
      shrub(shell, x, 0.11, 3.924, 0.508);
      flower(shell, x, 0.457, 4.068, k % 2 ? red : cream, 1.56);
    }
    for (let k = -3; k <= 3; k++) shrub(shell, s * 8.496, 0, 0.642 * k + 1.12, 0.552);
    block(5.971 * s, 4.08, 5.159, 1.409);
    const post = group(shell, s * 8.483, 0, 1.062);
    tube(post, teal, 0, 0.39, 0, 0.274, 0.367, 0.717);
    tube(post, gold, 0, 0.56, 0, 0.319, 0.316, 0.126);
    for (let j = -1; j <= 1; j++) {
      const y = 3.069 - j * j * 0.585 + s * j * 0.192;
      rod(post, teal, [0, 0.59, 0], [j * 0.456, y, 0.008], 0.017);
      ball(post, paintwork[j + 1], 0.492 * j, y, 0, 0.35, 0.473, 0.36, 1);
      ball(post, cream, 0.492 * j - 0.164, y + 0.19, 0.239, 0.054, 0.109, 0.047);
    }
    block(s * 8.483, 1.062, 0.632, 0.647);
  }
  const entrance = group(shell, 0, 0.048, 3.341);
  tube(entrance, red, 0, 0, 0, 1.311, 1.312, 0.019, 36);
  tube(entrance, '#ef9a47', 0, 0.011, 0, 1.197, 1.197, 0.012, 36);
  const pavement = star(entrance, cream, 0, 0.017, 0, 0.81);
  pavement.rotation.x = -PI / 2;
  pavement.scale.z = 0.054;
  // 灯光小屋内设置可见的控制台，所有灯泡共用两种发光材质。
  const hut = group(booth, -6.03, 0, -1.689);
  block(-6.03, -1.654, 3.494, 3.351);
  box(hut, teal, 0, 0.641, 0, 3.435, 1.246, 2.809);
  box(hut, cream, 0, 0.682, 1.398, 3.249, 0.944, 0.099);
  for (let j = -3; j <= 3; j++) box(hut, red, j * 0.465, 0.679, 1.457, 0.224, 0.942, 0.051);
  box(hut, gold, 0, 1.291, 0, 3.634, 0.156, 3.097);
  box(hut, teal, 0, 2.114, -1.278, 3.337, 1.689, 0.173);
  for (const s of [-1, 1])
    for (const u of [-1, 1]) {
      tube(hut, red, 1.542 * s, 2.134, 1.214 * u, 0.123, 0.123, 1.808);
      tube(hut, gold, 1.542 * s, 2.674, 1.214 * u, 0.163, 0.161, 0.234);
    }
  const panel = group(hut, 0, 1.483, 0.891);
  panel.rotation.x = 0.284;
  box(panel, teal, 0, 0, 0, 1.678, 0.26, 1.163);
  for (let k = -1; k <= 1; k++) {
    const x = 0.481 * k;
    tube(panel, [gold, red, mint][1 + k], x, 0.177, 0, 0.176, 0.188, 0.106);
    ball(hut, lights[(k + 1) % 2], x, 2.062, -1.117, 0.178);
  }
  for (let k = -4; k <= 4; k++) {
    const color = k % 2 ? cream : red;
    box(hut, color, k * 0.438, 3.065, 0, 0.446, 0.172, 3.584).rotation.x = 0.196;
    ball(hut, color, k * 0.438, 2.681, 1.747, 0.235, 0.262, 0.087, 1);
  }
  box(hut, teal, 0, 3.614, 0.023, 3.364, 1.241, 0.213);
  boardFace(hut, 0, 3.616, 0.144, 3.144, 1.08, [['灯光小屋', 0.5, 0.514]], teal);
  for (let k = -3; k <= 3; k++) ball(hut, lights[Math.abs(k) % 2], k * 0.485, 4.254, 0.146, 0.093);
  star(hut, gold, 0, 4.701, 0.056, 0.514);
  fuse(booth);
  // 双环轮盘固定在轴承上。八个吊厢绕轴公转，厢体各自保持竖直。
  const mid = 4.997,
    r = 3.194,
    z = -2.747;
  const base = group(wheel, 0, 0, z),
    rim = group(wheel, 0, mid, z),
    cabins = [];
  block(0, -2.231, 7.689, 4.688);
  for (const s of [-1, 1]) {
    for (const t of [-1, 1]) {
      rod(base, teal, [2.171 * s, 0, 1.101 * t], [0, mid, 0.513 * t], 0.204, 0.136, 8);
      box(base, red, 2.171 * s, 0.338, 1.101 * t, 0.843, 0.682, 0.847);
      box(base, cream, 2.171 * s, 0.616, 1.101 * t, 0.884, 0.126, 0.878);
    }
    ring(rim, red, 0, 0, s * 0.322, r, 0.121, 48);
    ring(rim, gold, 0, 0, s * 0.322, r - 0.342, 0.061, 48);
    fence(base, s * 2.216 - 1.104, 2.432, 7, 0.368, 0.867);
  }
  box(base, teal, 0, 0.143, 1.499, 2.188, 0.279, 1.859);
  box(base, gold, 0, 0.294, 1.499, 2.229, 0.073, 1.901);
  box(base, red, 0, 0.088, 2.618, 2.434, 0.134, 0.401);
  disc(base, teal, 0, mid, 0, 0.545, 1.476);
  disc(base, red, 0, mid, 0.748, 0.936, 0.148, 24);
  ring(base, gold, 0, mid, 0.826, 0.828, 0.082, 24);
  star(base, lights[0], 0, mid, 0.848, 0.727);
  for (let k = 0; k < 8; k++) {
    const a = (k * TAU) / 8;
    const x = Math.sin(a) * r,
      y = Math.cos(a) * r;
    rod(rim, cream, [0, 0, 0], [x, y, 0], 0.129, 0.081);
    disc(rim, teal, x, y, 0.342, 0.111, 1.565);
    for (let j = 0; j < 6; j++) {
      const b = a + (j * TAU) / 48;
      ball(rim, lights[j % 2], r * Math.sin(b), r * Math.cos(b), 0.451, 0.111);
    }
    const cab = group(wheel),
      c = paintwork[k];
    cabins.push(cab);
    box(cab, c, 0, -1.536, 0, 1.431, 0.134, 0.949);
    box(cab, c, 0, -1.361, -0.432, 1.415, 0.483, 0.103);
    box(cab, c, 0, -1.346, 0.441, 1.424, 0.443, 0.085);
    box(cab, cream, 0, -1.112, 0.445, 1.47, 0.08, 0.118);
    star(cab, cream, 0, -1.351, 0.51, 0.177);
    for (let s of [-1, 1]) {
      box(cab, c, s * 0.671, -1.327, 0, 0.097, 0.419, 0.917);
      for (let t of [-1, 1])
        rod(cab, cream, [0.658 * s, -1.194, 0.422 * t], [0.523 * s, -0.127, 0.32 * t], 0.045);
    }
    box(cab, c, 0, -0.151, 0, 1.38, 0.163, 1.012);
    box(cab, cream, 0, -0.225, 0, 1.431, 0.056, 1.064);
    disc(cab, gold, 0, -0.026, 0, 0.114, 0.19);
    fuse(cab);
  }
  fuse(base);
  fuse(rim);
  for (const b of lights) fuse(rim, b);
  function turnWheel(a) {
    rim.rotation.z = -a;
    cabins.forEach((cab, i) => {
      const phase = PI + a + (i * TAU) / 8;
      cab.position.set(r * Math.sin(phase), mid + r * Math.cos(phase), z + 1.406);
    });
  }
  turnWheel(0);
  // 彩条顶棚下的木马固定在旋转平台上，独立沿立柱起伏。
  const cx = 5.956,
    cz = -1.29,
    tent = group(carousel, cx, 0, cz),
    deck = group(carousel, cx, 0, cz),
    ponies = [];
  block(cx, cz, 4.225, 4.351);
  tube(tent, teal, 0, 0.229, 0, 2.246, 2.334, 0.445, 32);
  tube(deck, gold, 0, 0.422, 0, 2.318, 2.318, 0.103, 32);
  tube(deck, cream, 0, 0.537, 0, 2.233, 2.265, 0.146, 32);
  tube(tent, red, 0, 2.13, 0, 0.462, 0.544, 3.316, 16);
  for (const y of [0.76, 1.061, 3.348]) tube(tent, gold, 0, y, 0, 0.587, 0.587, 0.171, 16);
  for (let j = 0; j < 16; j++) {
    const a = (j * TAU) / 16;
    const arch = group(tent);
    arch.rotation.y = a;
    const c = j % 2 ? red : cream;
    const geo = geom(
      'tentPanel',
      () => new T.CylinderGeometry(0.18, 2.414, 1.226, 1, 1, true, -PI / 16, TAU / 16)
    );
    solid(arch, geo, c, 0, 4.328, 0);
    ball(arch, c, 0, 3.584, 2.269, 0.483, 0.351, 0.138, 1);
    ball(arch, lights[j % 2], 0, 3.611, 2.395, 0.109);
  }
  tube(tent, teal, 0, 3.701, 0, 2.34, 2.34, 0.242, 32);
  tube(tent, gold, 0, 3.828, 0, 2.308, 2.375, 0.13, 32);
  tube(tent, gold, 0, 5.052, 0, 0.065, 0.165, 0.748);
  star(tent, lights[0], 0, 5.44, 0, 0.512);
  for (let k = 0; k < 4; k++) {
    const a = (k * PI) / 2;
    const pole = group(deck);
    pole.rotation.y = a;
    tube(pole, gold, 0.369, 2.154, 1.541, 0.065, 0.058, 3.146);
  }
  fuse(deck);
  fuse(tent);
  for (const b of lights) fuse(tent, b);
  for (let k = 0; k < 4; k++) {
    const a = (k * PI) / 2;
    const horse = group(deck, Math.sin(a) * 1.503, 1.469, Math.cos(a) * 1.503);
    ponies.push(horse);
    horse.rotation.y = a;
    const color = paintwork[2 * k];
    ball(horse, cream, 0, 0, 0, 0.66, 0.292, 0.268, 1);
    ball(horse, color, -0.061, 0.139, 0, 0.318, 0.224, 0.286, 1);
    ball(horse, cream, 0.463, 0.263, 0, 0.219, 0.454, 0.232, 1, -0.349);
    ball(horse, cream, 0.643, 0.576, 0, 0.348, 0.215, 0.21, 1, -0.183);
    ball(horse, '#ffa88d', 0.888, 0.513, 0, 0.154, 0.148, 0.175, 1);
    for (let j = 0; j < 3; j++)
      ball(horse, color, 0.291 + j * 0.081, 0.347 + j * 0.173, 0, 0.164, 0.164, 0.202);
    ball(horse, color, -0.67, -0.114, 0, 0.169, 0.363, 0.161, 1, -0.494);
    for (const s of [-1, 1]) {
      tube(horse, cream, 0.523, 0.779, 0.113 * s, 0.011, 0.098, 0.252, 7);
      ball(horse, '#48322b', 0.679, 0.612, 0.197 * s, 0.048, 0.056, 0.036);
      for (const u of [-1, 1]) {
        rod(horse, cream, [0.313 * s, 0, 0.112 * u], [0.536 * s, -0.453, 0.154 * u], 0.119, 0.067);
        ball(horse, teal, 0.549 * s, -0.451, 0.154 * u, 0.117, 0.084, 0.102);
      }
    }
    fuse(horse);
  }
  // 乘客跟随吊厢或鞍座的局部坐标运动。切回步行时恢复原始比例及站位。
  const rider = actor.root,
    point = new T.Vector3();
  let ride = null;
  function board(kind) {
    const ferris = kind === 1;
    ride = {
      kind,
      time: 0,
      duration: ferris ? 12 : 8,
      scale: rider.scale.x,
      returnTo: rider.position.clone(),
    };
    const seat = ferris ? cabins[0] : ponies[0];
    seat.add(rider);
    rider.scale.setScalar(ferris ? 0.47 : 0.53);
    rider.position.set(ferris ? 0 : -0.078, ferris ? -1.456 : 0.055, 0);
    rider.rotation.y = ferris ? 0.08 : 1.217;
    // 同行者使用相邻的座位，跟随同一圈动画，下车时还原尺寸和街区坐标。
    const pal = home.palModel?.root;
    if (pal && companion()) {
      ride.guest = { pal, scale: pal.scale.x, origin: pal.position.clone() };
      (ferris ? cabins[1] : ponies[1]).add(pal);
      pal.position.copy(rider.position);
      pal.rotation.y = rider.rotation.y;
      pal.scale.copy(rider.scale);
    }
    chime(523, 659, 784);
    toast(ferris ? '坐好啦，一起升到树梢上吧！' : '抓稳扶杆，木马出发啦！');
  }
  function endRide(finished) {
    if (!ride) return;
    root.add(rider);
    rider.scale.setScalar(ride.scale);
    rider.position.copy(ride.returnTo);
    if (ride.guest?.pal.parent) {
      const { pal, origin, scale } = ride.guest;
      root.add(pal);
      pal.position.copy(origin);
      pal.scale.setScalar(scale);
      pal.rotation.y = -0.39;
    }
    rider.rotation.y = 0.283;
    turnWheel(0);
    deck.rotation.y = 0;
    ride = null;
    if (finished) {
      state.trips.rides++;
      sharedMoment('ride');
      save();
      chime(784, 659, 784, 1046);
      toast('平稳到站！已经坐完 ' + state.trips.rides + ' 圈啦。');
    }
  }
  const lightHalo = glowSprite(base, '#fff2bb', 0, mid, 1.34, 2.855);
  const glow = new T.PointLight('#ffe5ae', 0, 3.41);
  glow.position.set(0, -0.322, 0.897);
  cabins[0].add(glow);
  const tentGlow = new T.PointLight('#ffe3a4', 0, 4.699);
  tentGlow.position.set(0, 2.498, 1.114);
  tent.add(tentGlow);
  const stars = group(root),
    rand = rng(1838);
  const glint = unlit('#fffad9');
  for (let i = 0; i < 83; i++) {
    const x = rand() * 24 - 12,
      y = rand() * 7.1 + 3.406;
    if (y < 6.05 && Math.abs(x) < 9) continue;
    star(stars, glint, x, y, -6.21, 0.039 + rand() * 0.067, 4);
  }
  fuse(stars, glint);
  const sparkles = Array.from({ length: 40 }, (_, i) => {
    const spark = ball(root, lights[i % 2], 0, 0, 0, 0.049);
    spark.castShadow = false;
    return spark;
  });
  return {
    riding: () => !!ride,
    onHorse: () => ride?.kind === 2,
    endRide,
    focus: () => actor.head.getWorldPosition(point),
    choose(k) {
      toast('灯光换成了「' + d.options[k] + '」。');
    },
    sky() {
      glow.intensity = 0.45 + 1.81 * daylight.night;
      tentGlow.intensity = 0.74 + 2.196 * daylight.night;
      lightHalo.material.opacity = 0.118 + 0.522 * daylight.night;
      stars.visible = daylight.night > 0.65;
      tint(hem.color, '#fffbf1', '#b4bbff', '#ffd2a8');
      tint(sun.color, '#fff5e1', '#a8ccff', '#ffb45f');
      hem.intensity = 1.91 - daylight.night * 0.32;
      sun.intensity = 1.7 - daylight.night * 0.7;
    },
    tick(t, dt) {
      const tones = parkLights[selected()];
      lights.forEach((bulb, j) => bulb.color.set(tones[(Math.floor(t * 1.5) + j) % 2]));
      if (ride) {
        ride.time += dt;
        const phase = clamp(ride.time / ride.duration, 0, 1);
        const angle = TAU * (phase - 0.093 * Math.sin(phase * TAU));
        if (ride.kind === 1) turnWheel(angle);
        else deck.rotation.y = angle;
        if (phase >= 1) endRide(true);
      }
      ponies.forEach((horse, i) => (horse.position.y = 1.469 + 0.203 * Math.sin(2.163 * t + i * PI)));
      // 一圈中在两侧依次绽开彩色小烟花。
      sparkles.forEach((spark, i) => {
        const side = i < 20 ? -1 : 1;
        const u = ride ? (ride.time + (side > 0 ? 1.39 : 0)) % 2.77 : 2;
        spark.visible = u < 1.37;
        if (spark.visible) {
          const a = (TAU * (i % 20)) / 20,
            speed = i % 2 ? 1.78 : 1.242;
          spark.position.set(
            side * 5.83 + Math.cos(a) * speed * u,
            5.96 + (1.383 + Math.sin(a) * speed) * u - 1.158 * u * u,
            -3.4
          );
          spark.scale.setScalar(0.093 * (1 - u / 1.37));
        }
      });
    },
  };
}
