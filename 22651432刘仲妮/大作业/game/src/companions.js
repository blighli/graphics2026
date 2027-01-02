// 同行只临时接管一位居民。结束时恢复该时刻的正常行程，地图使用同一份位置。
function companionVisit(i, e, minutes) {
  const b = companion(),
    guest = getVisitor() === i;
  if (!guest && b?.i !== i) return null;
  const outside = mode === 'town',
    held = outside && e.visit?.key === 'pal' && !e.visit?.inside;
  const anchor = mode === 'venue' ? 6 + home?.index : { room: 0, bakery: 4, lookout: 5 }[mode];
  const place = outside ? '镇上' : anchor != null ? destinations[anchor][0] : '朋友家';
  const activity = guest ? '来我家做客' : b.done ? '一起散步' : taskInfo[b.task][0];
  return {
    key: 'pal',
    anchor,
    x: held ? e.x : state.x,
    z: held ? e.z : state.z,
    status: guest ? '在我家' : '和我同行',
    inside: outside ? undefined : 'with',
    place,
    activity,
    speed: 0,
    moving: false,
    gesture: 'idle',
    angle: held ? e.visit.angle : 0,
  };
}
// 在人物身侧找一处可落脚的地方。转弯时沿之前走过的脚印绕开墙角和树干。
function idlePoint(nav, p, reach, side) {
  for (const offset of [0, 0.47, -0.47, 1.1, -1.1, 1.64, -1.64, 2.3, -2.3, 3.14]) {
    const q = { x: p.x + side * reach * Math.cos(offset), z: p.z + reach * Math.sin(offset) };
    if (!nav || nav.straight(p, q)) return q;
  }
  return { x: p.x, z: p.z };
}
function keepPace(o, p, nav, dt, reach, step, side, pose = false) {
  const route = (o.userData.follow ??= { points: [], last: { x: p.x, z: p.z }, rest: 0 });
  const a = o.position,
    drift = distance(p, route.last),
    dist = distance(a, p);
  if (!route.ready || dist > 7 * reach || drift > 5 * reach || pose) {
    const q = idlePoint(nav, p, reach, side);
    a.x = q.x;
    a.z = q.z;
    route.ready = true;
    route.points = [];
    route.last = { x: p.x, z: p.z };
    route.rest = 0;
    return 0;
  }
  if (drift > 0.12) {
    route.points.push({ x: p.x, z: p.z });
    route.last = { x: p.x, z: p.z };
    route.rest = 0;
  } else route.rest += dt;
  const pts = route.points;
  if (pts.length > 100) pts.splice(0, pts.length - 100);
  const clear = (q) => !nav || nav.straight(a, q);
  let dest;
  if (clear(p)) {
    pts.length = 0;
    if (dist > reach + 0.08) dest = p;
    else if (dist < reach * 0.75 && route.rest > 0.3) dest = idlePoint(nav, p, reach, side);
  } else {
    while (pts.length && distance(a, pts[0]) < 0.19) pts.shift();
    if (!pts.length || !clear(pts[0])) route.points = nav.path(a, p);
    dest = route.points[0];
  }
  if (!dest || !clear(dest)) return 0;
  const x = dest.x - a.x,
    z = dest.z - a.z,
    d = Math.hypot(x, z);
  if (d < 0.001) return 0;
  const delta = Math.min(
    step * dt * Math.min(1.7, 0.83 + Math.max(0, dist - reach) * 0.56),
    dest === p ? Math.max(0, d - reach) : d
  );
  a.x += (x * delta) / d;
  a.z += (z * delta) / d;
  if (delta > 0) turn(o, Math.atan2(x, z), dt);
  return delta / Math.max(0.001, dt);
}
function moveTownBuddy(nav, player, residents, dt, chat) {
  const b = companion();
  if (!b) return;
  const e = residents[b.i],
    v = e.visit;
  if (v.key !== 'pal' || chat) return;
  const o = e.actor.root;
  const speed = keepPace(
    o,
    player.position,
    nav,
    dt,
    1.76,
    travelSpeed(play.keys) / townUnit,
    1,
    !!photoSession
  );
  v.x = e.x = o.position.x;
  v.z = e.z = o.position.z;
  v.angle = o.rotation.y;
  v.speed = speed;
  v.moving = speed > 0.1;
}
function makePet(kind) {
  const root = group(null),
    body = group(root),
    head = group(body, 0, 0.54, 0.223),
    tail = group(body, 0, 0.3, -0.356),
    feet = [];
  const cat = kind === 0,
    dog = kind === 1,
    bunny = kind === 2;
  const fur = ['#e78c3b', '#bb6a39', '#fff3dd'][kind],
    milk = '#fff3d7',
    eye = '#332c29';
  ball(body, fur, 0, 0.309, 0, 0.267, 0.251, 0.434, 1);
  ball(body, milk, 0, 0.284, 0.188, 0.237, 0.221, 0.269, 1);
  for (const d of [-1, 1]) {
    const ear = group(head, d * 0.197, 0.186, 0);
    ear.rotation.z = d * (bunny ? -2.78 : dog ? -0.32 : -0.17);
    if (bunny) {
      ear.position.x = d * 0.303;
      ear.position.z = 0.026;
    }
    if (bunny) {
      ball(ear, fur, 0, 0.177, 0, 0.106, 0.277, 0.119, 1);
      ball(ear, '#f5a9a8', 0, 0.181, 0.052, 0.07, 0.21, 0.074, 1);
    } else {
      tube(ear, fur, 0, 0.077, 0, 0.018, dog ? 0.154 : 0.138, 0.273, 4);
      tube(ear, '#ffc1a4', 0, 0.083, 0.054, 0.009, 0.089, 0.172, 4);
    }
  }
  ball(head, fur, 0, 0, 0, 0.336, 0.298, 0.305, 1);
  if (cat) for (let j = -1; j <= 1; j++) box(head, '#aa532e', 0.075 * j, 0.204, 0.176, 0.035, 0.119, 0.06);
  for (const d of [-1, 1]) {
    ball(head, milk, d * 0.077, -0.087, 0.205, 0.145, 0.13, 0.11, 1);
    ball(head, eye, d * 0.144, 0.011, 0.273, 0.033, 0.051, 0.024, 1);
    ball(head, '#ffffff', d * 0.144 + 0.008, 0.031, 0.292, 0.008);
    ball(head, '#f19c85', d * 0.226, -0.054, 0.195, 0.044, 0.022, 0.037);
    if (cat)
      for (const k of [-1, 1])
        rod(head, '#6c452a', [d * 0.15, -0.075, 0.29], [d * 0.357, -0.086 + k * 0.052, 0.278], 0.007);
    for (const z of [-0.21, 0.219]) {
      const foot = group(root, d * 0.143, 0.14, z);
      ball(foot, milk, 0, -0.034, 0, 0.084, 0.114, 0.118, 0);
      feet.push(foot);
    }
  }
  ball(head, dog ? eye : '#965454', 0, -0.037, 0.315, 0.041, 0.031, 0.025);
  tube(body, '#269f91', 0, 0.362, 0.157, 0.269, 0.259, 0.075, 10);
  ball(body, '#ffcf55', 0, 0.308, 0.434, 0.065);
  if (bunny) ball(tail, milk, 0, 0.045, 0, 0.135, 0.15, 0.146, 1);
  else {
    rod(tail, fur, [0, 0, 0], [0.014, 0.202, -0.189], 0.075, 0.082);
    rod(tail, milk, [0.014, 0.202, -0.189], [0, 0.331, dog ? -0.078 : -0.294], 0.081, 0.048);
  }
  return {
    root,
    animate(t, run) {
      tail.rotation.z = Math.sin(t * (run ? 13 : 4)) * 0.55;
      body.position.y = Math.abs(Math.sin(t * 9)) * (run ? (bunny ? 0.165 : 0.052) : 0.008);
      head.rotation.z = 0.09 * Math.sin(t * 2);
      feet.forEach(
        (f, i) =>
          (f.position.y = 0.14 + (run ? 0.059 * Math.sin(t * 12 + (i === 1 || i === 2 ? 0 : PI)) : 0))
      );
    },
  };
}
function tickCompanions(t, dt) {
  const outdoor = mode === 'town',
    ctx = outdoor ? play : home;
  if (!ctx) return;
  const l = state.life,
    id = getVisitor() >= 0 ? getVisitor() : companion()?.i;
  const pet = l.pet?.kind;
  const p = ctx.actor?.root || play.player;
  const key = [id, pet, mode].join('/');
  if (ctx.lifeKey !== key || ctx.lifeOwner !== l) {
    discard(ctx.palModel?.root);
    discard(ctx.petModel?.root);
    ctx.palModel = null;
    ctx.petModel = null;
    ctx.lifeKey = key;
    ctx.lifeOwner = l;
    if (id != null && !outdoor && !(mode === 'guest' && ctx.ownerIndex === id)) {
      const a = (ctx.palModel = makeActor(people[id]));
      ctx.root.add(a.root);
      a.root.scale.setScalar(0.93 * p.scale.x);
    }
    if (pet != null) {
      const a = (ctx.petModel = makePet(pet));
      ctx.root.add(a.root);
      a.root.scale.setScalar(outdoor ? 1.11 / townUnit : p.scale.x * 1.09);
    }
  }
  const riding = mode === 'venue' && home.riding();
  if (ctx.palModel) {
    const a = ctx.palModel,
      o = a.root;
    o.visible = !riding || o.parent !== ctx.root;
    if (riding && o.visible) a.animate(t, 0, 0.45 * (1 + Math.sin(t * 3.4)));
    if (!riding) {
      o.position.y = p.position.y;
      const moving = keepPace(o, p.position, ctx.nav, dt, 1.58, 3.9, 1, !!photoSession);
      if (mode === 'room' || mode === 'guest')
        o.position.set(
          mode === 'guest' && ctx.host?.root.visible ? 0.36 : 1.78,
          0.068,
          mode === 'guest' ? 1.74 : 1.05
        );
      if (mode === 'lookout') o.position.set(0.76, 0.16, 4.34);
      if (moving < 0.05) o.rotation.y = -0.57;
      a.animate(t, moving > 0.05 ? 0.86 : 0, 0.32 * Math.max(0, Math.sin(t * 1.9)), t * 6);
    }
  }
  if (ctx.petModel) {
    const a = ctx.petModel,
      o = a.root;
    o.visible = !riding;
    if (!riding) {
      o.position.y = p.position.y;
      const moving = keepPace(
        o,
        p.position,
        ctx.nav,
        dt,
        outdoor ? 1.34 : 1,
        outdoor ? (travelSpeed(play.keys) * 1.23) / townUnit : 4,
        -1,
        !!photoSession
      );
      if (mode === 'room' || mode === 'guest') o.position.set(0.1, 0.06, 2.47);
      if (moving < 0.07) turn(o, 0.36 * Math.sin(t * 1.4), dt);
      a.animate(t, moving > 0.12);
    }
  }
  if (photoSession) posePhoto(ctx, t);
}
const petPictures = [];
function petPicture(i) {
  if (petPictures[i]) return petPictures[i];
  const stage = new T.Scene(),
    model = makePet(i),
    cam = new T.OrthographicCamera(-1.01, 1.01, 1.03, -0.56, 0.01, 30);
  const light = new T.DirectionalLight('#fff6d5', 2.36);
  light.position.set(-3, 7, 4);
  cam.position.set(2.4, 3, 7);
  cam.lookAt(0, 0.35, 0);
  stage.add(model.root, new T.HemisphereLight('#fffcef', '#ffdccb', 1.84), light);
  petPictures[i] = renderSticker(stage, cam, 252, 198);
  discard(model.root);
  return petPictures[i];
}
function pets() {
  const l = state.life,
    d = today(),
    p = l.pet;
  if (!p) {
    desk(
      '镇长的来信',
      `<div class="letterNote"><h3>致 ${escapeLife(state.actor.name)}</h3><p>${petEligible(state.minutes) ? '你在镇上已经住了两晚。小动物们也准备搬家了，选一只喜欢的伙伴吧！给它取好名字后，带它逛逛小镇吧。' : '等你住满两晚，我会带三只小动物来见你。第 3 天再来拆信，选一只和你一起回家吧。'}</p><b>小镇镇长　留</b></div>
   <div class="petGrid">${petTypes.map((s, i) => `<button data-act="life:pickPet:${i}" ${petEligible(state.minutes) ? '' : 'disabled'}><img src="${petPicture(i)}" alt="">${s}</button>`).join('')}</div>
   <div class="lifeRow">${lifeBack()}${!petEligible(state.minutes) ? lbtn('tomorrow', '快进到明早', 'sunny') : ''}</div>`,
      'pet'
    );
    return;
  }
  desk(
    '宠物小屋',
    `<div class="petIntro"><img src="${petPicture(p.kind)}"><h3>${escapeLife(p.name)} · ${petTypes[p.kind]}</h3><p>亲密度 ${p.love}　·　${p.love >= 6 ? '见到你就开心得直打转！' : '它正在等你叫它的名字。'}</p></div>
 <div class="lifeRow">${['喂食', '抚摸', '玩玩具'].map((s, i) => lbtn('care:' + i, l.care[i] === d.day ? '✓ ' + s : s, l.care[i] === d.day ? 'sub' : '')).join('')}</div><p class="note">每天每项照顾增加 1 点亲密度。宠物会跟着你逛小镇、进屋和拍照。</p><div class="lifeRow">${lifeBack()}${lbtn('snap', '一起拍张照', 'sunny')}</div>`,
    'pet'
  );
}
function pickPet(i) {
  if (!petEligible(state.minutes) || state.life.pet || !petTypes[i]) return;
  desk(
    '把' + petTypes[i] + '带回家',
    `<div class="petIntro"><img src="${petPicture(i)}"><p>每个存档能领养一只。给它取个名字吧！</p><input id="petName" aria-label="宠物名字" maxlength="10" placeholder="团子"></div><div class="lifeRow">${lifeBack('pet', '重新选择')}${lbtn('adopt:' + i, '确认领养')}</div>`,
    'pet'
  );
}
Object.assign(lifeActions, {
  pet: pets,
  pickPet,
  adopt: (v) => {
    if (!el('petName') || state.life.pet || !petEligible(state.minutes) || !petTypes[v]) return;
    const name = el('petName').value.trim().slice(0, 10) || '团子';
    state.life.pet = { kind: +v, name, love: 0 };
    noteLife(petTypes[v] + name + '今天搬进了我家。');
    save();
    pets();
  },
  care: (v) => {
    const l = state.life,
      d = today(),
      p = l.pet;
    if (!p || l.care[v] === d.day) return;
    l.care[v] = d.day;
    p.love++;
    save();
    pets();
    $('.petIntro p').textContent =
      p.name + ['把小碗舔得干干净净！', '舒服地眯起眼睛。', '把玩具又叼了回来！'][v] + ' 亲密度 ' + p.love;
  },
});

// 小镇周边的立体雨雪、花瓣、秋叶和庆典布置。固定粒子数，随镜头移动。
function makeAir(parent, weather, season) {
  const rain = weather === 2, snow = weather === 3;
  const mesh = shape3D(8,[weather,season]);
  const mat = unlit(rain ? '#a9dcff' : snow ? '#ffffff' :
    ['#ffbdcd','#fff1a8','#ee853b','#fcffff'][season]);
  mat.transparent = true;
  mat.opacity = rain ? .72 : .9;
  mat.depthWrite = false;
  const field = new T.Mesh(mesh,mat);
  field.frustumCulled = false;
  field.air = new Float32Array(3);
  parent.add(field);
  return {
    root: field,
    update(t,x,z) { field.air[0]=t; field.air[1]=x; field.air[2]=z; },
    dispose() {
      field.removeFromParent();
      freeGeometry.unregister(mesh);
      nativeScene(2,mesh.id);
      mat.dispose();
    },
  };
}
function umbrella(col) {
  const g = group(null);
  rod(g, '#805132', [0.59, 0.78, 0], [0.59, 2.59, 0], 0.036);
  tube(g, col, 0.11, 2.67, 0.01, 0.12, 1.05, 0.49, 10);
  for (let i = 0; i < 10; i++) {
    const a = (i * TAU) / 10;
    rod(g, '#fff0cb', [0.11, 2.96, 0], [0.11 + Math.sin(a) * 1.05, 2.43, Math.cos(a) * 1.05], 0.017);
  }
  ball(g, '#fff3c9', 0.11, 2.958, 0, 0.074);
  return fuse(g);
}
function buildYard(g) {
  // 在谷仓边扩建，鸡舍占用原来的草垛位置。
  const root = group(g, farmCenter.x, 0, farmCenter.z),
    tree = group(root, -7.42, 0, -7.92),
    hen = group(root, -4.37, 0, -7.19);
  tree.scale.setScalar(0.86);
  const sprinklers = group(root);
  for (const x of [-1, 1])
    for (const z of [-1, 1]) {
      const nozzle = group(sprinklers, x * 1.07, 0.027, z * 1.4);
      tube(nozzle, '#466c67', 0, 0.24, 0, 0.087, 0.124, 0.46);
      tube(nozzle, '#b4e3c8', 0, 0.514, 0, 0.19, 0.14, 0.15);
      tube(nozzle, '#539080', 0, 0.619, 0, 0.081, 0.191, 0.069);
    }
  fuse(sprinklers);
  const coop = group(hen, 0, 0, -1.03);
  box(coop, '#be5932', 0, 0.89, 0, 2.12, 1.37, 1.28);
  for (const d of [-1, 1]) {
    box(coop, '#4b9282', d * 0.598, 1.84, 0, 1.435, 0.144, 1.613, -0.49 * d);
    box(coop, '#ffd18a', d * 0.603, 1.782, 0.779, 1.446, 0.105, 0.113, -0.49 * d);
    box(coop, '#ffe299', d * 0.966, 0.89, 0.62, 0.105, 1.41, 0.1);
  }
  box(coop, '#74432c', 0, 0.776, 0.665, 0.924, 1.12, 0.11);
  box(coop, '#ffebb0', 0, 0.309, 0.773, 1.057, 0.102, 0.405);
  disc(coop, '#ffda91', 0, 1.633, 0.681, 0.241, 0.076);
  star(coop, '#b05928', 0, 1.633, 0.738, 0.17);
  fuse(coop);

  tube(tree, '#a46939', 0, 0.98, 0, 0.12, 0.23, 2.1, 7);
  for (let j = 0; j < 4; j++)
    ball(
      tree,
      ['#5ca954', '#8dc749', '#83bc46', '#9bca57'][j],
      Math.cos(j * 2.1) * 0.56,
      2.11 + j * 0.209,
      Math.sin(j * 2.1) * 0.52,
      1.04,
      0.944,
      1,
      1
    );
  const apples = group(tree);
  for (let i = 0; i < 9; i++) {
    const a = i * 2.39;
    ball(
      apples,
      '#eb5146',
      Math.sin(a) * 1.18,
      2.07 + (i % 3) * 0.37,
      Math.cos(a) * 1.18,
      0.183,
      0.185,
      0.17,
      1
    );
  }
  for (let i of [-1, 1]) box(hen, '#f1cb90', i * 1.255, 0.49, -0.55, 0.18, 0.96, 0.21);

  const birds = [-1, 1].map((d) => {
    const b = group(hen, d * 0.62, 0, 0.1);
    ball(b, '#fff5d0', 0, 0.37, 0, 0.324, 0.312, 0.422, 1);
    ball(b, '#ffefc0', 0, 0.667, 0.246, 0.226, 0.249, 0.214, 1);
    ball(b, '#f16246', 0, 0.918, 0.24, 0.075, 0.118, 0.161);
    ball(b, '#fcb044', 0, 0.648, 0.485, 0.104, 0.066, 0.102);
    for (const side of [-1, 1]) {
      ball(b, '#45342a', side * 0.106, 0.717, 0.422, 0.028);
      tube(b, '#ffbb4a', side * 0.105, 0.105, 0, 0.021, 0.031, 0.19);
    }
    return fuse(b);
  });
  return { tree, apples, hen, birds, sprinklers };
}
function festivalArch(parent, s) {
  const root = group(parent, 4.95, 0, -0.95),
    tone = ['#ed87a7', '#5466b7', '#da7131', '#59aaca'][s];
  for (const side of [-1, 1]) {
    const display = group(root, side * 3.41, 0, 0.43);
    if (s === 0) {
      tube(display, '#c87845', 0, 0.32, 0, 0.51, 0.38, 0.64);
      tube(display, '#ffc05e', 0, 0.6, 0, 0.54, 0.53, 0.106);
      for (let i = 0; i < 6; i++) {
        const y = 0.98 + 0.19 * Math.sin(3 * i + side);
        const x = 0.406 * Math.sin(2.39 * i),
          z = 0.364 * Math.cos(i * 2.39);
        rod(display, '#689637', [0, 0.47, 0], [x, y, z], 0.029);
        petal(display, ['#ffc4d9', '#ff829c', '#fff9e8'][i % 3], x, y, z, 0.27).rotation.x = -0.66;
      }
    } else if (s === 1) {
      for (let i = -1; i < 2; i++) {
        rod(display, '#926040', [0, 0.08, 0], [i * 0.4, 1.43 - 0.48 * Math.abs(i), 0], 0.031);
        star(display, i ? '#ffdb83' : '#fff1b5', i * 0.4, 1.43 - 0.48 * Math.abs(i), 0, 0.286);
      }
    } else if (s === 2) {
      for (let i = 0; i < 3; i++) {
        const pumpkin = group(display, (i - 1) * 0.41, i === 1 ? 0.874 : 0.349, i === 1 ? 0 : 0.18);
        for (let k = 0; k < 7; k++)
          ball(
            pumpkin,
            i === 1 ? '#ffbf47' : '#ed782d',
            0.24 * Math.cos(k * 0.9),
            0,
            0.24 * Math.sin(k * 0.9),
            0.214,
            0.325,
            0.213,
            1
          );
        tube(pumpkin, '#818731', 0, 0.34, 0, 0.055, 0.09, 0.18);
      }
    } else {
      ball(display, '#fffdf6', 0, 0.44, 0, 0.566, 0.509, 0.508, 2);
      ball(display, '#fffdf6', 0, 1.12, 0, 0.43, 0.416, 0.42, 2);
      tube(display, tone, 0, 0.836, 0, 0.355, 0.415, 0.143);
      box(display, tone, -0.128, 0.643, 0.44, 0.164, 0.394, 0.083, -0.2);
      tube(display, '#e7614c', 0, 1.487, 0, 0.113, 0.435, 0.366);
      ball(display, '#ffeed0', 0, 1.746, 0, 0.111);
      for (const q of [-1, 1]) {
        ball(display, '#3a4746', 0.157 * q, 1.227, 0.377, 0.046);
        rod(display, '#75492d', [0.35 * q, 0.613, 0], [0.76 * q, 0.94, 0], 0.042);
      }
      tube(display, '#ff8932', 0, 1.118, 0.492, 0.005, 0.105, 0.262, 6).rotation.x = 1.57;
    }
    const x = side * 2.98;
    tube(root, '#985334', x, 1.86, 0, 0.054, 0.078, 3.82);
    ball(root, '#ffdf77', x, 3.79, 0, 0.16);
    for (let j = 0; j < 3; j++) {
      const h = 2.85 - 0.7 * j;
      ball(root, j % 2 ? tone : '#fff0c3', x, h, 0, 0.29, 0.349, 0.29, 1);
      tube(root, '#c87d38', x, h - 0.37, 0, 0.065, 0.065, 0.11);
    }
  }
  for (let j = 0; j < 14; j++) {
    const x = -3 + (j * 6) / 14,
      h = 3.66 - 0.041 * (x * x * -1 + 9);
    rod(root, '#b7935e', [x, h, 0], [x + 0.44, 3.66 - 0.041 * (9 - (x + 0.44) ** 2), 0], 0.021);
    tube(
      root,
      j % 3 === 0 ? tone : j % 3 === 1 ? '#f7bb48' : '#fff4c3',
      x + 0.2,
      h - 0.19,
      0,
      0.186,
      0.005,
      0.353,
      4
    );
  }
  return fuse(root);
}
function tickClimate(t, dt) {
  if (mode !== 'town') return;
  const root = play.root,
    d = today(),
    l = state.life;
  const env = (play.env ??= { yard: buildYard(root), umbrellas: [] });
  const y = env.yard;
  y.sprinklers.visible = !!l.farmLevel[2];
  y.tree.visible = !!l.farmLevel[0];
  y.hen.visible = !!l.farmLevel[1];
  y.apples.visible = l.chores[0] !== d.day;
  y.birds.forEach((o, i) => {
    o.rotation.y = Math.sin(i + t * 1.41);
    o.position.z = 0.22 * Math.sin(t + i);
    o.rotation.x = Math.max(0, Math.sin(t * 3 + i)) * 0.32;
  });
  if (env.day !== d.day) {
    discard(env.fest);
    env.day = d.day;
    env.fest = d.feast ? festivalArch(root, d.season) : null;
  }
  const weather = d.weather + d.season * 4;
  if (weather !== env.last) {
    env.air?.dispose();
    env.air = makeAir(root, d.weather, d.season);
    env.last = weather;
  }
  env.air.update(t, state.x, state.z);
  for (let i = 0; i < people.length; i++) {
    const e = play.residents[i],
      show =
        d.wet &&
        e.actor.root.visible &&
        !photoSession &&
        distance(e, state) > 2.5 &&
        distance(e, state) < 18;
    if (show && !env.umbrellas[i]) {
      const u = (env.umbrellas[i] = umbrella(['#9776be', '#479879', '#4d9ab6', '#f6ac46'][e.info.group]));
      root.add(u);
    }
    const o = env.umbrellas[i];
    if (o) {
      o.visible = show;
      if (show) o.position.set(e.x, 0, e.z);
    }
  }
}
