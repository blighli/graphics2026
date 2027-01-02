// 共建直接改造已有街角，沿用原模型的占地、寻路和入口。建成日用于下一天起更新居民的日程。
const projects = [
  [
    'flowers',
    '蜜蜂花廊',
    5,
    4,
    -1,
    0,
    '路过的人常问，能把这里的阳光带一份回家吗？我想种一排向日葵。',
    '采一枝向日葵',
    '照顾花廊',
    'tend',
  ],
  [
    'telescope',
    '月亮星轨仪',
    1,
    8,
    2,
    1,
    '我想拿鱼鳞做一片会变色的星图。白天看太阳，天黑以后就看星星。',
    '观测星星，记下星轨',
    '转动星轨仪',
    'look',
  ],
  [
    'picnic',
    '共享野餐棚',
    11,
    8,
    0,
    2,
    '下次野餐就算下雨，也不用把盘子端着跑了。留两份田里的收成好吗？',
    '领一份今日点心',
    '分发野餐点心',
    'wave',
  ],
  [
    'books',
    '飞鸟换书屋',
    4,
    10,
    0,
    3,
    '有人在旧书里夹了一根羽毛。不如让送信的鸟儿也住进来。',
    '读一封树梢来信',
    '整理鸟儿衔来的信',
    'read',
  ],
  [
    'prints',
    '河风相片墙',
    13,
    10,
    4,
    1,
    '你拍下的那一刻，河边的风也应该看看。给我一张照片就好，你的底片还归你。',
    '展出最近拍的照片',
    '擦亮画展的相框',
    'write',
  ],
  [
    'show',
    '萤火乐台',
    15,
    14,
    3,
    1,
    '演出散场后灯都关了。我想让舞台多亮一会儿，等最后一个人跳完。',
    '登台跳一小段舞',
    '带大家跳萤火舞',
    'music',
  ],
].map(([key, title, host, cost, g, n, wish, action, task, pose], i) => ({
  i,
  key,
  title,
  host,
  cost,
  g,
  n,
  wish,
  action,
  task,
  pose,
  place: streetCorners.find((c) => c.key === key),
}));
const byHost = new Map(projects.map((p) => [p.host, p]));
function projectPlan(plan, i, minutes) {
  const p = byHost.get(i),
    day = p && state.life.commons[p.i];
  if (!day || day >= 1 + Math.floor(minutes / 1440)) return plan;
  // 每人仅改变一个驻足点。前一站和下一站仍由原来的路径规划器连接。
  const index = p.i === 1 || p.i === 5 ? 5 : p.i === 2 ? 3 : 4;
  const stops = plan.slice();
  stops[index] = {
    ...plan[index],
    key: p.key,
    place: p.title,
    x: p.place.x,
    z: p.place.z,
    inside: null,
    activity: p.task,
    gesture: p.pose,
  };
  return stops;
}
function requestFor(p) {
  const l = state.life;
  const stock = p.g === 4 ? l.photos.length : p.g < 0 ? 0 : goods()[p.g][1].reduce((a, b) => a + b, 0);
  const enough = stock >= p.n && l.leaves >= p.cost;
  const noun = ['任意作物', '', '任意鱼', '任意料理', '相册照片'][p.g];
  let remain = p.n;
  const take = [];
  if (p.g >= 0 && p.g < 4) {
    const [names, basket, price] = goods()[p.g];
    const order = names.map((_, j) => j).sort((a, b) => price[a] - price[b]);
    for (const j of order) {
      const count = Math.min(remain, basket[j]);
      if (!count) continue;
      take.push({ name: names[j], basket, j, count });
      remain -= count;
    }
  }
  return { enough, take, text: p.cost + ' 叶币' + (p.n ? ' · ' + noun + ' ' + stock + '/' + p.n : '') };
}
function townBuild() {
  const l = state.life;
  desk(
    '一起建设小镇',
    `<div class="dateLine">${leaves()}<b>已建成 ${l.commons.filter(Boolean).length} / 6</b></div><p>听听大家的心愿。改造会留在街上，发起人从次日开始到这里帮忙。</p><div class="ties">${projects
      .map((p) => {
        const r = requestFor(p),
          built = l.commons[p.i],
          who = people[p.host];
        return `<button class="tie" data-act="life:project:${p.i}"><img alt="" src="${portrait(who)}"><span><b>${p.title}</b><small>${who.name} · ${p.place.name}</small><small>${built ? '已建成 · 去看看' : r.text}</small></span>${icon(built ? 'check' : r.enough ? 'build' : 'right', 19)}</button>`;
      })
      .join('')}</div><div class="lifeRow">${lbtn('pantry', '去卖收成换叶币', 'sub')}${lifeBack()}</div>`,
    'build'
  );
}
function projectCard(v) {
  const i = +v,
    p = projects[i];
  if (!p) return;
  const l = state.life,
    day = l.commons[i],
    who = people[p.host],
    r = requestFor(p);
  const got = l.harvestDay[i] === today().day;
  const materials = r.take.map((o) => o.name + ' × ' + o.count).join('、');
  const hours = dayPlan(p.host, 0)[i === 1 || i === 5 ? 5 : i === 2 ? 3 : 4].start;
  const task = day
    ? `第 ${day} 天落成 · ${who.name}从第二天起，每天约 ${Math.floor(hours / 60)} 点出发来这里${p.task}。`
    : r.text + '　现有 ' + l.leaves + ' 叶币。';
  const where = mode === 'town' && distance(state, p.place) < 2.32;
  const act = !where
    ? lbtn('site:' + i, '去' + p.place.name)
    : day
      ? lbtn('enjoy:' + i, p.action)
      : r.enough
        ? lbtn('raise:' + i, '一起动手 · ' + p.cost + ' 叶币')
        : lbtn('pantry', '去看看背包');
  desk(
    p.title,
    `<div class="palIntro"><img src="${portrait(who)}" alt=""><p><b>${who.name}</b>　${day ? ['有几只蜜蜂把这里当家了呢。', '看，月亮也在围着我们跑。', '篮子里永远多留一份。', '拆信时轻一点，别吵醒了小鸟。', '要换张新的照片给大家看看吗？', '台灯亮啦，跳错步也没关系！'][i] : p.wish}</p></div><p>${task}</p><p class="note">${day ? (got ? '今天的礼物已经收下啦，还可以继续玩。' : '今日可体验 · ' + p.action) : !r.enough ? '材料还没凑齐，去农场、湖边或面包屋看看吧。' : materials ? '将使用 ' + materials + '。' : ''} </p><div class="lifeRow">${lifeBack('townBuild', '全部心愿')}${act}</div>`,
    'build'
  );
}
function toProject(v) {
  const p = projects[+v];
  closeDialog();
  if (mode !== 'town') leaveRoom();
  play.teleport(p.place);
  projectCard(v);
}
function raiseProject(v) {
  const p = projects[+v],
    i = p.i,
    l = state.life,
    r = requestFor(p);
  if (mode !== 'town' || distance(p.place, state) > 2.32 || l.commons[i] || !r.enough) return;
  closeDialog();
  play.stop();
  holster();
  for (const o of r.take) o.basket[o.j] -= o.count;
  l.leaves -= p.cost;
  l.commons[i] = today().day;
  const who = people[p.host];
  state.bonds[who.id] ??= { gifts: 0, visits: 0 };
  gainPal(p.host, 2);
  noteLife('我和' + who.name + '一起建好了「' + p.title + '」。');
  save();
  sharedMoment('commons');
  refreshProjects();
  const build = play.projects[i];
  build.start = time;
  build.root.scale.setScalar(0.01);
  play.player.rotation.y = PI;
  field.rest = { kind: 'build', start: time, site: p };
  chime(380, 481, 560);
}
function enjoyProject(v) {
  const p = projects[+v],
    i = p.i,
    l = state.life,
    d = today();
  if (mode !== 'town' || distance(state, p.place) > 2.32 || !l.commons[i]) return;
  closeDialog();
  play.stop();
  holster();
  const fresh = l.harvestDay[i] !== d.day;
  const night = d.hour >= 18 || d.hour < 6;
  if (i === 1 && !night) return toast('镜片里是一圈浅浅的日晕。傍晚 6 点后再来看星星吧。', 3500);
  if (fresh) {
    l.harvestDay[i] = d.day;
    if (i === 0) state.items[2]++;
    else if (i === 2) l.food[(d.day + 1) % 6]++;
    else if (i === 1) l.leaves += 4;
    else {
      gainPal(p.host, 1);
      l.leaves += 2;
    }
    noteLife('在' + p.title + '度过一小段时光。');
    save();
  }
  const extra = [
    '向日葵 +1',
    '星轨记录 · 叶币 +4',
    dishNames[(d.day + 1) % 6] + ' +1',
    '青葵好感 +1 · 叶币 +2',
    '桃乐好感 +1 · 叶币 +2',
    '可颂好感 +1 · 叶币 +2',
  ][i];
  if (fresh) floatText(extra);
  const lines = [
    '一朵小花上，停了三只忙碌的蜜蜂。',
    '你找到了月亮旁边最亮的那颗星。',
    '野餐布在风里翻了个身。',
    [
      '青葵的小纸条　风把一根羽毛吹到了第十二页，今天就从那里读起吧。',
      '树梢来信　屋檐下的燕子回来了，今年多带了一只。',
      '树梢来信　换书亭最底下那格，给路过的小朋友留了一本画册。',
    ][d.day % 3],
    '相片墙会跟着相册更新。带着朋友来合影吧。',
    '风吹过，脚尖也跟着打起拍子。',
  ];
  const shared = sharedMoment('commons');
  save();
  toast(shared || lines[i], 3850);
  play.player.rotation.y = i === 5 ? 0.15 : PI;
  field.rest = { kind: 'visit', start: time, site: p };
  chime(660, 784);
}
Object.assign(lifeActions, {
  townBuild,
  project: projectCard,
  site: toProject,
  raise: raiseProject,
  enjoy: enjoyProject,
});
// 所有建筑都保留原有街角轮廓和入口，额外的立柱都在既有碰撞区内。
function builtModel(p) {
  const { i, place: c } = p,
    g = group(play.root, c.x, 0, c.cz);
  const dark = '#6d4839',
    oak = '#b96b3e',
    cream = '#fff0b8',
    gold = '#ffba3f',
    mint = '#35906e';
  const w = c.width * 0.46,
    h = c.h + 0.35;
  const turn = group(g),
    fixed = group(g);
  for (const s of [-1, 1]) {
    const x = s * w;
    box(fixed, oak, x, h / 2, 0, 0.133, h, 0.143);
    box(fixed, cream, x, h - 0.08, 0, 0.24, 0.26, 0.236);
    tube(
      fixed,
      ['#5f9f58', '#7768bc', '#e78b47', '#e35f47', '#4ba39a', '#ae5997'][i],
      x,
      h + 0.215,
      0,
      0.023,
      0.231,
      0.383,
      6
    );
  }
  box(fixed, oak, 0, h - 0.09, 0, 2 * w + 0.48, 0.153, 0.185);
  for (let j = -5; j <= 5; j++) {
    const x = (j * w) / 5,
      y = h - 0.15 - 0.31 * Math.cos(j * 0.31);
    const end = [x + w / 5, h - 0.15 - 0.31 * Math.cos((j + 1) * 0.31), 0.148];
    if (j < 5) rod(fixed, dark, [x, y, 0.148], end, 0.021);
    if (i === 0) {
      for (let s of [-1, 1])
        ball(fixed, j % 2 ? '#5cab4d' : '#82c24d', x, y + 0.21, 0.04 + s * 0.12, 0.31, 0.316, 0.25);
      petal(fixed, j % 2 ? '#ffdf52' : '#fff3c8', x, y + 0.12, 0.36, 0.165);
    } else if (i === 2) {
      box(fixed, j % 2 ? '#ffb259' : '#fff2c2', x, h + 0.09, 0.012, w * 0.202, 0.079, 2.2).rotation.x =
        -0.03;
      tube(fixed, j % 2 ? '#ffb259' : '#fff2c2', x, h - 0.061, 1.1, 0.165, 0.07, 0.3, 6).scale.z = 0.25;
    } else if (i === 5 || i === 1) {
      star(fixed, j % 2 ? '#fffac5' : '#ffce71', x, y - 0.138, 0.16, 0.123);
      if (i === 5)
        ball(fixed, ['#ed796a', '#ffdf57', '#afc3fa', '#7be2be'][(j + 5) % 4], x, h + 0.127, 0.015, 0.142);
    } else ball(fixed, j % 2 ? gold : cream, x, y - 0.07, 0.14, 0.092);
  }
  if (i === 0) {
    for (let s of [-1, 1])
      for (let j = 0; j < 5; j++) {
        const y = 0.64 + j * 0.414;
        ball(fixed, mint, s * w, y, 0.39, 0.22, 0.33, 0.226);
        petal(fixed, j % 2 ? '#ffc75f' : '#ff9687', s * w, y, 0.6, 0.21);
      }
    turn.position.set(0, h + 0.4, 0.32);
    petal(turn, '#ffce52', 0, 0, 0, 0.55, 10, dark);
  } else if (i === 1) {
    turn.position.set(0, h + 0.59, 0.04);
    ball(turn, gold, 0, 0, 0, 0.283, 0.283, 0.283, 1);
    for (const s of [-1, 1]) {
      const arc = group(turn);
      arc.rotation.z = s * 0.48;
      arc.scale.y = 0.46;
      ring(arc, cream, 0, 0, 0, 0.94, 0.042);
      ball(arc, s === 1 ? '#62dfdb' : '#fc8664', s * 0.78, 0.52, 0, 0.164, 0.315, 0.164, 1);
    }
  } else if (i === 2) {
    turn.position.set(0, h + 0.24, 0);
    box(turn, dark, 0, 0.193, 0, 0.058, 0.664, 0.057);
    box(turn, '#eb5c47', 0.28, 0.388, 0, 0.532, 0.324, 0.064);
    petal(turn, cream, 0.27, 0.394, 0.036, 0.119);
  } else if (i === 3) {
    for (let s of [-1, 1]) {
      const nest = group(fixed, s * 0.61, h + 0.29, 0);
      box(nest, s > 0 ? mint : gold, 0, 0, 0, 0.72, 0.69, 0.63);
      disc(nest, dark, 0, 0.058, 0.32, 0.14, 0.036);
      box(nest, cream, 0, -0.116, 0.39, 0.135, 0.07, 0.21);
      for (const side of [-1, 1])
        box(nest, '#c95642', side * 0.211, 0.42, 0, 0.593, 0.109, 0.79, -side * 0.566);
    }
    turn.position.set(0.68, h + 0.17, 0.58);
    ball(turn, '#71ccee', 0, 0, 0, 0.162, 0.158, 0.15);
    ball(turn, '#344050', 0.063, 0.041, 0.145, 0.029);
    ball(turn, gold, 0, 0, 0.162, 0.047, 0.035, 0.062);
  } else if (i === 4) {
    box(fixed, dark, 0, h + 0.61, 0, 2.25, 1.55, 0.15);
    box(fixed, cream, 0, h + 0.61, 0.094, 2.14, 1.443, 0.062);
    const anchor = group(g, 0, h + 0.61, 0.08),
      photo = state.life.photos.at(-1);
    if (photo) mountPrint(anchor, photo, 2.05, 1.35);
    else petal(fixed, '#f49e4b', 0, h + 0.61, 0.161, 0.46);
  } else {
    box(fixed, '#894277', 0, h + 0.44, 0, 2.51, 0.853, 0.23);
    turn.position.set(0, h + 0.46, 0.17);
    for (const s of [-1, 1]) star(fixed, gold, s * 0.85, h + 0.46, 0.149, 0.265);
    star(turn, cream, 0, 0, 0, 0.441);
  }
  fuse(fixed);
  fuse(turn);
  return { root: g, turn, start: -100, photo: state.life.photos.at(-1) };
}
function refreshProjects() {
  if (mode !== 'town') return;
  play.projects ??= [];
  for (const p of projects) {
    const i = p.i,
      existing = play.projects[i],
      l = state.life;
    if (existing?.owner === l && (i !== 4 || existing.photo === l.photos.at(-1))) continue;
    if (existing) discard(existing.root);
    play.projects[i] = l.commons[i] ? { ...builtModel(p), owner: l } : null;
  }
}

// 只在鼠标经过物件时显示一张名牌。碰撞体外的落脚点用于寻路，不改变存档位置。
function initLeisure() {
  if (play.leisure) return play.leisure;
  const list = (play.leisure = []);
  function add(type, name, cx, cz, w, h, reach = 1, a = 0, source = null) {
    const tag = document.createElement('button');
    tag.hidden = true;
    tag.className = 'label';
    tag.dataset.act = 'life:touchTown:' + list.length;
    tag.textContent = name;
    el('labels').appendChild(tag);
    list.push({
      kind: 'leisure',
      type,
      name,
      x: cx + Math.sin(a) * reach,
      z: cz + Math.cos(a) * reach,
      cx,
      cz,
      w,
      h,
      range: type === 'pet' ? 2.8 : 1.08,
      a,
      source,
      tag,
    });
  }
  const s = play.scenery;
  add('swing', '荡秋千', s.swing.position.x, s.swing.position.z, 1.17, 1.58, 1.17);
  for (const b of s.benches) add('bench', '坐下来', b.x, b.z, 1.09, 1.31, 1.06, b.a);
  for (const tree of s.canopies) {
    if (tree.kind === 0)
      add('tree', '摇一摇苹果树', tree.x, tree.z, 0.64 * tree.s, 2.15 * tree.s, 0.99, 0, tree);
  }
  for (const [x, z] of [
    [-9.74, 4.701],
    [-5.416, 4.756],
    [-1.728, 4.569],
    [11, 4.19],
    [-14.27, -0.63],
    [16, -1],
    [7.334, 10.539],
  ])
    add('petal', '摘一朵花', x, z, 0.84, 0.52, 0.39);
  add('pet', '摸摸小伙伴', 0, 0, 0.57, 1, 0);
  return list;
}
function nearSeat(p) {
  if (!play?.leisure || field.rest) return null;
  return play.leisure.find((e) => (e.type === 'swing' || e.type === 'bench') && distance(p, e) < 0.96);
}
function pickLeisure(x, y, unit) {
  if (!play?.leisure) return;
  for (const e of play.leisure) {
    if (field.rest?.e === e) continue;
    if (e.type === 'pet') {
      const o = play.petModel?.root;
      if (!o?.visible) continue;
      e.cx = e.x = o.position.x;
      e.cz = e.z = o.position.z;
    }
    if (distance(state, e) > 14) continue;
    const low = project(e.cx, 0.03, e.cz),
      high = project(e.cx, e.h, e.cz);
    if (Math.abs(low.x - x) < e.w * unit && y < low.y + unit * 0.22 && y > high.y - unit * 0.07) return e;
  }
  for (const p of projects) {
    if (!play.projects?.[p.i]) continue;
    const c = p.place,
      point = project(c.x, c.h + 0.79, c.cz);
    if (Math.abs(x - point.x) < (unit * c.width) / 2 && Math.abs(y - point.y) < unit * 0.72)
      return play.corners.find((e) => e.key === p.key);
  }
}
lifeActions.touchTown = (i) => play.visit(play.leisure[i]);
function useLeisure(e) {
  holster();
  const l = state.life,
    d = today().day;
  const p = play.player;
  if (e.type === 'swing' || e.type === 'bench') {
    const a = play.avatar;
    for (const leg of a.legs) a.body.add(leg);
    field.rest = {
      kind: 'sit',
      e,
      start: time,
      seat: () => {
        for (const leg of a.legs) a.root.add(leg);
      },
    };
    p.rotation.y = e.a;
    toast(
      e.type === 'swing' ? '吹吹风吧。移动或按 Esc 就能下来。' : '歇一会儿吧。移动或按 Esc 起身。',
      2100
    );
    return;
  }
  p.rotation.y = Math.atan2(e.cx - p.position.x, e.cz - p.position.z);
  const g = group(play.root),
    r = (field.rest = { kind: e.type, e, start: time, seat: () => discard(g), g });
  if (e.type === 'pet') {
    if (!l.pet) return cancelField();
    if (l.care[1] !== d) {
      l.pet.love++;
      l.care[1] = d;
      floatText('亲密度 +1');
    } else floatText(l.pet.name + ' 蹭了蹭你的手');
    for (const s of [-1, 1]) ball(g, '#ff746d', s * 0.083, 0, 0, 0.111, 0.174, 0.092, 1, -s * 0.529);
  } else if (e.type === 'tree') {
    const fresh = l.picked !== d;
    if (fresh) {
      l.picked = d;
      l.stock[0]++;
    } else toast('树叶沙沙响。明天再来摘苹果吧。');
    g.visible = fresh;
    ball(g, '#f86347', 0, 0, 0, 0.194, 0.201, 0.192, 1);
    ball(g, '#509338', 0.066, 0.186, 0, 0.126, 0.052, 0.06, 1, 0.58);
  } else {
    if (l.flowerDay !== d) {
      state.items[2]++;
      l.flowerDay = d;
      floatText('向日葵 +1');
    } else toast('留几朵给小蜜蜂吧。');
    tube(g, '#569138', 0, 0.121, 0, 0.023, 0.024, 0.421);
    petal(g, '#ffd34e', 0, 0.343, 0.04, 0.194, 9, '#a64f23');
  }
  fuse(g);
  chime(528, 698);
  save();
}
function resting(t) {
  const r = field.rest;
  if (!r) return;
  const e = r.e,
    a = play.avatar,
    p = play.player,
    l = t - r.start;
  if (a.prop) a.prop.visible = false;
  if (r.kind === 'sit') {
    const swing = e.type === 'swing',
      q = swing ? 0.224 * Math.sin(l * 2.1) * Math.min(1, l * 1.4) : 0;
    const pos = new T.Vector3(
      e.cx,
      (swing ? 0.839 : 0.764) + 1.6 * (1 - Math.cos(q)),
      e.cz + Math.cos(e.a) * 0.154 - 1.6 * Math.sin(q)
    );
    p.rotation.y = e.a;
    // 只平移骨架，根节点仍然站在凳前的可行走点，离开时不会被家具卡住。
    a.body.position.copy(p.worldToLocal(play.root.localToWorld(pos)));
    a.body.position.y -= 0.523;
    a.body.rotation.x = q * 0.46 - 0.046;
    for (const leg of a.legs) leg.rotation.x = -1.18 + Math.sin(3 * t) * 0.135 + q;
    for (const arm of a.arms) arm.rotation.x = swing ? -0.98 : -0.56;
    if (swing) play.scenery.swing.rotation.x = q;
    return;
  }
  if (r.kind === 'build' || r.kind === 'visit') {
    const build = r.kind === 'build';
    a.activity(build ? 'work' : r.site.pose, t * 1.61);
    const buddy = companion();
    if (buddy?.task === 'commons') {
      const helper = play.residents[buddy.i].actor;
      helper.root.rotation.y =
        build || r.site.i !== 5
          ? Math.atan2(r.site.place.x - helper.root.position.x, r.site.place.cz - helper.root.position.z)
          : 0.15;
      helper.activity(build ? 'work' : r.site.pose, t * 1.61 + 0.2);
    }
    if (build) {
      a.body.rotation.x = 0.29;
      a.arms[1].rotation.x = -1.62 + 0.79 * Math.sin(l * 13);
      play.scenery.mallet.visible = true;
      play.scenery.mallet.position.copy(inHand(a, play.root));
      play.scenery.mallet.rotation.set(a.arms[1].rotation.x + 1.4, PI, 0.24, 'YXZ');
    } else if (r.site.i === 5) {
      a.body.rotation.y = 0.6 * Math.sin(t * 5);
      for (let k = 0; k < 2; k++) a.legs[k].rotation.x = Math.sin(t * 6 + k * PI) * 0.32;
    }
    if (l > (build ? 1.94 : 3.85)) {
      if (build) {
        floatText(r.site.title + ' · 好感 +2');
        toast('建好了！点新装饰体验，明天' + people[r.site.host].name + '也会来。');
        chime(725, 875);
      }
      cancelField();
    }
    return;
  }
  const v = Math.min(1, l / 1.59),
    s = Math.sin(v * PI);
  if (r.kind === 'tree') {
    a.activity('work', t * 3);
    a.body.rotation.x = s * 0.28;
    const dx = Math.sin(v * 26) * s * 0.108;
    e.source.tree.rotation.z = e.source.top.rotation.z = dx;
    const u = clamp((v - 0.16) * 1.74, 0, 1);
    r.g.position.set(
      e.cx - 0.42 + u * (p.position.x - e.cx + 0.42),
      0.34 + (1 - u * u) * 1.91,
      e.cz + u * (p.position.z - e.cz)
    );
    r.g.scale.setScalar(Math.min(1, (1 - v) * 5));
    if (r.g.visible && u === 1 && !r.hit) {
      floatText('苹果 +1');
      r.hit = true;
    }
  } else {
    const pet = r.kind === 'pet',
      petRoot = play.petModel?.root;
    a.body.position.y -= s * 0.282;
    a.body.rotation.x = 0.46 * s;
    a.head.rotation.x = 0.35 * s;
    a.arms[1].rotation.x = -s * (pet ? 0.64 + 0.34 * Math.sin(t * 9) : 1.57);
    if (pet && petRoot) {
      petRoot.position.y += 0.14 * s * Math.abs(Math.sin(l * 6));
      r.g.position.copy(petRoot.position);
      r.g.position.y += 1 + v * 0.74;
    } else r.g.position.copy(inHand(a, play.root));
    r.g.scale.setScalar(s);
  }
  if (v === 1) cancelField();
}
function airLife() {
  const s = play.scenery;
  const hammer = (s.mallet = group(play.root));
  tube(hammer, '#b5743b', 0, 0.172, 0, 0.052, 0.053, 0.62);
  box(hammer, '#5f686e', 0, 0.452, 0, 0.159, 0.177, 0.37);
  box(hammer, '#c2d1ce', 0, 0.452, 0.205, 0.184, 0.199, 0.07);
  fuse(hammer);
  hammer.visible = false;
  s.beds = play.leisure.filter((e) => e.type === 'petal');
  const light = new T.MeshBasicMaterial({ color: '#fff58b' });
  s.air = Array.from({ length: 14 }, (_, i) => {
    const g = group(play.root),
      b = group(g),
      fly = ball(g, light, 0, 0, 0, 0.053),
      splash = ring(g, '#daffee', 0, 0, 0, 0.27, 0.017, 9);
    splash.rotation.x = PI / 2;
    const wings = [-1, 1].map((sign) => {
      const wing = group(b);
      ball(
        wing,
        ['#fff49a', '#ffe8d1', '#caa1ff', '#ff945f'][i % 4],
        sign * 0.091,
        0.03,
        0,
        0.108,
        0.134,
        0.033,
        0,
        -sign * 0.4
      );
      ball(wing, '#fffbd7', sign * 0.052, -0.065, 0, 0.061, 0.073, 0.026);
      fuse(wing);
      return wing;
    });
    return { g, b, fly, splash, wings };
  });
}
function tickCommons(t) {
  if (mode !== 'town') return;
  initLeisure();
  refreshProjects();
  const s = play.scenery;
  if (!s.air) airLife();
  s.mallet.visible = false;
  s.swing.rotation.x = 0.027 * Math.sin(1.69 * t);
  for (const a of s.canopies) {
    a.tree.rotation.z = a.top.rotation.z = 0.009 * Math.sin(t * 1.5 + a.x * 0.5);
  }
  const d = today(),
    night = d.hour < 6 || d.hour >= 18;
  s.air.forEach(({ g, b, fly, splash, wings }, j) => {
    const q = t + j * 2.4,
      k = (t * 1.47 + j * 0.36) % 1;
    g.visible = !momentView && !mini && (d.wet || night || (j < 5 && d.season !== 3));
    if (!g.visible) return;
    b.visible = !d.wet && !night;
    fly.visible = !d.wet && night;
    splash.visible = d.wet;
    if (d.wet) {
      g.position.set(
        Math.round(state.x / 12) * 12 + ((j * 2.61) % 17) - 8,
        0.067,
        Math.round(state.z / 9) * 9 + ((j * 3.84) % 12) - 6
      );
      splash.scale.setScalar(k * 0.28);
      splash.visible = k < 0.84;
    } else {
      const c = s.beds[j % s.beds.length];
      if (!night && distance(c, state) > 12) {
        g.visible = false;
        return;
      }
      g.position.set(
        (night ? Math.round(state.x / 10) * 10 + Math.cos(j * 3.7) * 6 : c.cx) + 1.17 * Math.cos(q),
        0.94 + 0.42 * Math.cos(q * 2.3),
        (night ? Math.round(state.z / 9) * 9 + Math.sin(j * 3.7) * 4 : c.cz) + Math.sin(q * 0.74)
      );
      fly.scale.setScalar(0.047 + 0.026 * Math.sin(q * 4));
      b.rotation.y = -q;
      wings.forEach((wing, i) => (wing.rotation.y = (i === 0 ? 1 : -1) * (0.917 + 0.74 * Math.sin(q * 14))));
    }
  });
  play.projects.forEach((v, i) => {
    if (!v) return;
    const u = clamp((t - v.start) / 1.87, 0, 1);
    v.root.scale.setScalar(Math.max(0.002, 1 - (1 - u) ** 3 + 0.085 * Math.sin(PI * u * 4) * (1 - u)));
    v.turn.rotation.z = i === 0 ? t * 0.4 : i === 1 ? t * 0.28 : 0.124 * Math.sin(t * 2.7);
    v.turn.rotation.y = i === 3 ? 0.51 * Math.sin(t * 3) : 0;
  });
  if (el('overlay').hidden) resting(t);
}
