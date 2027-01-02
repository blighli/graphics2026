// 钓竿、拟饵、鱼和波纹都在原场景中。近景镜头不改变玩家存档坐标。
function quickFish() {
  if (fishingPlace() < 0) fishingMenu();
  else beginAngling();
}
function linePart(o, p, q) {
  const d = q.clone().sub(p);
  o.position.copy(p).lerp(q, 0.5);
  o.scale.y = Math.max(0.001, d.length());
  if (d.lengthSq() > 0.00001) o.quaternion.setFromUnitVectors(new T.Vector3(0, 1, 0), d.normalize());
}
function beginAngling() {
  const site = fishingPlace();
  if (site < 0) return fishingMenu();
  closeDialog();
  play.stop();
  holster();
  const candidates = catchPool(site, today()),
    fish = candidates[Math.floor(Math.random() * candidates.length)];
  const g = group(play.root),
    bob = group(g),
    catchModel = group(g),
    col = fishColors[fish];
  ball(bob, '#f65439', 0, 0.085, 0, 0.116, 0.132, 0.116, 1);
  tube(bob, '#fff7cf', 0, 0.054, 0, 0.123, 0.117, 0.065);
  tube(bob, '#8c4626', 0, 0.24, 0, 0.025, 0.025, 0.13);
  ball(bob, '#fff1a5', 0, 0.306, 0, 0.043);
  ball(catchModel, col, 0, 0, 0, 0.46, 0.236, 0.147, 1);
  ball(catchModel, '#ffeac9', 0.029, -0.09, 0, 0.361, 0.17, 0.135, 1);
  rod(catchModel, col, [-0.35, 0, 0], [-0.62, 0.15, 0], 0.04, 0.126);
  rod(catchModel, col, [-0.35, 0, 0], [-0.62, -0.13, 0], 0.04, 0.117);
  rod(catchModel, col, [0, 0.17, 0], [-0.16, 0.325, 0], 0.12, 0.023);
  for (const sign of [-1, 1]) {
    ball(catchModel, '#213e43', 0.28, 0.047, 0.117 * sign, 0.04);
    ball(catchModel, '#fffafa', 0.293, 0.061, 0.148 * sign, 0.014);
    ball(catchModel, col, -0.07, -0.03, 0.139 * sign, 0.137, 0.054, 0.032, 0, 0.49);
    for (let k = 0; k < 3; k++) ball(catchModel, '#ffec9c', 0.083 - k * 0.136, 0.101, 0.118 * sign, 0.029);
  }
  fuse(catchModel);
  fuse(bob);
  const pool = Array.from({ length: 3 }, () => {
    const obj = ring(g, '#dafff1', 0, 0, 0, 0.45, 0.013);
    obj.rotation.x = -PI / 2;
    return obj;
  });
  const parts = [
    ['#635139', 0.05],
    ['#ec9547', 0.035],
    ['#ffe0a1', 0.027],
    ['#55584b', 0.022],
    ...Array(9).fill(['#fffce5', 0.01]),
  ].map(([c, r]) => tube(g, c, 0, 0, 0, r * 0.86, r, 1, 6));
  const splash = Array.from({ length: 10 }, () => ball(g, '#d9fffd', 0, 0, 0, 0.036, 0.06, 0.036));
  dialog(
    '水边时光',
    `<div id="anglerCue"></div><div class="reelCtrl"><div id="fishGauge"><i></i><b></b></div><div id="reelFill"><i></i></div><button id="castKey"></button><div id="fishResult"></div></div>`,
    'angler',
    'fish'
  );
  const m = (mini = {
    game: 'fish',
    site,
    fish,
    time: 0,
    phase: 'aim',
    start: 0,
    progress: 0,
    power: 0,
    alarm: 0,
    cam: camera.clone(),
    root: g,
    bob,
    catchModel,
    pool,
    parts,
    splash,
    sign: site ? -1 : 1,
    x: site ? 3.34 : 0.53,
    z: site ? 14.57 : -45.6,
    water: site ? -0.19 : 0.053,
    btn: el('castKey'),
    cue: el('anglerCue'),
    gauge: el('fishGauge'),
    fill: el('reelFill'),
  });
  m.btn.onpointerdown = (e) => {
    if (e.button !== 0) return;
    e.preventDefault();
    m.btn.setPointerCapture(e.pointerId);
    anglerPress();
  };
  m.btn.onpointerup = m.btn.onpointercancel = () => anglerRelease();
  anglerPhase(m, 'aim');
  tickAngler(m, 0);
}
function anglerPhase(m, phase) {
  m.start = m.time;
  m.phase = phase;
  const hints = {
    aim: ['按住蓄力，松开抛竿', '按住抛竿'],
    charge: ['越接近右端，抛得越远', '松开抛竿'],
    fly: ['扑通……', '鱼线飞出去啦'],
    wait: ['看着浮漂，沉下去再提竿', '等待咬钩'],
    bite: ['咬钩了！快提竿！', '提竿！'],
    reel: ['按住收线，松开卸力 · 保持在绿色内', '按住收线'],
  };
  m.cue.textContent = hints[phase][0];
  m.cue.classList.toggle('reelTip', phase === 'reel');
  m.btn.innerHTML = hints[phase][1] + ' <small>空格</small>';
  m.btn.classList.toggle('urgent', phase === 'bite');
  m.gauge.hidden = !['charge', 'reel'].includes(phase);
  m.gauge.classList.toggle('charged', phase === 'charge');
  m.fill.hidden = phase !== 'reel';
  if (guiding(state.life.guide, 'fish')) {
    const lesson = {
      aim: ['抛竿 · 1/3', '按住下方按钮或空格蓄力，松开就能抛竿。'],
      charge: ['抛竿 · 1/3', '指针越靠右，鱼线抛得越远。现在松开试试。'],
      fly: ['等鱼 · 2/3', '留意水面上红白色的浮漂。'],
      wait: ['等鱼 · 2/3', '先别按，等浮漂沉下水。'],
      bite: ['提竿 · 2/3', '浮漂沉下去了！点「提竿」或按空格。教学时鱼儿会等你。'],
      reel: ['收线 · 3/3', '按住向右，松开向左。让指针留在绿色里，直到下方进度条填满。'],
    }[phase];
    teach('fish', ...lesson, phase === 'wait' || phase === 'fly' ? '' : '#castKey');
  }
}
function anglerPress() {
  const m = mini;
  if (m?.game !== 'fish') return;
  if (m.phase === 'aim') {
    m.down = true;
    anglerPhase(m, 'charge');
  } else if (m.phase === 'bite') {
    m.power = 0.38;
    m.down = true;
    anglerPhase(m, 'reel');
    chime(680);
  } else if (m.phase === 'reel') m.down = true;
}
function anglerRelease() {
  const m = mini;
  if (m?.game !== 'fish') return;
  m.down = false;
  if (m.phase === 'charge') {
    m.range = 3.45 + 2.67 * m.power;
    m.wait = 1.25 + Math.random() * 1.34;
    anglerPhase(m, 'fly');
    chime(391, 510);
  }
}
function tickAngler(m, dt) {
  const elapsed = m.time - m.start;
  if (m.phase === 'charge') m.power = 0.5 - 0.5 * Math.cos(elapsed * 2.94);
  if (m.phase === 'fly' && elapsed > 0.72) {
    anglerPhase(m, 'wait');
    chime(258, 317);
  }
  if (m.phase === 'wait' && elapsed >= m.wait) {
    anglerPhase(m, 'bite');
    chime(654, 825);
  } else if (m.phase === 'bite' && elapsed > 2.35 && !guiding(state.life.guide, 'fish'))
    return landFish(m, false, '鱼把饵叼走了，等浮漂下沉就点提竿吧。');
  if (m.phase === 'reel') {
    const result=nativeReel(m.power,m.alarm,m.progress,elapsed,dt,m.fish,
                          m.down,guiding(state.life.guide,'fish'),!!companion());
    const [power,alarm,progress,ok,lost]=result;
    Object.assign(m,{power,alarm,progress});
    if(lost)
      return landFish(m, false, m.power > 0.5 ? '线绷得太紧啦，下一次记得松一松。' : '线松了，鱼儿游走了。');
    const hint = ok ? '保持住！鱼儿正游向你' : m.power > 0.76 ? '松开！给它一点儿余地' : '按住，慢慢收线';
    if (m.cue.textContent !== hint) m.cue.textContent = hint;
    m.fill.firstElementChild.style.width = 100 * m.progress + '%';
    if (m.progress >= 1) return landFish(m, true);
  }
  if (!m.gauge.hidden) m.gauge.lastElementChild.style.left = m.power * 100 + '%';
}
function landFish(m, win, reason) {
  clearLesson();
  const j = m.fish,
    l = state.life;
  m.phase = win ? 'win' : 'lost';
  m.start = m.time;
  m.down = false;
  m.btn.hidden = m.gauge.hidden = m.fill.hidden = true;
  if (win) {
    const cm = 10 + Math.floor(Math.random() * 29) + j * 2;
    learn(l.guide, 'fish');
    l.catches[j]++;
    l.fish[j]++;
    l.best[j] = Math.max(cm, l.best[j]);
    reason =
      (l.catches[j] === 1 ? '第一次遇见它！已收录到图鉴。' : '最长纪录 ' + l.best[j] + ' 厘米。') +
      sharedMoment('fish');
    m.cue.textContent = fishNames[j] + '  ·  ' + cm + ' 厘米';
    save();
    chime(754, 960);
  } else m.cue.textContent = '鱼儿溜走了';
  el('fishResult').innerHTML =
    `<p>${reason}</p><div class="lifeRow">${lbtn('fishing', '再来一竿')}${lbtn('fishBook', '图鉴', 'sub')}${win ? lbtn('release:' + j, '放生这条', 'sub') : lifeBack('fish', '换个地方')}</div>`;
}
function drawAngler(m) {
  const { cam, x, z, sign: s, time: t, phase: phase, water: y } = m;
  const elapsed = t - m.start,
    won = phase === 'win',
    reel = phase === 'reel',
    bite = phase === 'bite',
    fly = phase === 'fly';
  const f = fly ? Math.min(1, elapsed / 0.72) : 1,
    lift = won ? Math.min(1, elapsed / 0.64) : 0;
  const size = Math.max(5.98, (9.35 * innerHeight) / innerWidth) * townUnit,
    w = (size * innerWidth) / innerHeight;
  cam.left = -w / 2;
  cam.right = w / 2;
  cam.top = size / 2;
  cam.bottom = -size / 2;
  cam.zoom = 1;
  cam.updateProjectionMatrix();
  const cx = (x + s * (2.55 - lift * 1.63)) * townUnit,
    cz = z * townUnit;
  cam.position.set(cx, 10.85, cz + 16);
  cam.lookAt(cx, 0.52, cz);
  cam.updateMatrixWorld();
  const a = play.avatar,
    friend = play.residents[companion()?.i]?.actor;
  const hidden = [
    ...play.residents.map((e) => e.actor.root),
    ...play.env.umbrellas.filter(Boolean),
    play.petModel?.root,
    play.momentObjects?.[6]?.root,
  ].filter(Boolean);
  const shown = hidden.map((o) => o.visible);
  const reset = [];
  try {
    hidden.forEach((o) => (o.visible = false));
    for (const who of [a, friend].filter(Boolean)) {
      const r = who.root;
      reset.push([r, r.position.clone(), r.rotation.y]);
      r.visible = true;
      r.position.set(x - (who === a ? 0 : s * 1.23), m.site ? 0.125 : 0.077, z - (who === a ? 0 : 1.35));
      r.rotation.y = s * (won ? 0.62 : 1.24);
      who.animate(time, 0);
      if (who.prop) who.prop.visible = false;
      if (who !== a) who.activity(won || bite ? 'wave' : 'look', time);
    }
    const heave = phase === 'charge' ? m.power : fly ? m.power * Math.max(0, 1 - f * 4) : 0;
    a.arms[1].rotation.x = -1.32 - heave * 0.76 - (reel ? m.power * 0.57 : lift * 0.64);
    a.arms[0].rotation.x = -1.03 - (reel ? 0.22 * Math.sin(t * 9) : 0);
    if (m.site) {
      const rx = a.arms[0].rotation.x;
      a.arms[0].rotation.x = a.arms[1].rotation.x;
      a.arms[1].rotation.x = rx;
    }
    a.head.rotation.y -= s * 0.36;
    const start = inHand(a, m.root, m.site ? 0 : 1),
      tip = start.clone();
    const angle = 0.4 + 1.28 * heave + (reel ? 0.62 * m.power : 0.14) + lift * 0.53;
    for (let i = 0; i < 4; i++) {
      const bend = angle - i * (reel ? 0.07 + 0.16 * m.power : 0.056);
      const p = tip.clone();
      tip.x += s * 0.57 * Math.cos(bend);
      tip.y += 0.57 * Math.sin(bend);
      tip.z += 0.012;
      linePart(m.parts[i], p, tip);
    }
    const end = new T.Vector3(
      x + s * ((m.range || 4) * (1 - 0.443 * m.progress) + (reel ? 0.195 * Math.sin(t * 4) : 0)),
      y + (bite ? -0.115 : 0.068) + 0.046 * Math.sin(t * (bite ? 14 : 4)),
      z + 0.34 + (reel ? 0.63 * Math.sin(t * 3) : 0)
    );
    const hold = tip.clone();
    hold.y -= 0.63;
    if (fly || !m.range) {
      end.lerp(hold, fly ? 1 - f : 1);
      if (fly) end.y += Math.sin(f * PI) * 1.35;
    }
    if (won) end.lerp(new T.Vector3(x + s * 1.46, 1.48, z + 0.3), lift);
    m.bob.position.copy(end);
    m.bob.rotation.z = 0.16 * Math.sin(t * 3);
    m.bob.visible = !won;
    for (let i = 0, p = tip; i < 9; i++) {
      const k = (i + 1) / 9,
        q = tip.clone().lerp(end, k);
      q.y -= Math.sin(PI * k) * (reel ? 0.038 : 0.13);
      linePart(m.parts[i + 4], p, q);
      p = q;
    }
    m.catchModel.visible = won || reel || bite;
    m.catchModel.position.copy(end);
    m.catchModel.position.y += won ? -0.15 : -0.239 + 0.09 * Math.cos(t * 7);
    m.catchModel.rotation.set(
      0,
      s > 0 ? 0 : PI,
      won ? 1.26 + 0.19 * Math.cos(t * 13) : 0.2 * Math.sin(t * 9)
    );
    m.pool.forEach((o, j) => {
      o.visible = ['wait', 'reel', 'bite'].includes(phase);
      o.position.set(end.x, y + j * 0.003, end.z);
      o.scale.setScalar(0.145 + ((t * (bite ? 1.72 : 1) + j * 0.421) % 1.27));
    });
    m.splash.forEach((o, j) => {
      o.visible = (bite || reel || won || (phase === 'wait' && elapsed < 0.46)) && lift < 0.84;
      const k = (elapsed * 1.84 + j * 0.137) % 1;
      o.position.set(
        end.x + Math.cos(j * 2.42) * k * 0.91,
        y + 1.7 * k * (1 - k),
        end.z + Math.sin(j * 2.42) * k * 0.91
      );
    });
    renderer.render(scene, cam);
  } finally {
    reset.forEach(([r, p, angle]) => {
      r.position.copy(p);
      r.rotation.y = angle;
    });
    hidden.forEach((o, i) => (o.visible = shown[i]));
  }
}
