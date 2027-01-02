// 纪念物在近景和日常漫步时共用。所有位置相对当地的驻足点，小物件摆在通道边。
function littleObject(i, choice) {
  const g = group(null),
    oak = '#ac6337',
    maple = '#ebb16d',
    linen = '#fff5d3',
    blue = '#57aeb4',
    leaf = '#5b9449',
    red = '#e55c46',
    gold = '#ffc146',
    dark = '#59382c',
    done = choice != null;
  function table(y, width = 1.04) {
    for (const x of [-1, 1])
      for (const z of [-1, 1]) box(g, oak, x * width * 0.36, y / 2, z * 0.25, 0.083, y, 0.09);
    box(g, maple, 0, y, 0, width, 0.105, 0.72);
    if (y > 0.38) box(g, oak, 0, y - 0.14, 0, width * 0.86, 0.17, 0.56);
  }
  function cup(x, y, z, c) {
    tube(g, c, x, y + 0.112, z, 0.127, 0.108, 0.219, 12);
    tube(g, oak, x, y + 0.226, z, 0.1, 0.098, 0.014, 12);
    ring(g, c, x + 0.128, y + 0.126, z, 0.061, 0.022);
  }
  function sheet(x, y, z) {
    box(g, linen, x, y, z, 0.575, 0.027, 0.421);
    for (let j = 0; j < 3; j++)
      box(g, blue, x - 0.054, y + 0.019, z - 0.123 + j * 0.083, 0.301, 0.014, 0.018);
  }
  if (i === 0) {
    const h = done ? (choice ? 0.301 : 0.647) : 0.036;
    if (choice === 0) table(h, 0.87);
    if (choice === 1) {
      box(g, blue, 0, h, 0, 1.064, 0.17, 0.736);
      for (let z of [-0.39, 0.39])
        for (let x of [-0.331, 0.331]) {
          disc(g, oak, x, 0.153, z, 0.157, 0.124, 12);
          disc(g, gold, x, 0.153, z + Math.sign(z) * 0.071, 0.068, 0.045);
        }
      rod(g, blue, [-0.481, h, 0], [-0.779, 0.864, 0], 0.043);
      box(g, oak, -0.779, 0.864, 0, 0.09, 0.094, 0.346);
    }
    const pot = group(g, 0, h + 0.049, 0);
    tube(pot, '#d67541', 0, 0.175, 0, 0.328, 0.231, 0.353, 12);
    tube(pot, '#f6ae69', 0, 0.336, 0, 0.361, 0.354, 0.118, 12);
    tube(pot, dark, 0, 0.396, 0, 0.316, 0.309, 0.031, 12);
    for (let k = -1; k <= 1; k++) {
      const top = 0.966 - 0.177 * Math.abs(k);
      rod(pot, leaf, [0, 0.344, 0], [0.241 * k, top, k * 0.075], 0.023);
      ball(pot, leaf, 0.207 * k, 0.56, k * 0.12, 0.174, 0.065, 0.103, 1, 0.486 * k);
      petal(pot, k < 1 ? linen : '#ffc6bd', k * 0.241, top, 0.075 * k, 0.172, 8).rotation.x = -0.46;
    }
  } else if (i === 1) {
    if (done) table(choice ? 0.43 : 0.285, 1.12);
    const h = done ? (choice ? 0.49 : 0.34) : 0.029;
    for (const x of done ? [-0.252, 0.233] : [0]) {
      box(g, '#d49a52', x, h + 0.236, 0, 0.409, 0.453, 0.35);
      box(g, '#f1c47e', x, h + 0.465, 0, 0.453, 0.081, 0.379);
      for (const s of [-1, 1]) disc(g, dark, x + 0.084 * s, h + 0.341, 0.179, 0.029, 0.021);
      for (const u of [-1, 1]) {
        const loaf = ball(g, '#f8ae4f', x + 0.093 * u, h + 0.482, 0, 0.115, 0.286, 0.124, 1, 0.27 * u);
        loaf.rotation.x = 0.19 * u;
        ball(g, '#ffe59e', x + 0.069 * u, h + 0.634, 0.107, 0.062, 0.03, 0.029);
      }
    }
    if (choice === 1) {
      box(g, oak, -0.402, 1.095, -0.241, 0.074, 0.91, 0.072);
      box(g, blue, -0.286, 1.458, -0.241, 0.622, 0.332, 0.074);
      for (let j = 0; j < 5; j++)
        box(g, linen, j * 0.081 - 0.446, 1.45, -0.19, 0.027, 0.172, 0.02, j === 4 ? -1.14 : 0.15);
    }
  } else if (i === 2) {
    table(0.51);
    for (const s of [-1, 1]) {
      const page = group(g, s * 0.174, 0.683, 0.045);
      page.rotation.x = 0.44;
      page.rotation.z = s * 0.216;
      box(page, blue, 0, 0, 0, 0.356, 0.09, 0.447);
      box(page, linen, 0, 0.055, 0, 0.329, 0.052, 0.41);
      for (let j = 0; j < 3; j++) box(page, oak, 0, 0.087, -0.1 + j * 0.085, 0.221, 0.01, 0.015);
    }
    if (choice === 0) {
      ball(g, '#f08fa4', -0.33, 0.885, -0.184, 0.18, 0.18, 0.18, 2);
      for (const d of [-1, 0, 1])
        ring(g, red, -0.329 + d * 0.06, 0.889, -0.184, 0.172, 0.014).rotation.y = 1.25;
    } else if (choice === 1) {
      tube(g, oak, -0.375, 0.764, -0.254, 0.037, 0.065, 0.414);
      tube(g, gold, -0.375, 1.026, -0.254, 0.126, 0.207, 0.224, 8);
      ball(g, '#ffef99', -0.375, 0.946, -0.254, 0.117, 0.109, 0.117);
    } else petal(g, '#9bb6e8', 0.224, 0.837, 0.183, 0.162);
  } else if (i === 3) {
    tube(g, oak, 0, 0.335, 0, 0.073, 0.125, 0.68);
    if (choice === 0) {
      box(g, maple, 0, 0.658, 0, 1.1, 0.113, 0.68);
      for (const x of [-1, 1]) {
        box(g, oak, x * 0.448, 0.93, -0.082, 0.076, 0.634, 0.077);
        box(g, red, 0.297 * x, 1.301, 0, 0.745, 0.12, 0.787, -x * 0.368);
      }
      for (let j = 0; j < 11; j++) ball(g, gold, 0.351 * Math.sin(j), 0.738, 0.172 * Math.cos(j * 3), 0.037);
    } else {
      tube(g, done ? '#ddd6b7' : maple, 0, 0.638, 0, 0.536, 0.328, 0.151, 14);
      tube(g, done ? '#89dcf1' : gold, 0, 0.72, 0, 0.428, 0.432, 0.046, 14);
      if (!done) tube(g, '#e8ad48', 0.144, 0.807, -0.17, 0.189, 0.264, 0.29);
    }
    const bird = group(g, -0.199, 0.867, 0.081);
    bird.rotation.y = -0.54;
    ball(bird, '#9b643e', 0, 0.047, 0, 0.157, 0.141, 0.187, 1);
    ball(bird, linen, 0, 0.052, 0.08, 0.121, 0.121, 0.127, 1);
    ball(bird, oak, 0, 0.21, 0.058, 0.137, 0.136, 0.137, 1);
    for (const x of [-1, 1]) ball(bird, dark, x * 0.081, 0.232, 0.161, 0.022);
    tube(bird, gold, 0, 0.187, 0.214, 0.007, 0.057, 0.111, 5).rotation.x = PI / 2;
  } else if (i === 4) {
    table(choice === 1 ? 0.724 : 0.359, 1.3);
    const y = choice === 1 ? 0.792 : 0.443;
    box(g, blue, 0, y, 0, 1.13, 0.048, 0.552);
    for (const x of [-1, 0, 1]) cup(0.357 * x, y + 0.023, 0, [red, linen, gold][x + 1]);
    if (choice === 1)
      for (let k = 0; k < 4; k++) tube(g, maple, 0, y + 0.041 + k * 0.041, 0.233, 0.111, 0.111, 0.045);
  } else if (i === 5) {
    table(0.404, 0.855);
    box(g, oak, 0, 0.681, -0.287, 0.798, 0.548, 0.097);
    if (choice === 1) {
      for (const x of [-1, 1]) box(g, oak, 0.56 * x, 0.736, 0, 0.068, 1.473, 0.076);
      for (let j = -4; j <= 4; j++)
        box(g, j % 2 ? '#ed766c' : '#faaca0', j * 0.128, 1.18, 0, 0.144, 0.602, 0.1 + 0.092 * (j % 2));
      star(g, gold, 0, 1.185, 0.107, 0.16);
    } else {
      box(g, done ? '#f88470' : maple, 0, 0.494, 0, 0.812, 0.126, 0.563);
      star(g, gold, 0, 0.748, -0.216, 0.117);
    }
  } else if (i === 6) {
    const boat = group(g, 0, 0.174, 0);
    boat.rotation.y = -0.32;
    tube(boat, linen, 0, 0, 0, 0.712, 0.421, 0.319, 4).scale.z = 0.557;
    tube(boat, '#92cee2', 0, 0.05, 0, 0.602, 0.582, 0.058, 4).scale.z = 0.564;
    if (!done) {
      tube(boat, linen, 0, 0.308, 0, 0.008, 0.336, 0.488, 4).scale.z = 0.598;
    } else {
      rod(boat, oak, [0, 0.1, 0], [0, 1.112, 0], 0.025);
      if (choice === 1) ball(boat, leaf, 0.106, 0.663, 0, 0.209, 0.383, 0.049, 1, -0.51);
      else {
        tube(boat, '#6584c4', 0.138, 0.641, 0, 0.008, 0.387, 0.679, 3).scale.z = 0.255;
        star(boat, gold, 0.134, 0.558, 0.083, 0.127);
      }
    }
  } else {
    box(g, '#ca635d', 0, 0.027, 0, 1.89, 0.052, 1.095);
    for (let j = -4; j <= 4; j++) box(g, '#ffdda2', j * 0.216, 0.06, 0, 0.071, 0.016, 1.082);
    for (let j = -2; j <= 2; j++) box(g, linen, 0, 0.072, j * 0.222, 1.886, 0.008, 0.046);
    if (!done) sheet(0.27, 0.092, 0);
    else
      for (let j = 0; j < 3 + choice; j++)
        cup(-0.214 + (j % 2) * 0.564, 0.082, j < 2 ? -0.234 : 0.153, [leaf, gold, red, blue][j]);
    box(g, maple, -0.625, 0.262, -0.144, 0.433, 0.35, 0.464);
    ring(g, oak, -0.625, 0.445, -0.144, 0.202, 0.035);
  }
  return fuse(g);
}

// 在原来的街道上取景。临时调整角色站位，渲染后立即归位，居民日程和存档坐标不变。
let momentView = null;
function endMomentView() {
  if (!momentView) return;
  discard(momentView.root);
  momentView = null;
}
function showMoment(q, who, line, answers, choice = null, detail = false) {
  const m = moments[q.i],
    p = people[who];
  say(p, line, answers);
  const panel = $('.conversation');
  panel.classList.add('littleScene');
  if (detail) {
    $('.namepin').innerHTML = `<div>${q.name}</div>${blossom}`;
    panel.classList.add('observing');
  }
  panel.insertAdjacentHTML(
    'beforeend',
    `<div class="sceneHeading">${blossom}<span>${m.title}</span><small>${q.name}</small></div>`
  );
  const root = group(play.root, q.x, 0, q.z),
    gift = littleObject(q.i, choice);
  if (q.i === 0) daisyPlus(gift, state.life.moments[0]);
  gift.position.set(0, 0.052, 0.64);
  // 在桥上顺着木板站成一排，镜头从湖面向桥看。
  const yaw = q.key === 'lake' ? PI / 2 : 0;
  root.rotation.y = yaw;
  root.add(gift);
  const cosine = Math.cos(yaw),
    sine = Math.sin(yaw);
  const place = (x, z) => [q.x + cosine * x + sine * z, q.z - sine * x + cosine * z];
  // 把特写前方的屋顶移出镜头，下一帧仍沿用原有的遮挡和碰撞计算。
  const roofs = play.buildings.filter((o) => {
    const dx = o.position.x - q.x,
      dz = o.position.z - q.z;
    const side = cosine * dx - sine * dz,
      depth = dx * sine + dz * cosine;
    return depth > 0.28 && depth < 12.6 && Math.abs(side) < 5.94;
  });
  const folks = [-1, who];
  const other = m.pair.find((i) => i !== who);
  if (q.step === 2 && (!m.via || q.key === 'picnic') && !q.again) folks.push(other);
  const friend = companion()?.i;
  if (friend != null && !folks.includes(friend)) folks.push(friend);
  momentView = {
    q,
    who,
    root,
    gift,
    detail,
    choice,
    folks,
    place,
    yaw,
    roofs,
    cam: camera.clone(),
    start: time,
    panel,
  };
}
// 路过能看到故事的起因。小花只出现在还可以驻足的地方，拍照时收起。
function streetObject(i, site, record) {
  const root = littleObject(i, record?.choice ?? null);
  if (i === 0) daisyPlus(root, record);
  const [dx, dz, y, scale] =
    site.key === 'oven'
      ? [1.8, -0.45, 0.071, 1.24]
      : site.key === 'band'
        ? [-1.51, 0.78, 0.071, 0.96]
        : [
            [-1.53, -0.72, 0.06, 0.95],
            [-1.92, -0.51, 0.06, 0.94],
            [1.57, -0.57, 0.05, 0.91],
            [1.18, -1.04, 0.07, 1],
            [-1.67, -0.88, 0.051, 1],
            [2.01, -0.27, 0.08, 1],
            [0.86, -0.08, 0.27, 0.88],
            [1.674, -0.14, 0.07, 1],
          ][i];
  const x = site.x + dx,
    z = site.z + dz;
  const height = nativeBounds(root).max.y;
  const h = y + (height + (record ? 0.12 : 0.79)) * scale;
  const tag = document.createElement('button');
  tag.className = 'label streetMemento';
  tag.hidden = true;
  tag.dataset.act = 'life:touchMoment:' + i;
  tag.textContent =
    record?.talent != null
      ? handiwork[record.talent][3]
      : record
        ? moments[i].ends[record.choice][2]
        : moments[i].cue;
  el('labels').appendChild(tag);
  const flower = record ? null : fuse(petal(root, '#fff9da', 0, height + 0.51, 0, 0.236, 6, '#ffbc35'));
  root.position.set(x, y, z);
  root.scale.setScalar(scale);
  root.rotation.y = -0.17;
  play.root.add(root);
  return { root, record, site: site.key, tag, i, x, z, h, flower, height, kind: 'keepsake' };
}
function updateMomentArt(t) {
  if (mode !== 'town') return;
  const l = state.life,
    active = canStroll();
  const refs = (play.momentObjects ??= []);
  l.moments.forEach((r, i) => {
    const old = refs[i],
      step = r ? 2 : l.walk?.i === i ? l.walk.step : 0;
    const site = momentSite(i, step);
    if (old?.record !== r || old.site !== site.key) {
      discard(old?.root);
      old?.tag.remove();
      refs[i] = streetObject(i, site, r);
    }
    const { root, flower, height } = refs[i];
    if (i === 0) {
      windDaisy(root, t);
      if (momentView?.craft?.k === 3) windDaisy(momentView.gift, t * (0.25 + momentView.craft.step * 0.33));
      else if (!momentView?.craft) windDaisy(momentView?.gift, t);
    }
    root.visible = (!momentView || momentView.q.i !== i) && (!!r || (active && (!l.walk || l.walk.i === i)));
    if (flower && root.visible) {
      flower.visible = !photoSession && !momentView && distance(state, refs[i]) < 8;
      flower.position.y = height + 0.51 + 0.066 * Math.sin(t * 2.4 + i);
      flower.rotation.set(-0.52, 0.31, 0.24 * Math.sin(t * 1.5 + i));
    }
  });
}
// 不占用门牌、居民或农田的常规互动键。鼠标悬停才出现一句简短提示。
function pickLittleObject(x, y, unit) {
  for (const obj of play?.momentObjects || []) {
    if (!obj.root.visible || distance(state, obj) > 9) continue;
    const a = project(obj.x, 0, obj.z),
      b = project(obj.x, obj.h, obj.z);
    if (Math.abs(x - a.x) < Math.max(14, unit * 0.49) && y < a.y + 5 && y > b.y - 4) return obj;
  }
  return null;
}
function drawWorld(postcard = false) {
  if (mini?.game === 'fish' && mode === 'town') return drawAngler(mini);
  const s = momentView;
  if (!s || mode !== 'town') return renderer.render(scene, photoView() || camera);
  const { cam, q, folks, yaw, place } = s;
  const end = time - s.start,
    zoom = s.detail ? 1.04 : 1;
  const space = Math.max(140, s.panel.getBoundingClientRect().top);
  const h = postcard
    ? Math.max(folks.length === 4 ? 5.2 : 4.6, ((folks.length === 4 ? 7.8 : 6.9) * innerHeight) / innerWidth)
    : Math.max(
        (4.35 * innerHeight) / space,
        ((folks.length === 4 ? 7.9 : folks.length === 3 ? 6.28 : 5.07) * innerHeight) / innerWidth
      ) / zoom;
  const w = (h * innerWidth) / innerHeight;
  cam.left = -w * 0.5;
  cam.right = w * 0.5;
  cam.top = postcard ? h / 2 : ((h * space) / innerHeight) * 0.548;
  cam.bottom = cam.top - h;
  cam.updateProjectionMatrix();
  const cx = q.x * townUnit,
    cz = q.z * townUnit,
    cy = s.detail ? 0.92 : 1.11;
  cam.position.set(
    cx + 1.46 * Math.cos(yaw) + 18 * Math.sin(yaw),
    cy + 10.14,
    cz + 18 * Math.cos(yaw) - 1.46 * Math.sin(yaw)
  );
  cam.lookAt(cx, cy, cz);
  cam.updateMatrixWorld();
  const player = play.avatar,
    actors = [player, ...play.residents.map((e) => e.actor)];
  const hidden = [
    ...s.roofs,
    ...actors.map((a) => a.root),
    ...play.env.umbrellas.filter(Boolean),
    play.petModel?.root,
  ].filter(Boolean);
  const visible = hidden.map((o) => o.visible);
  const restore = [];
  try {
    hidden.forEach((o) => (o.visible = false));
    const marks =
      folks.length === 2
        ? [
            [-1.15, 0],
            [1.16, -0.09],
          ]
        : folks.length === 3
          ? [
              [-1.56, 0.05],
              [1.49, 0.08],
              [-0.19, -0.69],
            ]
          : [
              [-2.18, 0.1],
              [2.09, 0.01],
              [0.68, -0.63],
              [-0.78, -0.72],
            ];
    folks.forEach((i, n) => {
      const a = actors[i + 1],
        o = a.root,
        [x, z] = marks[n];
      restore.push([o, o.position.clone(), o.rotation.y]);
      o.visible = true;
      const [px, pz] = place(x, z);
      o.position.set(px, 0.068, pz);
      o.rotation.y = yaw + (n > 1 ? (x > 0 ? -0.28 : 0.31) : n === 0 ? 0.863 : -0.82);
      if (postcard) {
        o.rotation.y = yaw + 0.08 - 0.13 * x;
        a.animate(time, 0, n === 1 ? 0.82 : 0);
        a.eyes.scale.y = 1;
        a.eyes.position.y = 0;
      } else a.animate(time, 0, n === 1 && end < 1.14 ? 0.63 * Math.sin((PI * end) / 1.14) : 0);
      a.head.rotation.x -= postcard ? 0.24 : 0.095;
      if (s.detail) a.activity(n === 0 ? 'tend' : moments[q.i].gesture, time);
      else if (n === 1 && q.step === 2 && s.choice == null) a.activity(moments[q.i].gesture, time);
    });
    if (play.petModel) {
      const pet = play.petModel.root;
      restore.push([pet, pet.position.clone(), pet.rotation.y]);
      const [px, pz] = place(marks[0][0] - 0.17, 0.97);
      pet.position.set(px, 0.067, pz);
      pet.visible = true;
      pet.rotation.y = yaw + 0.76;
    }
    renderer.render(scene, cam);
  } finally {
    restore.forEach(([o, pos, yaw]) => {
      o.position.copy(pos);
      o.rotation.y = yaw;
    });
    hidden.forEach((o, i) => (o.visible = visible[i]));
  }
}
