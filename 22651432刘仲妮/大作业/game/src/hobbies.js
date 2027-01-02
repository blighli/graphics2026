// 生活小游戏只在相应面板显示时推进，关掉面板即可中止。料理在成品入篮时扣食材。
let mini = null;
function stopMini() {
  if (mini?.game === 'fish') discard(mini.root);
  mini = null;
}
function miniTick(dt) {
  if (!mini || document.hidden || el('overlay').hidden) return;
  mini.time += dt;
  if (mini.game === 'feast') feastTick(mini);
  if (mini.game === 'fish') fishingTick(mini, dt);
  if (mini?.game === 'oven') {
    const t = mini.time;
    mini.heat = nativeOven(mini.recipe,t);
    el('heatNeedle').style.left = mini.heat * 100 + '%';
  }
}
function fishingPlace() {
  if (mode !== 'town') return -1;
  return Math.abs(state.x) < 2.4 && Math.abs(state.z + 45) < 8.6
    ? 0
    : state.z > 8.4 && Math.abs(state.x - 2.4) < 6.2
      ? 1
      : -1;
}
const fishColors = ['#86b6c9', '#ed7540', '#58aa76', '#9a92ca', '#f68ab1', '#448ac5', '#e59537', '#82c6cd'];
const fishTips = [
  '两处水域都常见',
  '白天的湖心桥',
  '雨天的湖心桥',
  '夜里的湖心桥',
  '雨天或雪天的码头',
  '白天的码头',
  '夜晚的码头',
  '冬季任一水域',
];
function fishArt(i) {
  return `<svg viewBox="0 0 100 65" aria-hidden="true" width="84" height="55"><g fill="${fishColors[i]}"><path d="M34 30L5 14l6 18-6 17 27-12M39 25Q42 10 64 7l-4 19"/><path d="M22 31Q51 -4 86 22L96 34Q72 63 35 43Z"/></g><path fill="#fff4d4" opacity=".88" d="M28 34q30 20 66 0-26 32-66 0Z"/><path fill="#fff9e2" opacity=".56" d="M39 23l12-5 6 15-8-1zM57 17l7 1 5 11-7 1Z"/><path fill="${fishColors[i]}" d="M65 32L48 45l4-16Z"/><circle fill="#183637" cx="79" cy="27" r="4"/><circle fill="#fff" cx="80" cy="26" r="1.3"/><circle fill="#ffaeb0" cx="79" cy="35" r="3"/></svg>`;
}
function catchPool(place,d){return nativePool(place,d.hour,d.wet,d.weather,d.season);}
function fishBook() {
  const l = state.life;
  desk(
    '鱼类图鉴',
    `<p>已发现 ${l.catches.filter(Boolean).length} / 8 种。图鉴会记住放生、赠送和入锅前的纪录。</p><div class="specimens">${fishNames.map((s, i) => `<div class="${!l.catches[i] ? 'unknown' : ''}">${fishArt(i)}<span><b>${s}</b><small>${l.best[i] ? l.best[i] + ' 厘米 · 钓获 ' + l.catches[i] + ' 条' : fishTips[i]}</small></span></div>`).join('')}</div><div class="lifeRow">${lifeBack('fish', '回水边')}${lbtn('pantry', '查看鱼篓')}</div>`,
    'fish'
  );
}
function fishingMenu() {
  const place = fishingPlace(),
    d = today();
  const options = ['湖心桥', '河畔码头']
    .map((n, i) =>
      choice('life:castSpot:' + i, n, place === i ? '抛竿' : '步行前往', place === i ? 'fish' : 'steps')
    )
    .join('');
  desk(
    '湖岸钓鱼',
    `<div class="pond introPond">${pondSvg()}<div class="fishIcons">${[1, 5, 6].map(fishArt).join('')}</div></div>
 <p>${weatherNames[d.weather]} · ${clockText(state.minutes)}　按住蓄力，松开抛竿。浮漂下沉时提竿。收线时注意拉力，红区停留太久鱼会跑掉。</p>
 ${options}<div class="lifeRow">${lifeBack()}${lbtn('fishBook', '鱼类图鉴', 'sub')}</div>`,
    'fish'
  );
  teach(
    'fish',
    '找一处水边',
    place < 0 ? '选个钓点，走到水边后会自动拿出钓竿。' : '点标着「抛竿」的钓点开始。',
    '[data-act="life:castSpot:' + (place < 0 ? 1 : place) + '"]'
  );
}
function castSpot(i) {
  i = +i;
  if (fishingPlace() === i) return fishingGame();
  const [, , x, z] = destinations[i === 0 ? 10 : 3];
  goSpot(x, z, 'fishing', i ? '河畔码头' : '湖心桥');
}
function pondSvg() {
  return `<svg class="pondArt" viewBox="0 0 560 234" preserveAspectRatio="none">
 <rect width="560" height="234" fill="#9edce0"/><circle cx="435" cy="38" r="24" fill="#fff4ae"/>
 <path d="M0 21L87 52 183 17 264 60 329 22 449 55 522 30 560 40V89H0Z" fill="#78b8a1"/>
 <path d="M0 55Q94 31 207 67T428 67L560 48V92H0" fill="#659c65"/>
 <path d="M0 79Q169 63 415 75L560 63V234H0" fill="#52bcbf"/>
 <g stroke="#b7ebd5" stroke-width="4" stroke-linecap="round" opacity=".72">${Array.from({ length: 24 }, (_, j) => `<path d="M${(j * 73) % 562} ${86 + ((j * 47) % 142)}h${10 + (j % 5) * 9}"/>`).join('')}</g>
 <path fill="#5a9b5d" d="M0 202q54-24 96 0l-37 2 28 8q-37 18-87-1zm560-75q-61-19-92 3l22 6-18 4q50 15 88 0z"/>
 <g fill="#ffe1e0"><path d="M45 201q-18-3-21-17l14 3 7-14 8 14 15-3q-6 17-23 17Z"/><path d="M515 134l-15-10 8-2 6-11 7 11 11-1z"/></g></svg>`;
}
function fishingGame() {
  beginAngling();
}
function fishPress() {
  anglerPress();
}
function fishingTick(m, dt) {
  tickAngler(m, dt);
}
document.addEventListener('keydown', (e) => {
  if (!mini || e.code !== 'Space' || e.target.tagName === 'INPUT') return;
  e.preventDefault();
  if (e.repeat) return;
  if (mini.game === 'fish') {
    fishPress();
  } else if (mini.game === 'oven') takeOut();
});
window.addEventListener('keyup', (e) => {
  if (e.code === 'Space' && mini) {
    if (mini.game === 'fish') anglerRelease();
    else mini.down = false;
  }
});
window.addEventListener('blur', () => {
  if (mini?.game === 'fish' && mini.phase === 'charge') anglerPhase(mini, 'aim');
  if (mini) mini.down = false;
});
Object.assign(lifeActions, {
  fish: fishingMenu,
  castSpot,
  fishing: fishingGame,
  fishBook,
  fishPress,
  release: (j) => {
    if (state.life.fish[j] > 0) state.life.fish[j]--;
    save();
    fishingMenu();
  },
});

// 田地、果园、鸡舍。种子免费，收获可拿去烹饪、送礼或卖给合作社。
function atFarm() {
  return mode === 'town' && Math.abs(state.x - farmCenter.x) < 10.2 && Math.abs(state.z - farmCenter.z) < 8;
}
function fieldYields(plots, tilled = [], ripeOnly = false) {
  const snapshot = [], now = Date.now();
  for (let i = 0; i < plots.length; i++) {
    const p = plots[i], bed = gardens[i];
    snapshot.push(bed.x, bed.z, p?.crop ?? -1, !!p?.water, !!tilled[i],
      ripeOnly && plotState(p, now).stage === 4);
  }
  return nativeHarvest(snapshot, ripeOnly);
}
function cropYield(plots, i) {
  return fieldYields(plots)[i];
}
function bringIn(i) {
  const p = state.plots[i];
  if (plotState(p).stage !== 4) return 0;
  const n = cropYield(state.plots, i) + (state.life.tilled[i] ? 1 : 0);
  state.life.tilled[i] = 0;
  state.items[p.crop] += n;
  learn(state.life.guide, 'pick');
  state.fun += n;
  state.plots[i] = null;
  return n;
}
const upgrades = [
  ['苹果树', 8, '每天摘两颗苹果'],
  ['鸡舍', 12, '喂任一种收成，得两枚鸡蛋'],
  ['洒水器', 16, '播种后自动浇灌'],
];
function farmDesk() {
  if (!atFarm()) {
    desk(
      '屋后农场',
      `<div class="palIntro"><img src="${landmarkPicture(1)}"><p>24 块田 · 相邻的两格种上不同作物，两株都浇水后就能一起丰收。雨水会替你浇灌。</p></div>
  <div class="lifeRow">${lbtn('toFarm', '前往田间')}${lbtn('pantry', '卖出收成', 'sub')}${lifeBack()}</div>`,
      'sprout'
    );
    return;
  }
  const d = today(),
    l = state.life;
  const n = state.plots.filter((p) => !p).length,
    ready = state.plots.filter((p) => plotState(p).stage === 4).length;
  desk(
    '农场管理',
    `<div class="lifeRow">${leaves()}<b>空地 ${n} / 24 · 可收 ${ready}</b></div>
 <p>选一种种子，按顺序播满最多六块空地。相邻作物不同且都浇过水时，收获量翻倍。</p>
 <div class="seedRow">${crops.map((c, i) => lbtn('sow:' + i, cropIcon(i) + c.name, 'sub')).join('')}</div>
 <div class="lifeRow">${lbtn('waterAll', '全部浇水')}${lbtn('collect', '一键收获', 'sunny')}${lbtn('pantry', '储物篮', 'sub')}</div>
 <h3>扩建与照料</h3>${upgrades.map(([name, cost, info], i) => choice('life:upgrade:' + i, name, l.farmLevel[i] ? (i === 2 ? '自动浇水中' : l.chores[i] === d.day ? '明天再来' : i === 0 ? '摘苹果' : '喂食收蛋') : cost + ' 叶币 · ' + info, 'sprout')).join('')}
 <p class="note" id="farmMsg">收起面板，用 1 至 4 切换工具，按住划过田块。松土让下一次收成多一份。</p>${lifeBack()}`,
    'sprout'
  );
}
function fieldAction(cmd, j) {
  if (!atFarm()) return;
  const l = state.life,
    d = today();
  let msg = '',
    n = 0;
  if (cmd === 'sow') {
    for (let i = 0; i < gardens.length && n < 6; i++)
      if (!state.plots[i]) {
        state.plots[i] = { crop: j, water: l.farmLevel[2] || d.wet ? Date.now() : 0 };
        learn(l.guide, 'plant', i);
        if (state.plots[i].water) learn(l.guide, 'water', i);
        n++;
      }
    msg = n
      ? '种下 ' + n + ' 块' + crops[j].name + (l.farmLevel[2] || d.wet ? '，已经浇过水了。' : '，记得浇水。')
      : '空地已经种满啦。';
  } else if (cmd === 'water') {
    n = waterInRain(state.plots);
    if (n) learn(l.guide, 'water');
    msg = n ? '给 ' + n + ' 块田浇好了水。' : '目前没有需要浇水的田。';
  } else if (cmd === 'collect') {
    const yields = fieldYields(state.plots, state.life.tilled, true);
    yields.forEach((num, i) => {
      if (num) {
        state.life.tilled[i] = 0;
        state.items[state.plots[i].crop] += num;
        n += num;
        state.plots[i] = null;
      }
    });
    state.fun += n;
    if (n) learn(l.guide, 'pick');
    msg = n ? '收下了 ' + n + ' 份作物。' + sharedMoment('farm') : '作物还没长好，等一会儿吧。';
  } else {
    const [name, cost] = upgrades[j];
    if (!l.farmLevel[j]) {
      if (l.leaves < cost) msg = '还差 ' + (cost - l.leaves) + ' 叶币，可以在储物篮卖掉一些收成。';
      else {
        l.farmLevel[j] = 1;
        l.leaves -= cost;
        msg = name + '已建好。' + upgrades[j][2] + '。';
        noteLife('农场添了' + name + '。');
        if (j === 2) waterInRain(state.plots);
      }
    } else if (j === 2) msg = '洒水器会帮你照顾每一块田。';
    else if (l.chores[j] === d.day) msg = '今天已经照料过了，明天再来吧。';
    else if (j === 1 && state.items.every((a) => !a)) msg = '先收获一份作物给小鸡吃吧。';
    else if (j === 1)
      return desk(
        '喂小鸡',
        `<p>选一份作物喂食，收获两枚鸡蛋。</p>${state.items.map((q, i) => (q ? choice('life:feedHen:' + i, crops[i].name, '剩余 ' + q) : '')).join('')}<div class="lifeRow">${lifeBack('farm', '农场管理')}</div>`,
        'sprout'
      );
    else {
      l.chores[0] = d.day;
      l.stock[0] += 2;
      msg = '摘了两颗苹果，今天可以做苹果蛋挞啦。';
    }
  }
  save();
  play.updatePlants();
  farmDesk();
  el('farmMsg').textContent = msg;
}
function goods() {
  const l = state.life;
  return [
    [crops.map((c) => c.name), state.items, [3, 4, 5, 3, 6, 4]],
    [['苹果', '鸡蛋'], l.stock, [4, 5]],
    [fishNames, l.fish, [4, 6, 12, 9, 14, 6, 9, 16]],
    [dishNames, l.food, [7, 9, 9, 8, 10, 8, 13, 15, 14]],
  ];
}
function pantry() {
  const [raw, extras, fish, food] = goods();
  const body = [raw, extras, fish, food]
    .map(([names, stock, prices], group) => {
      const rows = names
        .map((n, i) =>
          !stock[i]
            ? ''
            : choice('life:sell:' + group + ',' + i, n + ' × ' + stock[i], '卖一份 +' + prices[i], 'sprout')
        )
        .join('');
      return rows ? '<h3>' + ['作物', '农家食材', '鱼篓', '手作料理'][group] + '</h3>' + rows : '';
    })
    .join('');
  desk(
    '储物篮',
    `<div class="lifeRow">${leaves()}${lbtn('farm', '农场', 'sub')}${lbtn('kitchen', '去烹饪', 'sub')}${lifeBack()}</div><p>点其中一项卖掉一份，得到的叶币可以用来扩建农场。</p>${body || '<p class="letterNote">篮子还是空的。去水边钓鱼，或者去农场播种吧！</p>'}`,
    'bag'
  );
}
function giftDesk(id) {
  const p = person[id];
  const rows = goods()
    .map(([names, stock], g) =>
      names
        .map((n, i) =>
          stock[i]
            ? choice(
                'life:present:' + id + ',' + g + ',' + i,
                n + ' × ' + stock[i],
                (favorite(p) === n ? '最喜欢 · ' : '') +
                  '好感 +' +
                  ((g === 3 ? 3 : 2) + (favorite(p) === n ? 1 : 0)),
                'heart'
              )
            : ''
        )
        .join('')
    )
    .join('');
  desk(
    '送给' + p.name,
    '<p>每天送一份。' + p.name + '最喜欢' + favorite(p) + '，多加 1 点好感。</p>' + rows,
    'heart',
    'gifting'
  );
}
function present(arg) {
  const [id, g, j] = arg.split(','),
    p = person[id],
    b = state.bonds[id],
    [names, stock] = goods()[g];
  if (!b || !stock[j] || b.giftDay === today().day) return;
  if (+g === 0) return give(id, +j);
  stock[j]--;
  const before = relation(p);
  const extra = markGift(id, +g, +j);
  if (+g === 3) gainPal(people.indexOf(p), 1);
  save();
  const responses = [
    '我要把它写进今天的观察笔记里。',
    '今天最想记下来的瞬间，就是你把它递给我的时候。',
    '我会好好收下，也给你留一份回礼。',
    '这也太合我心意了，快来一起看看！',
  ];
  say(
    p,
    extra ? kindWords(id) : names[j] + '！' + responses[p.group],
    inviteButton(p) + answer('close', '下次再聊～'),
    bondAward(p, before, (+g === 3 ? 3 : 2) + extra)
  );
  passParcel(id);
}
Object.assign(lifeActions, {
  farm: farmDesk,
  toFarm: () => goSpot(farmCenter.x, farmCenter.z, 'farm', '屋后农场'),
  sow: (i) => fieldAction('sow', +i),
  waterAll: () => fieldAction('water'),
  collect: () => fieldAction('collect'),
  upgrade: (i) => fieldAction('upgrade', +i),
  pantry,
  present,
  feedHen: (i) => {
    const l = state.life;
    if (!atFarm() || !l.farmLevel[1] || l.chores[1] === today().day || !state.items[i]) return;
    state.items[i]--;
    l.chores[1] = today().day;
    l.stock[1] += 2;
    save();
    farmDesk();
    el('farmMsg').textContent = '小鸡吃饱啦，收到了两枚鸡蛋！';
  },
  sell: (a) => {
    const [g, i] = a.split(','),
      [, stock, price] = goods()[g];
    if (!stock[i]) return;
    stock[i]--;
    state.life.leaves += price[i];
    save();
    pantry();
  },
});

// 配料、搅拌、把握火候和装饰。只在玩家确认成品时消耗材料。
function ingredients(i) {
  const l = state.life;
  if (i < 6) return [crops[i].name, state.items, i];
  if (i === 6) return ['鱼获', l.fish, l.fish.findIndex((n) => n > 0)];
  return [i === 7 ? '苹果' : '鸡蛋', l.stock, i - 7];
}
function kitchen() {
  if (mode !== 'bakery') {
    desk(
      '烘焙工坊',
      `<div class="palIntro"><img src="${landmarkPicture(4)}"><p>用收成、鱼获或鸡蛋做一道料理。搅拌、掌握火候，再亲手装饰。做好的点心可以带去送朋友。</p></div><div class="lifeRow">${lifeBack()}${lbtn('ovenTrip', '前往麦穗面包屋')}</div>`,
      'bread'
    );
    return;
  }
  let empty = true;
  const html = dishNames
    .map((name, i) => {
      const [item, stock, j] = ingredients(i),
        best = state.life.chef[i];
      if (stock[j]) empty = false;
      const label = i === 6 && j >= 0 ? fishNames[j] : item;
      return `<button class="recipe" data-act="bake:${i}" ${stock[j] ? '' : 'disabled'}><img class="recipePreview" alt="" src="${dishPicture(i)}"><b>${name}</b><small>${label} × ${stock[j] || 0}　${best ? '★'.repeat(best) : '未学会'}</small></button>`;
    })
    .join('');
  // 缺食材时先给出去处，窄屏也不必翻过九道灰色食谱才能出门。
  const links = `<div class="lifeRow">${lbtn('toFarm', '去农场', 'sub')}${lbtn('fish', '去钓鱼', 'sub')}${lbtn('pantry', '储物篮')}</div>`;
  const grid = `<div class="recipeGrid">${html}</div>`;
  desk(
    '小镇烤箱',
    '<p class="recipeNote">选一份食材开始。做好才扣料，中途离开可以重试。</p>' +
      (empty ? links + grid : grid + links),
    'bread'
  );
  if (!empty)
    teach(
      'cook',
      '挑一道食谱',
      '亮起的食谱都有材料。可以任选一道，装盘后才扣食材。',
      '.recipe:not(:disabled)'
    );
  else
    teach(
      'cook',
      '还缺一份食材',
      '去农场收一根胡萝卜，或去水边钓条鱼，再回来选亮起的食谱。',
      '[data-act="life:toFarm"]'
    );
}
function beginBake(i) {
  const [name, stock, j] = ingredients(i);
  if (mode !== 'bakery' || !stock[j]) return;
  desk(
    dishNames[i],
    `<div class="cookScene"><span class="mixBowl"></span><i id="spoon"></i></div>
 <h3 id="mixStep" class="playMsg">第 1 步 · 加入${name === '鱼获' ? fishNames[j] : name}</h3>
 <div id="mixKeys" class="lifeRow">${lbtn('mix:add', '把食材倒进去', 'sunny')}</div><p class="note">朝提示的方向搅拌，打好底后就能进烤箱啦。</p>`,
    'bread',
    'actionDesk'
  );
  mini = { game: 'mix', recipe: i, qty: -1, time: 0, dir: i % 2 };
  teach('cook', '搅拌 · 1/3', '先把食材倒进碗里，再跟着亮起的方向搅拌。', '#mixKeys button');
}
function mix(v) {
  const m = mini;
  if (m?.game !== 'mix') return;
  if (m.qty < 0) {
    m.qty = 0;
    el('mixKeys').innerHTML = lbtn('mix:0', '往左搅', 'sub') + lbtn('mix:1', '往右搅', 'sub');
  } else {
    if (+v !== m.dir) {
      el('mixStep').textContent = '换个方向，往' + (m.dir ? '右' : '左') + '搅一下！';
      return;
    }
    m.qty++;
    m.dir = 1 - m.dir;
    el('spoon').style.transform = 'rotate(' + (m.dir ? -37 : 37) + 'deg)';
  }
  if (m.qty === 6) return oven(m.recipe);
  teach(
    'cook',
    '搅拌 · 1/3',
    '左右交替搅拌六次。方向弄反也没关系，接着来。',
    '[data-act="life:mix:' + m.dir + '"]'
  );
  $('.mixBowl').style.setProperty('--mix', crops[m.recipe]?.color || '#ffcd77');
  el('mixStep').textContent = '第 1 步 · 往' + (m.dir ? '右' : '左') + '搅拌　' + m.qty + ' / 6';
}
function oven(i) {
  const middle = nativeTarget(i);
  desk(
    dishNames[i],
    `<div class="cookScene ovenScene"><img class="inOven" alt="" src="${dishPicture(i)}"></div>
 <h3 class="playMsg">第 2 步 · 指针到达绿色区时出炉</h3>
 <div class="heat"><b style="left:${100 * middle}%"></b><i id="heatNeedle"></i></div>
 <div class="lifeRow">${lbtn('takeOut', '现在出炉 · 空格', 'sunny')}</div>`,
    'bread',
    'actionDesk'
  );
  mini = { game: 'oven', recipe: i, time: 0, heat: 0, middle };
  teach(
    'cook',
    '烘烤 · 2/3',
    '等指针进入绿区时点「现在出炉」或按空格。错过了可以等下一圈。',
    '[data-act="life:takeOut"]'
  );
}
function takeOut() {
  const m = mini;
  if (m?.game !== 'oven') return;
  const grade=nativeGrade(m.heat,m.middle);
  desk(
    dishNames[m.recipe],
    `<h3 class="playMsg">第 3 步 · 在盘子里点三下，摆出你的花样</h3>
 <div class="finishPlate"><button aria-label="在这里放装饰" id="pastry" style="background-image:url('${dishPicture(m.recipe)}')" class="${[3, 6].includes(m.recipe) ? 'savory' : ''}"></button></div>
 <div class="lifeRow">${([3, 6].includes(m.recipe) ? ['小番茄', '罗勒叶', '柠檬片'] : ['红莓', '薄荷叶', '糖霜']).map((n, i) => lbtn('topping:' + i, n, i ? 'sub' : 'sunny')).join('')}</div>
 <div class="lifeRow">${lbtn('redo', '重新摆放', 'sub')}<button class="lbtn" id="packFood" data-act="life:packFood" disabled>装盘 0 / 3</button></div>`,
    'bread',
    'actionDesk'
  );
  mini = { game: 'finish', time: 0, recipe: m.recipe, grade, topping: 0, qty: 0 };
  plateLesson();
  el('pastry').addEventListener('click', (e) => {
    const p = mini;
    if (!p || p.qty >= 3) return;
    const box = el('pastry').getBoundingClientRect();
    const x = e.detail ? clamp((e.clientX - box.left) / box.width, 0.18, 0.82) : 0.3 + p.qty * 0.2;
    const y = e.detail ? clamp((e.clientY - box.top) / box.height, 0.19, 0.81) : 0.5;
    el('pastry').insertAdjacentHTML(
      'beforeend',
      `<i class="berry top${p.topping}" style="left:${x * 100}%;top:${y * 100}%"></i>`
    );
    el('packFood').disabled = ++p.qty !== 3;
    el('packFood').textContent = '装盘 ' + p.qty + ' / 3';
    if (p.qty === 3) plateLesson();
  });
}
function plateLesson() {
  if (mini.qty === 3)
    teach('cook', '装饰 · 3/3', '装饰齐啦！点「装盘」收进储物篮，或重新摆放。', '#packFood');
  else teach('cook', '装饰 · 3/3', '选一种装饰，在点心上点三个位置。也可以中途换一种。', '#pastry');
}
function packFood() {
  const m = mini;
  if (mode !== 'bakery' || m?.game !== 'finish' || m.qty !== 3) return;
  const l = state.life,
    i = m.recipe,
    [, stock, k] = ingredients(i),
    plate = el('pastry').cloneNode(true);
  plate.disabled = true;
  plate.removeAttribute('id');
  plate.classList.add('servedPlate');
  if (!stock[k]) return kitchen();
  [stock[k],state.cooked[i],l.food[i],l.leaves,l.chef[i]] =
    nativePlate(stock[k],state.cooked[i],l.food[i],l.leaves,l.chef[i],m.grade);
  learn(l.guide,'cook');
  home.showDish(i);
  const msg = sharedMoment('cook');
  save();
  chime(693, 880);
  desk(
    '新鲜出炉',
    `<div class="finishPlate">${plate.outerHTML}</div><div class="letterNote"><h3>${dishNames[i]}　${'★'.repeat(m.grade)}</h3><p>${['下次把指针停在绿色区试试吧。', '闻起来很香呀！', '火候刚刚好，香气都飘到窗外啦！'][m.grade - 1]} 已收入储物篮，能送给朋友。${msg}</p></div><div class="lifeRow">${lbtn('kitchen', '再做一份')}${lbtn('pantry', '看看成品', 'sub')}</div>`,
    'bread'
  );
}
Object.assign(lifeActions, {
  kitchen,
  ovenTrip: () => gameAction('walkTo', '4'),
  mix,
  takeOut,
  topping: (i) => {
    if (mini?.game === 'finish') {
      mini.topping = +i;
      document
        .querySelectorAll('[data-act^="life:topping:"]')
        .forEach((b, j) => (b.className = 'lbtn ' + (j === +i ? 'sunny' : 'sub')));
    }
  },
  redo: () => {
    if (mini?.game === 'finish') {
      el('pastry').replaceChildren();
      mini.qty = 0;
      el('packFood').disabled = true;
      el('packFood').textContent = '装盘 0 / 3';
      plateLesson();
    }
  },
  packFood,
});
