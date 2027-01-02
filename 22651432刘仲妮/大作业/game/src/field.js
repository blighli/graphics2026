// 工具和动作都挂在本次游玩的角色上。只保存已经落地的结果，动作中断不会平白扣物品。
const field = { tool: 0, seed: 0, tray: false, aim: -1, job: null, todo: [], drag: null, ignored: 0 };
const toolsList = [
  ['松土', 'hoe'],
  ['种子', 'sprout'],
  ['浇水', 'water'],
  ['采收', 'basket'],
  ['钓竿', 'fish'],
  ['相机', 'camera'],
];
Object.assign(icons, {
  hoe: '<path d="m4 21 14-17M7 4l9 7 5 1-3 6L5 8Z" fill="#97c8b7"/>',
  basket: '<path d="M3 10h18l-3 10H6Z" fill="#ffd288"/><path d="m7 10 5-7 5 7M9 14v3m6-3v3"/>',
  build: '<path d="M3 11 12 3l9 8M5 10v10h14V10M9 20v-6h6v6"/><path d="M3 7V4h4"/>',
});
function renderBelt() {
  if (mode !== 'town') return;
  const f = field;
  if (f.owner !== state.life) {
    cancelField();
    Object.assign(f, { owner: state.life, tool: 0, tray: false, seed: 0, aim: -1 });
  }
  const items = toolsList.map(
    ([s, k], j) =>
      `<button class="tool ${f.tool === j + 1 ? 'on' : ''}" aria-pressed="${f.tool === j + 1}" data-act="life:tool:${j + 1}" title="${s} · ${j + 1}"><i>${j + 1}</i>${icon(k)}<b>${j === 1 && f.tool === 2 ? crops[f.seed].name : s}</b></button>`
  );
  const seeds = f.tray
    ? `<div id="pockets">${crops.map((c, j) => `<button data-act="life:pocket:${j}" class="${f.seed === j ? 'on' : ''}">${cropIcon(j)}<b>${c.name}</b></button>`).join('')}</div>`
    : '';
  el('tools').innerHTML =
    seeds +
    '<div id="belt">' +
    items.join('') +
    '<button class="tool buildTool" data-act="life:townBuild" title="一起建设 · G">' +
    icon('build') +
    '<b>共建</b></button></div>';
}
function selectTool(n) {
  n = +n;
  if (mode !== 'town' || !el('overlay').hidden) return;
  play.stop();
  const f = field;
  f.tray = false;
  f.aim = -1;
  if (n === 5 || n === 6) {
    holster();
    return n === 5 ? quickFish() : startCamera();
  }
  f.tool = n === 2 ? 2 : f.tool === n ? 0 : n;
  f.tray = n === 2;
  renderBelt();
  if (f.tool && !atFarm()) toast('按 M 点「农场」，到田间试试' + toolsList[f.tool - 1][0] + '吧。');
  else if (f.tool && !f.tray)
    toast(
      [
        null,
        '松过的土，下一次收成多一份。',
        '',
        '按住划过多块田，依次浇水。',
        '划过成熟的作物，连着收进篮子。',
      ][f.tool],
      1700
    );
}
function holster() {
  field.tool = 0;
  field.tray = false;
  field.aim = -1;
  renderBelt();
}
function cycleTool(amount) {
  selectTool(1 + (((field.tool || 1) - 1 + (amount > 0 ? 1 : 5)) % 6));
}
function fieldKey(k) {
  if (/^Digit[1-6]$/.test(k)) {
    selectTool(Number(k[5]));
    return true;
  }
  if (k === 'KeyG') {
    townBuild();
    return true;
  }
  return false;
}
Object.assign(lifeActions, {
  tool: selectTool,
  pocket: (i) => {
    const target = field.aim;
    Object.assign(field, { seed: +i, tool: 2, tray: false, aim: -1 });
    renderBelt();
    if (target >= 0) play.visit(play.plots[target]);
  },
});
function inHand(a, root, side = 1, offset = 0.485) {
  const loc = new T.Vector3(0, -offset, 0.04);
  return root.worldToLocal(a.arms[side].localToWorld(loc));
}
// 模型原点在握把上，手臂摆动时工具也跟着移动。
function toolModel(n, seed = 0) {
  const g = group(null),
    oak = '#ad6939',
    gold = '#ffbd59',
    blue = '#418db6',
    rim = '#ffedbb';
  if (n === 1) {
    rod(g, oak, [0, 0.175, -0.18], [0, -0.28, 0.59], 0.039);
    box(g, '#718496', 0, -0.375, 0.58, 0.39, 0.25, 0.062).rotation.x = 0.12;
    box(g, '#d4efed', 0, -0.497, 0.568, 0.394, 0.058, 0.058);
  } else if (n === 2) {
    box(g, rim, 0, -0.023, 0.09, 0.29, 0.38, 0.111);
    box(g, '#69a760', 0, 0.11, 0.09, 0.303, 0.073, 0.134);
    disc(g, crops[seed].color, 0, -0.071, 0.156, 0.085, 0.018);
  } else if (n === 3) {
    const k = group(g, 0, -0.116, 0.265);
    tube(k, blue, 0, 0, 0, 0.221, 0.265, 0.429, 12);
    tube(k, rim, 0, 0.127, 0, 0.239, 0.244, 0.062);
    tube(k, '#91edff', 0, 0.214, 0, 0.193, 0.194, 0.014);
    ring(k, blue, 0, 0.01, -0.258, 0.163, 0.031).rotation.y = PI / 2;
    rod(k, blue, [0, -0.112, 0.18], [0, 0.119, 0.57], 0.091, 0.043);
    rod(k, gold, [0, 0.112, 0.554], [0, 0.157, 0.627], 0.052, 0.118);
  } else if (n === 4) {
    tube(g, oak, 0, -0.278, 0, 0.325, 0.216, 0.284, 10);
    for (let i = 0; i < 3; i++)
      tube(
        g,
        i === 2 ? rim : gold,
        0,
        -0.357 + i * 0.091,
        0,
        0.265 + i * 0.035,
        0.255 + i * 0.035,
        0.038,
        10
      );
    ring(g, oak, 0, -0.172, 0, 0.197, 0.021);
  }
  return fuse(g);
}
function produce(i) {
  const g = group(null);
  if (i === 2) {
    petal(g, '#ffd740', 0, 0.16, 0, 0.28, 10, '#934932');
    rod(g, '#70ad5d', [0, -0.255, 0], [0, 0.148, 0], 0.032);
  } else if (i === 0) tube(g, '#fa8734', 0, 0, 0, 0.188, 0.028, 0.54, 9);
  else {
    for (let s = 0; s < (i === 4 ? 7 : 1); s++)
      ball(
        g,
        crops[i]?.color || '#e74232',
        i === 4 ? 0.11 * Math.cos(s * 0.9) : 0,
        0,
        i === 4 ? 0.11 * Math.sin(s * 0.9) : 0,
        i === 4 ? 0.163 : 0.21,
        i === 5 ? 0.321 : 0.219,
        i === 4 ? 0.163 : 0.19,
        1
      );
  }
  for (let s of [-1, 1]) ball(g, '#5aab52', 0.079 * s, 0.25, 0.016, 0.079, 0.159, 0.067, 1, -0.65 * s);
  return fuse(g);
}
function gripModel(kind, seed) {
  const f = field;
  if (f.grip && f.grip.parent !== play.root) {
    discard(f.grip);
    f.grip = null;
  }
  if (f.grip && f.item !== kind + ':' + seed) {
    discard(f.grip);
    f.grip = null;
  }
  if (!kind) return;
  if (!f.grip) {
    f.item = kind + ':' + seed;
    f.grip = toolModel(kind, seed);
    play.root.add(f.grip);
  }
  return f.grip;
}
function markPlot(i) {
  if (!play) return;
  if (i < 0) {
    if (field.marker) field.marker.visible = false;
    return;
  }
  if (!field.marker) {
    const g = group(play.root);
    for (const s of [-1, 1]) {
      box(g, '#fff4b6', s * 0.914, 0, 0, 0.065, 0.045, 1.855);
      box(g, '#fff4b6', 0, 0, s * 0.914, 1.855, 0.045, 0.065);
    }
    field.marker = fuse(g);
  }
  field.marker.visible = true;
  field.marker.position.set(gardens[i].x, 0.174, gardens[i].z);
}
function cancelField() {
  const f = field;
  if (f.job) discard(f.job.fx);
  if (f.grip) f.grip.visible = false;
  f.job = null;
  f.todo = [];
  f.drag = null;
  if (f.rest) {
    f.rest.seat?.(0);
    f.rest = null;
  }
}
function busyPlot(i) {
  if (!field.job || !field.job.plot) return false;
  if (i !== field.job.i && !field.todo.includes(i)) field.todo.push(i);
  return true;
}
function seedable(i, kind){
  return nativeField(plotState(state.plots[i]).stage,!!state.life.tilled[i],kind);
}
function nextPlot(list) {
  const order = list.filter((i) => seedable(i, field.tool));
  if (!order.length && list.length) floatText('这几块田现在不需要' + toolsList[field.tool - 1][0]);
  if (!order.length) return;
  const first = order.shift();
  play.visit(play.plots[first]);
  field.todo = order;
}
function startPlot(i) {
  const p = state.plots[i],
    s = plotState(p),
    f = field;
  const kind = f.tool || (s.stage === 0 ? 2 : s.stage === 1 ? 3 : 4);
  if (!seedable(i, kind)) {
    const message =
      s.stage === 0
        ? state.life.tilled[i]
          ? '土松好了，按 2 播种吧。'
          : '这块地还空着，按 2 播种吧。'
        : s.stage === 1
          ? '种子在等水，按 3 拿出水壶。'
          : s.stage === 4
            ? '长好了！按 4 拿篮子采收。'
            : crops[p.crop].name + '还要 ' + s.left + ' 秒成熟。';
    toast(message, 1500);
    return;
  }
  if (!p && kind === 2 && (!f.tool || f.tray)) {
    f.aim = i;
    f.tool = 2;
    f.tray = true;
    renderBelt();
    return;
  }
  const fx = group(play.root),
    seed = p?.crop ?? f.seed;
  const drops = Array.from({ length: kind === 3 ? 22 : 10 }, (_, j) =>
    ball(
      fx,
      kind === 3 ? (j % 2 ? '#84e6ff' : '#e5ffff') : kind === 2 ? '#ffdd76' : '#be8354',
      0,
      0,
      0,
      0.05,
      0.073,
      0.05
    )
  );
  const prize = kind === 4 ? produce(seed) : null;
  if (prize) fx.add(prize);
  f.job = {
    i,
    plot: gardens[i],
    kind,
    seed,
    fx,
    drops,
    prize,
    t: 0,
    duration: [0, 0.81, 0.72, 1.03, 1.18][kind],
  };
}
function applyPlot(job) {
  const { i, kind, seed } = job,
    l = state.life;
  if (!seedable(i, kind)) return;
  if (kind === 1) l.tilled[i] = 1;
  if (kind === 2) state.plots[i] = { crop: seed, water: today().wet || l.farmLevel[2] ? Date.now() : 0 };
  if (kind === 3) state.plots[i].water = Date.now();
  if (kind === 2) learn(l.guide, 'plant', i);
  if (state.plots[i]?.water && (kind === 2 || kind === 3)) learn(l.guide, 'water', i);
  if (kind === 4) {
    const total = bringIn(i);
    sharedMoment('farm');
    floatText('+' + total + ' ' + crops[seed].name);
  }
  if (kind !== 4)
    floatText(
      kind === 1
        ? '松土 · 收获 +1'
        : kind === 2
          ? state.plots[i].water
            ? '播种 · 已浇水'
            : '已播种 · 按 3 浇水'
          : '浇好啦'
    );
  chime([0, 316, 534, 705, 925][kind]);
  save();
  play.updatePlants();
}
function floatText(line) {
  const tag = document.createElement('span');
  tag.textContent = line;
  el('popLife').replaceChildren(tag);
  setTimeout(() => tag.remove(), 1550);
}
function tickField(t, dt) {
  const f = field;
  if (f.grip) f.grip.visible = false;
  if (mode !== 'town') return;
  const active = el('overlay').hidden;
  if (f.marker && !active) f.marker.visible = false;
  if (!active) return;
  const job = f.job,
    a = play.avatar,
    kind = job?.kind || f.tool;
  if (f.earth?.key !== state.life.tilled.join('') || !f.earth) {
    discard(f.earth?.g);
    const g = group(play.root);
    state.life.tilled.forEach((v, i) => {
      if (v)
        for (let j = -1; j <= 1; j++)
          tube(g, '#ca9259', gardens[i].x + j * 0.44, 0.17, gardens[i].z, 0.12, 0.14, 0.11, 6).scale.z =
            0.689;
    });
    if (g.children.length) fuse(g);
    f.earth = { g, key: state.life.tilled.join('') };
  }
  if (!kind || f.rest) return;
  if (a.prop) a.prop.visible = false;
  const p = job ? Math.min(1, (job.t += dt) / job.duration) : 0;
  const press = Math.sin(PI * p),
    down = press * press,
    held = gripModel(kind, job?.seed ?? f.seed);
  a.arms[1].rotation.x = -0.68 - down * (kind === 1 ? 0.021 : 0.68);
  a.arms[1].rotation.z = 0.22 - 0.27 * press;
  if (job) {
    a.body.position.y -= down * (kind === 2 || kind === 4 ? 0.295 : 0.133);
    a.body.rotation.x += 0.28 * press;
    a.head.rotation.x += 0.37 * press;
    for (const leg of a.legs) leg.rotation.x -= 0.68 * down;
    if (kind === 1) a.arms[1].rotation.x -= 1.43 * Math.sin(2 * PI * Math.min(0.5, p)) ** 2;
    if (kind === 4) a.arms[1].rotation.x -= 1.16 * Math.sin(Math.PI * clamp((p - 0.44) * 2, 0, 1));
  }
  held.visible = true;
  held.position.copy(inHand(a, play.root));
  held.rotation.order = 'YXZ';
  held.rotation.y = a.root.rotation.y;
  held.rotation.x =
    kind === 3 ? 0.89 * down : kind === 2 ? 1.89 * down : kind === 1 ? -0.59 + 0.7 * press : 0;
  if (!job) return;
  if (p > 0.48 && !job.hit) {
    job.hit = true;
    applyPlot(job);
  }
  const start =
    kind === 3 ? play.root.worldToLocal(held.localToWorld(new T.Vector3(0, 0.04, 0.88))) : held.position;
  const q = job.plot;
  job.drops.forEach((o, j) => {
    const u = (p - 0.16 - (j / job.drops.length) * 0.404) / 0.35;
    o.visible = u >= 0 && u <= 1;
    if (!o.visible) return;
    const radius = 0.175 + (j % 7) * 0.069;
    const x = q.x + Math.sin(j * 2.4) * radius,
      z = q.z + Math.cos(j * 2.4) * radius;
    const dirt = kind === 1 || kind === 4;
    o.position.set(
      dirt ? q.x + (x - q.x) * u : start.x + (x - start.x) * u,
      (dirt ? 0.16 : start.y) * (1 - u) + 0.17 * u + Math.sin(PI * u) * (dirt ? 0.45 : 0.18),
      dirt ? q.z + (z - q.z) * u : start.z + (z - start.z) * u
    );
  });
  if (job.prize) {
    const u = clamp((p - 0.38) * 2.35, 0, 1);
    job.prize.visible = p > 0.38;
    job.prize.position.set(
      q.x + u * (held.position.x - q.x),
      0.18 + (held.position.y - 0.38) * u + Math.sin(PI * u) * 1.72,
      q.z + u * (held.position.z - q.z)
    );
    job.prize.rotation.z = 2 * PI * u;
    job.prize.scale.setScalar(Math.min(1.3, (1 - p) * 7));
  }
  if (p >= 1) {
    const list = f.todo;
    cancelField();
    nextPlot(list);
  }
}
// 拖动一笔选田，沿划过顺序串联寻路和动作。点一下仍然走普通交互。
function trailIndex(e) {
  const p = groundPoint(e.clientX, e.clientY, townUnit);
  return p
    ? gardens.findIndex((g) => Math.abs(g.x - p.x) < 0.97 && Math.abs(g.z - p.z + 0.135) < 0.935)
    : -1;
}
el('world').addEventListener('pointerdown', (e) => {
  field.ignored = 0;
  if (!el('overlay').hidden || mode !== 'town' || !atFarm() || !field.tool || field.job || e.button !== 0)
    return;
  const i = trailIndex(e);
  if (i < 0) return;
  field.drag = { id: e.pointerId, list: [i] };
  el('world').setPointerCapture(e.pointerId);
});
el('world').addEventListener('pointermove', (e) => {
  const d = field.drag;
  if (!d || e.pointerId !== d.id) return;
  const i = trailIndex(e);
  if (i >= 0 && !d.list.includes(i)) {
    d.list.push(i);
    floatText('划过 ' + d.list.length + ' 块田');
  }
});
el('world').addEventListener('pointerup', (e) => {
  const d = field.drag;
  field.drag = null;
  if (!d || d.list.length <= 1 || e.pointerId !== d.id) return;
  field.ignored = performance.now() + 450;
  field.tray = false;
  play.stop();
  renderBelt();
  nextPlot(d.list);
});
el('world').addEventListener('pointercancel', () => (field.drag = null));
function consumeTrail(e) {
  return performance.now() < field.ignored;
}
