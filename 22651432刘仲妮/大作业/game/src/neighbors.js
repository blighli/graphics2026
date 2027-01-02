// 每位居民的偏好、收礼回应、交心对白、写给玩家的信物。
const dear = [
  [
    '南瓜布丁',
    '切成四份，正好装进我画的那只方盒。等一下，我留一块给你。',
    '你来的那条小路，我悄悄加宽了一点。',
    '两人小屋的蓝图',
  ],
  [
    '月光鲈',
    '它的鳞片是自己发光，还是借了月光？啊，谢谢，我差点忘了说。',
    '今天的怪问题，我想先讲给你听。',
    '月光观察手记',
  ],
  ['番茄方披萨', '会议取消。趁热吃，你挑第一块。', '下午空出来了。这次听你的。', '一张空白日程'],
  [
    '玉米松饼',
    '有个问题。松饼分你一半以后，快乐是不是翻倍了？',
    '今天破例，我先听完你的理由。',
    '一枚两面都是正面的币',
  ],
  [
    '葵花籽饼干',
    '我会把碎屑留给窗外的麻雀。它也会记得你的。',
    '累的话，到我身边安静一会儿吧。',
    '一封没有寄出的信',
  ],
  ['向日葵', '呀，它带来了一小块白天。今晚我就把它放在枕边。', '我在诗里给你留了一行。', '晒过太阳的花签'],
  ['胡萝卜面包', '我正想找你去野餐呢。掰开，咱们一人一半！', '一起走吧，步子由你来定。', '一条编好的手绳'],
  [
    '草莓',
    '哇，红得像会蹦出来！走，咱们找个最高的地方吹着风吃！',
    '我攒了一口袋好消息给你！',
    '装满小计划的纸飞机',
  ],
  ['鸡蛋', '六点半煮，六点四十刚好出锅。明早你也来吃。', '给你的杯子还是左边第二只。', '一份手写的时刻表'],
  ['南瓜', '煮成一锅热汤刚刚好。我记得你上回那只小碗。', '外套挂这里吧，热茶还没凉。', '有名字的杯垫'],
  [
    '玉米',
    '不错，籽粒很齐。下一季留种的事，咱俩可以搭把手。',
    '今天的收尾我来。你先歇一会儿。',
    '两把配对的小尺子',
  ],
  [
    '云朵蛋糕',
    '你怎么知道今天正好缺一道甜点？第一勺当然要给你呀。',
    '你坐我旁边，我把椅子挪好啦。',
    '画着笑脸的餐巾',
  ],
  ['蓝尾鲷', '这尾巴的弧度……我知道桨该怎么修了。谢啦。', '工具箱没锁。用完放回去就好。', '一把刻字的扳手'],
  ['锦鲤', '等一下，先别动。水面上这一抹橘红，我要记住。', '今天的天色很适合画你。', '一幅口袋大小的肖像'],
  [
    '香草烤鱼',
    '闻到了吗？这就是冲过终点以后该有的味道！',
    '慢一点也行，我想和你走一段。',
    '一张双人赛号码牌',
  ],
  [
    '苹果蛋挞',
    '酥皮咔嚓一声，刚好是下一拍。来，再一起咬一口！',
    '第一排那个位置一直是你的！',
    '一张永久第一排的票',
  ],
];
function bondName(n) {
  return ['初见', '点头之交', '熟面孔', '好邻居', '朋友', '知心好友', '挚友'][
    [1, 3, 6, 9, 15, 25].filter((v) => n >= v).length
  ];
}
const favorite = (p) => dear[people.indexOf(p)][0],
  kindWords = (id) => dear[people.indexOf(person[id])][1];
function welcomeLine(p, line) {
  const b = state.bonds[p.id],
    r = relation(p).score;
  if (!b?.visits || b.chatDay === today().day) return line;
  if (b.lastGift && b.giftDay === today().day - 1) return '昨天的' + b.lastGift + '，我还记着呢。' + line;
  if (r >= 15) return dear[people.indexOf(p)][2] + line;
  if (r >= 6 && r < 9) return '对了，我最喜欢' + favorite(p) + '。' + line;
  return line;
}
function markGift(id, g, j) {
  const b = state.bonds[id],
    p = person[id];
  b.gifts++;
  b.lastGift = goods()[g][0][j];
  b.giftDay = today().day;
  if (favorite(p) !== b.lastGift) return 0;
  gainPal(people.indexOf(p), 1);
  return 1;
}
function ties() {
  const rows = people
    .map((p, i) => {
      const r = relation(p).score,
        b = state.bonds[p.id],
        d = today().day;
      const note = r >= 25 ? '赠予你「' + dear[i][3] + '」' : r >= 15 ? dear[i][2] : '最喜欢' + favorite(p);
      return `<button class="tie g${p.group}" data-act="life:${r >= 25 ? 'keepsign' : 'find'}:${i}"><img src="${portrait(p)}" alt=""><span><b>${p.name} · ${bondName(r)} ${r}</b><small>${note}</small><small>${b?.chatDay === d ? '聊过天' : '还没聊'}　${b?.giftDay === d ? '送过礼' : '可以送礼'}${r >= 15 ? '　♡ ' + favorite(p) : ''}</small></span>${icon(r >= 25 ? 'heart' : 'pin', 19)}</button>`;
    })
    .join('');
  desk(
    '友情手账',
    `<p>每天首次聊完 +1，送礼 +2，手作料理 +3，送对心意再 +1。每位邻居一天收一份礼物。</p><p class="note">好感 3 会挥手，6 会聊起喜好，9 可以邀约和串门，15 会说心里话，25 收下一件纪念。</p><div class="ties">${rows}</div><div class="lifeRow">${lifeBack('friends', '回到邀约')}</div>`,
    'heart'
  );
}
function keepsign(i) {
  const p = people[i];
  if (!p || relation(p).score < 25) return;
  desk(
    dear[i][3],
    `<div class="dailyLetter g${p.group}"><img src="${portrait(p)}" alt=""><b>给 ${escapeLife(state.actor.name)}</b><p>${dear[i][2]}<br>我把「${dear[i][3]}」放进你的手账里啦。</p><footer>—— ${p.name}</footer></div><div class="lifeRow">${lifeBack('ties', '收好纪念')}${lbtn('invite:' + i, '去找朋友')}</div>`,
    'heart'
  );
}
Object.assign(lifeActions, { ties, keepsign });
let parcel;
function passParcel(id) {
  if (mode !== 'town') return;
  const other = play.residents[people.indexOf(person[id])].actor;
  if (!other.root.visible || distance(other.root.position, play.player.position) > 4) return;
  discard(parcel?.root);
  const g = group(play.root);
  box(g, '#ffae54', 0, 0, 0, 0.34, 0.265, 0.28);
  box(g, '#fff1bc', 0, 0.09, 0, 0.358, 0.068, 0.303);
  box(g, '#df4f42', 0, 0, 0, 0.064, 0.282, 0.306);
  for (const s of [-1, 1]) ring(g, '#dd533b', s * 0.065, 0.187, 0.02, 0.057, 0.018);
  parcel = { root: fuse(g), other, start: time, owner: state.life };
}
function tickNeighbors(t) {
  if (parcel) {
    const { root, other, start, owner } = parcel,
      u = (t - start) / 1.22;
    if (u >= 1 || mode !== 'town' || owner !== state.life || !$('.conversation')) {
      discard(root);
      parcel = null;
    } else {
      const a = play.avatar;
      a.arms[1].rotation.x = -1.36;
      other.arms[1].rotation.x = -1.21;
      root.position.copy(inHand(a, play.root)).lerp(inHand(other, play.root), Math.min(1, u * 1.3));
      root.position.y += 0.17 + 0.43 * Math.sin(u * PI);
      root.rotation.y = t * 2;
      root.scale.setScalar(Math.min(1, u * 8, (1 - u) * 6));
    }
  }
  if (mode !== 'town' || !el('overlay').hidden) return;
  for (const e of play.residents) {
    if (!e.actor.root.visible || relation(e.info).score < 3 || e.visit.key === 'pal') continue;
    const d = distance(e, state);
    if (d > 5) e.greeted = false;
    if (!e.greeted && d < 3.5) {
      e.greeted = true;
      e.waveUntil = t + 1.45;
    }
    if (t < e.waveUntil) e.actor.activity('wave', t);
  }
}

// 玩家可以使用自己的方法，也可以照常选高凳或小推车。四种方法对应四种能留在街上的小物件。
const handiwork = [
  [
    '造一面追光镜',
    '让镜子对准太阳。转到金色刻线，花瓣就能接住光了。',
    '镜子把屋檐下也照亮了。不错，这回轮到阳光自己走过来了。',
    '追光镜',
    '早上麻雀在光斑上蹦了三下。镜子我又挪高了半寸，现在它们也有地方晒背。',
    0,
  ],
  [
    '编一串花铃',
    '挑两朵花，给雏菊编一个会响的伴儿。',
    '推一下就能听到花铃。以后小满在屋里写诗，也知道雏菊走到哪儿了。',
    '花铃车',
    '风吹了一夜，叮叮当当的。小满说花睡得很好，倒是我得给铃铛缝个小睡帽。',
    1,
  ],
  [
    '排一张照料表',
    '先看土，缺水才浇，最后移到阳光下。把三件事依次排好吧。',
    '每天轮流照料，行。给我留早班，我起得早。',
    '轮值小木牌',
    '今早有人在木牌背面多写了一行「记得给照顾花的人倒杯水」。旁边真的放着一杯。',
    0,
  ],
  [
    '做一只小风车',
    '朝风来的方向轻推叶片。看它转起来，再推两次！',
    '轮子装好了。你的小风车先转，车子才跟着走，看起来还真是它在领路。',
    '风车花车',
    '今天小满把车从坡上往下推，风车转得太快，把一只蝴蝶吓了一跳。等停下来，蝴蝶又回来了。',
    1,
  ],
];
const ownIdeas = [
  '量一量屋檐的阴影',
  '试试反射的角度',
  '规划采光的位置',
  '让太阳自己走过来',
  '让风替花捎一封信',
  '听听花想唱什么',
  '给窗边的人留一声招呼',
  '办场花朵音乐会',
  '记下每天的养护顺序',
  '别让照护的人太累',
  '把轮班安排好',
  '邀大家一起值日',
  '用余料做个转轴',
  '试一试叶片的配色',
  '把车推到顺风的地方',
  '给小车加点节奏',
];
function talentChoice() {
  const p = person[state.actor.id],
    w = handiwork[p.group];
  return answer('life:talent', p.id + ' · ' + w[0], icon('star', 21));
}
function daisyPlus(g, r) {
  const k = r?.talent;
  if (k == null) return;
  const x = 0.48,
    y = k % 2 ? 0.39 : 0.68;
  const pole = group(g, x, y, 0.24);
  tube(pole, '#9a5a36', 0, 0.47, 0, 0.024, 0.033, 0.97);
  const head = group(pole, 0, 0.96, 0.01);
  if (k === 0) {
    disc(head, '#e7a44b', 0, 0, 0, 0.308, 0.06, 10);
    disc(head, '#acf0ec', 0, 0, 0.039, 0.251, 0.032, 10);
    box(head, '#fffbdc', -0.055, 0.031, 0.065, 0.042, 0.336, 0.022, -0.62);
    for (let i = 0; i < 8; i++) {
      const a = (i * PI) / 4;
      box(head, '#ffc74e', 0.353 * Math.cos(a), 0.353 * Math.sin(a), 0, 0.107, 0.047, 0.03, a);
    }
  } else if (k === 1) {
    box(head, '#99603f', 0, 0, 0, 0.62, 0.053, 0.05);
    const hues = ['#ff918c', '#b097dc', '#77c5ed'];
    for (const j of [0, 1]) {
      const c = hues[r.buds?.[j] ?? j],
        dx = j ? 0.164 : -0.164;
      tube(head, '#fff3d1', dx, -0.14, 0, 0.01, 0.013, 0.3);
      petal(head, c, dx, -0.18, 0.044, 0.157, 6, '#ffe078');
      tube(head, '#efb541', dx, -0.375, 0, 0.035, 0.09, 0.12);
      ball(head, '#9a602e', dx, -0.45, 0, 0.029);
    }
  } else if (k === 2) {
    box(head, '#934b2c', 0, -0.14, 0, 0.65, 0.56, 0.07);
    box(head, '#ffedc7', 0, -0.14, 0.04, 0.57, 0.485, 0.023);
    for (let j = 0; j < 3; j++) {
      disc(head, ['#b96f48', '#58a0cf', '#e59225'][j], -0.168, -j * 0.13, 0.057, 0.044, 0.027);
      box(head, '#64784c', 0.07, -j * 0.13, 0.06, 0.245, 0.034, 0.023);
    }
  } else {
    for (let j = 0; j < 4; j++) {
      const leaf = group(head);
      leaf.rotation.z = (j * PI) / 2;
      rod(
        leaf,
        ['#fc8045', '#3cb8af', '#ffdf75', '#85acdb'][j],
        [0, 0, 0],
        [0.12, 0.27, 0],
        0.036,
        0.114,
        4
      );
    }
    ball(head, '#ffca51', 0, 0, 0.089, 0.074);
  }
  fuse(head);
  g.userData.daisyHead = head;
  g.userData.talent = k;
}
function windDaisy(o, t) {
  const a = o?.userData.daisyHead,
    k = o?.userData.talent;
  if (!a) return;
  if (k === 3) a.rotation.z = t * 3.18;
  if (k === 1) a.rotation.z = 0.114 * Math.sin(t * 3);
  if (k === 0) a.rotation.y = 0.37 * Math.sin(t * 1.6);
}
function makeDaisy() {
  const q = momentAtIndex(0);
  if (!q || q.again || q.step !== 2 || mode !== 'town' || distance(state, q) > 2.47) return;
  const p = person[state.actor.id],
    k = p.group,
    w = handiwork[k];
  showMoment(q, 12, ownIdeas[people.indexOf(p)] + '。' + w[1], '', w[5], true);
  $('.namepin div').textContent = p.id + ' · ' + w[0];
  momentView.craft = { k, angle: -2, buds: [], step: 0 };
  drawCraft();
}
function drawCraft() {
  const s = momentView,
    c = s.craft,
    k = c.k;
  discard(s.gift);
  const o = (s.gift = littleObject(0, handiwork[k][5]));
  o.position.set(0, 0.052, 0.64);
  s.root.add(o);
  daisyPlus(o, { talent: k, buds: c.buds });
  const head = o.userData.daisyHead;
  let labels = [],
    status = '';
  if (k === 0) {
    head.rotation.z = c.angle * 0.41;
    head.rotation.y = c.angle * 0.38;
    status =
      '转动镜面 · ' +
      (c.angle === 0
        ? '阳光对准了！'
        : c.angle < 0
          ? '向右 ' + -c.angle + ' 格'
          : '向左 ' + c.angle + ' 格');
    labels = ['向左转', '向右转'];
    box(o, '#ffbd33', 0.48, 2.09, 0.25, 0.045, 0.134, 0.055);
    box(head, '#fffae9', 0, 0.39, 0.069, 0.037, 0.144, 0.031);
    if (c.angle === 0) rod(o, '#fff4ab', [0.48, 1.62, 0.32], [-0.08, 1.49, 0.31], 0.025, 0.044);
  } else if (k === 1) {
    status = '编花铃 · ' + c.buds.length + ' / 2';
    labels = ['粉色花', '紫色花', '蓝色花'];
    head.scale.setScalar(0.57 + 0.23 * c.buds.length);
  } else if (k === 2) {
    status =
      (c.err ? '再想一想 · ' : '') + ['从花盆里开始', '泥土有点干', '最后，去找太阳', '排好啦'][c.step];
    labels = ['晒太阳', '摸摸土', '浇点水'];
  } else {
    status = ['风从左边吹来', '风从右边吹来', '风从左边吹来', '转起来啦'][c.step];
    labels = ['向左推', '向右推'];
  }
  const ok = [c.angle === 0, c.buds.length === 2, c.step === 3, c.step === 3][k];
  $('.answers').innerHTML =
    '<div class="craftTip">' +
    status +
    '</div>' +
    (ok
      ? answer('life:signDaisy', '和阿拓一起装好', icon('heart', 20))
      : labels
          .map((a, j) => answer('life:craftBeat:' + j, a, icon(k === 1 ? 'sprout' : 'star', 19)))
          .join('')) +
    answer('life:arriveMoment:0', '换个做法', icon('left', 18));
}
function craftBeat(v) {
  const c = momentView?.craft;
  if (!c) return;
  const j = +v;
  if (c.k === 0) c.angle = clamp(c.angle + (j ? 1 : -1), -3, 3);
  else if (c.k === 1) c.buds.push(j);
  else {
    c.err = [1, c.k === 2 ? 2 : 0, c.k === 2 ? 0 : 1][c.step] !== j;
    if (!c.err) c.step++;
  }
  chime(c.err ? 285 : 544 + 72 * (c.step + c.buds.length + c.angle));
  drawCraft();
}
function signDaisy() {
  const c = momentView?.craft;
  if (!c || ![c.angle === 0, c.buds.length === 2, c.step === 3, c.step === 3][c.k]) return;
  finishMoment(0, handiwork[c.k][5], { talent: c.k, buds: c.buds.slice() });
}
Object.assign(lifeActions, { talent: makeDaisy, craftBeat, signDaisy });
