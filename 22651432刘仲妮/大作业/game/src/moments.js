// 两位邻居、一件小事。place 是驻足点，via 用于结伴去第二处地方；末尾两种决定都能留下纪念。
// 每个结尾依次保存玩家的话、当场回应、留下的物件、第二天的来信。
const moments = [
  {
    title: '会散步的雏菊',
    pair: [5, 12],
    place: 'doorstep',
    cue: '花盆又挪了一点',
    first: '咦，{你}，我昨天明明把雏菊放在门边。今天它又往外走了一小步……',
    action: '蹲下看看花盆',
    detail: '泥上有两道浅浅的拖痕。顺着看过去，尽头刚好有一小块阳光。',
    other: '是我挪的。屋檐挡着光了，每天搬一次，倒也不重。你说，拿这几块木头做点什么？',
    gesture: 'tend',
    later: [
      '高凳底下有几根干草。我把钉子又敲紧了一点。万一有谁打算住下呢。',
      '要不要推一小段？我换了三个轮子。吱呀响的那个，给小满留着了。',
    ],
    ends: [
      [
        '给它做个高凳',
        '这个高度好。以后路过，你连腰都不用弯，就能闻到花香了。',
        '高凳上的雏菊',
        '早上量过了，凳子刚好够高。小满在凳子底下放了一碟水。现在麻雀也有个躲太阳的地方了。',
      ],
      [
        '装上轮子，陪它散步',
        '嗯，轮子我有现成的。慢点推，花瓣会痒。',
        '雏菊小推车',
        '小车的右轮有点响，我正想给它上油。小满说先别，她在屋里一听见吱呀声，就知道花出门了。',
      ],
    ],
  },
  {
    title: '面包袋上的两个洞',
    pair: [9, 14],
    place: 'oven',
    via: 'ramp',
    cue: '安安在折纸袋',
    first: '飞白每回来买面包，都让我在袋子上剪两个洞。我怕面包凉，今天偷偷给他多套了一层。',
    action: '拿起纸袋看一看',
    detail: '两个小洞正好能穿过一根鞋带。袋口画了一块滑板，旁边是个歪歪扭扭的笑脸。',
    walk: '去滑板坡问问飞白',
    other: '哈哈，你来得正好！我把面包挂在这儿，新手摔了跟头，坐下就能吃一个。我头一天学的时候可摔了八次！',
    gesture: 'wave',
    later: [
      '够得着吧？我第一次摔跤的时候，要是也有人把面包放这么低就好啦。',
      '有人写了个零，后面加了一行小字，今天只坐在这里看。嘿，明天我教他！',
    ],
    ends: [
      [
        '把袋子挂低一点',
        '对呀，坐在地上也能拿到！来，我蹲着，你帮我看高度。',
        '低低的面包架',
        '今天有个人坐了好久，一口气吃了两只。他说准备再试一次。猜怎么着？这回滑到坡底了！',
      ],
      [
        '留张「我也摔过」的小牌',
        '我先写！八次……等等，滚进草丛那回也算，九次！',
        '滑板坡的小牌',
        '牌子上多了好多数字。最底下一行写着「今天摔了一次，明天还来」。我也约了明天见。',
      ],
    ],
  },
  {
    title: '书里有扇窗',
    pair: [4, 13],
    place: 'books',
    cue: '书页里透出一抹蓝',
    first: '这本书，每次还回来，窗户外面的景色就变一次。今天轮到你翻开了。',
    action: '把书举到光里',
    detail: '书签上剪了扇小窗。有人在后面夹了一张河景，窗沿还趴着一只铅笔画的小猫。',
    other:
      '啊，被你看到了。我搬来那天不敢和人搭话，就画了窗外的河。隔天再来，窗边多了一只猫。今天画点什么？',
    gesture: 'read',
    later: [
      '猫快把毛线拆完了。等线绕回第一页，我想在那儿画一双织毛衣的手。',
      '现在每次来，先看看对面窗户里有谁。今天是一盆花。很像你家门口的那盆。',
    ],
    ends: [
      [
        '给猫添个毛线球',
        '那我画一根长长的线，一直绕到下一页。说不定有人会接着画。',
        '线团和一本书',
        '翻到最后一页才找到线头。有人把它织成了一条小围巾，围在猫脖子上。',
      ],
      [
        '再画一扇亮着灯的窗',
        '两扇窗隔着一条河。嗯……我要让这边的小猫朝那边招招手。',
        '窗边的阅读灯',
        '对面窗台上多了一只小狗。它在摇尾巴，铅笔把纸都快涂破了。',
      ],
    ],
  },
  {
    title: '稻草人的午休',
    pair: [10, 11],
    place: 'crops',
    cue: '稻草人戴了两顶帽子',
    first: '我清点过了。田里两个稻草人，今天却有三顶草帽。多的那顶还在动。你帮我扶一下帽檐？',
    action: '轻轻抬起帽檐',
    detail: '一只小麻雀歪着脑袋。帽子里铺了软草，缝隙间藏着几颗玉米粒。',
    other: '嘘，是我给它借的遮阳伞！它每天都跟着你们来上班。要不要给这位小帮手留个午休的地方？',
    gesture: 'tend',
    later: [
      '瞧，连麻雀都有老位子了。它们给门口空了一小块，要不要也坐一会儿？',
      '我刚换的水。你站到我这边来，不然等下连你也得洗个澡啦！',
    ],
    ends: [
      [
        '支个有屋檐的小食堂',
        '小食堂开张啦。第一位客人，玉米粒要大份还是小份？',
        '麻雀食堂',
        '它真带朋友来吃饭了。方正一边说要按顺序排队，一边添了第三只小碟子。',
      ],
      [
        '放一碗水给它洗澡',
        '我去拿浅一点的碟子。哎呀，它已经踩进我的杯子了！',
        '小鸟浴盆',
        '午休时听见扑通扑通的声音。小家伙们挨个跳进去，又跑到方正的清单上踩脚印。',
      ],
    ],
  },
  {
    title: '慢两分钟的钟',
    pair: [0, 8],
    place: 'clock',
    cue: '知远仰头看了好久',
    first: '石川说钟楼慢了两分钟。奇怪，我校过三次，分秒不差。要不要和我一起等它走到整点？',
    action: '在钟下等一会儿',
    detail: '报时前，石川从转角走来，手里提着一壶热茶。他在长椅边留出了一个位置。',
    other: '是我把自己的表拨快了两分钟。这样能在钟响之前，和知远喝口茶。今天多带了个杯子，坐哪儿？',
    gesture: 'look',
    later: [
      '我在树荫边上做了个记号。今天比昨天移了半个杯子，咱们也往里坐一点。',
      '热茶三杯，饼干四块。多的那块给谁？我想，等下一个路过的人来。',
    ],
    ends: [
      [
        '坐到树荫里',
        '背阴的位子，早上九点到十点都很凉快。我把第三只杯子也放这儿了。',
        '树荫下的茶盘',
        '今日记录，喝茶用时七分钟。我把表调回来了。以后我们可以早一点出门，慢一点喝。',
      ],
      [
        '在长椅边摆张小桌',
        '好。我记下了，三只杯子，一张桌子，还差……一碟饼干。',
        '钟下的小茶桌',
        '知远画了张桌子的图纸，留了第四只杯子的位置。他说路过的人也许会想坐一坐。',
      ],
    ],
  },
  {
    title: '最轻的一声掌声',
    pair: [15, 6],
    place: 'show',
    cue: '乐台上传来很轻的拍手声',
    first: '我在练习谢幕！可我一鞠躬，台下就响起一声小小的「啪」。你听听，是从哪儿来的呀？',
    action: '跟着她鞠个躬',
    detail: '啪。前排那张折椅合上了。夏和从椅背后探出头，手里拿着一条长围巾。',
    other: '昨天有个小朋友说，很想上台，可是站在这儿就说不出话。我想和他先练练谢幕。你也愿意来吗？',
    gesture: 'music',
    later: [
      '你听，第一排又传来掌声了。台上还空着呢。原来是小家伙们在互相打气。',
      '上次演毛毛虫的那几只袜子都洗好啦。晒在一起，风一吹，又开演了。',
    ],
    ends: [
      [
        '坐在前排轻轻鼓掌',
        '对，就这么轻。让他知道我们在听，又不会吓一跳。',
        '前排的软垫',
        '他今天说了两个字，「谢谢」。大家都学着你的样子，小小声地鼓了好久的掌。',
      ],
      [
        '拉起围巾，做一块小幕布',
        '先露出一只手，再露出一张脸。就算只挥挥手，也是一场演出。',
        '围巾小舞台',
        '今天幕布后伸出三只戴着袜子的小手，演了一出毛毛虫找鞋。可颂笑得差点忘了谢幕。',
      ],
    ],
  },
  {
    title: '开往云朵的船',
    pair: [3, 1],
    place: 'lake',
    cue: '桥边停着一只纸船',
    first: '我宣布，这是一艘会往天上开的船。你不信？先别反驳，来这边看一眼！',
    action: '沿船头望向水面',
    detail: '纸船靠在桥栏边，船头正对着水里的一朵云。风吹过，云慢慢驶进了船底。',
    other: '严格来说，是云经过了船。唔……换一个角度，船真的在开。我们给它安一面什么帆？',
    gesture: 'look',
    later: [
      '有天我看见两颗星星叠在了一起。一颗在帆上，一颗在水里……差点忘记许愿。',
      '写了七页风向记录。最后一页只有一行字，今天没风，和朋友一起吹。',
    ],
    ends: [
      [
        '折一面星星帆',
        '那夜里也能开了。星星落在湖里的时候，刚好可以给它带路。',
        '星星帆纸船',
        '昨晚我等到星星亮起来。言午没说话，只把船头悄悄转向了最亮的那一颗。',
      ],
      [
        '用一片叶子做帆',
        '试试叶柄朝下。它居然真的能指风向……快，趁风没停，再看一会儿。',
        '叶子帆纸船',
        '今天没有风。我和言午趴在桥栏上轮流吹气。有一小会儿，我忘了自己是来测风速的。',
      ],
    ],
  },
  {
    title: '地图空白的那一角',
    pair: [7, 2],
    place: 'band',
    via: 'picnic',
    cue: '栗子把地图摊反了',
    first: '{你}！这张地图快画完啦，可是左下角空了一小块。我问南乔画什么好，她递给我一张餐巾。你看！',
    action: '展开餐巾',
    detail: '餐巾上画着三只杯子、一棵树，还有一条弯弯的小路。路旁沾着一粒面包屑。',
    walk: '沿着小路去野餐草坪',
    other:
      '你们到了。地图上有面包屋、有集市，却没有能坐下来吃午饭的地方。我给你们俩都留了位子。这里叫什么好？',
    gesture: 'write',
    later: [
      '我试过了，五分钟刚好够分完一只橘子。来，剩下的时间都归你安排。',
      '多带的杯子又用上了。以后带几只？嗯，不设上限，篮子里能装多少就带多少。',
    ],
    ends: [
      [
        '叫「再坐五分钟」',
        '通过。今天下午第一件事，大家一起再坐五分钟。',
        '野餐毯和三只杯子',
        '今天午饭后，栗子没急着收画笔。我看了眼表，也把下午的会往后挪了五分钟。',
      ],
      [
        '叫「总有个空位」',
        '那每次出门就多带一只杯子。下一位路过的朋友，想坐就能坐。',
        '多一只杯子的野餐篮',
        '今天多带的杯子用上了。一位迷路的邻居坐下来，告诉我们一条比地图上更近的小路。',
      ],
    ],
  },
];

// 每天只留下一件新回忆。按时段、天气推荐一处，但散步时也能在别处偶遇。
// 看过开场后仍能径直离开，主动凑近观察才把这一页折起来，跨天也能接着看。
function momentSite(i, step = 0) {
  const m = moments[i],
    key = step === 2 && m.via ? m.via : m.place;
  const [name, x, z] = key === 'doorstep' ? ['我家门前', door.x, -0.98] : townStops[key];
  return { name, x, z, key };
}
function unreadMoments() {
  const day = today().day;
  return state.life.moments.flatMap((r, i) => (r && !r.read && day > r.day ? [i] : []));
}
function canStroll() {
  return freeHours() && state.life.walkDay !== today().day;
}
function momentAtIndex(i) {
  const l = state.life;
  if (!canStroll() || !moments[i]) return null;
  if (l.walk && l.walk.i !== i) return null;
  const again = !!l.moments[i];
  if (again && !l.moments.every(Boolean)) return null;
  const step = again ? 2 : l.walk?.step || 0;
  return { i, step, again, ...momentSite(i, step) };
}
function nearbyMoment() {
  if (!canStroll() || !['town', 'bakery', 'room'].includes(mode)) return null;
  for (let i = 0; i < moments.length; i++) {
    const q = momentAtIndex(i);
    if (
      q &&
      (mode === 'town'
        ? distance(state, q) < 4.15
        : mode === 'bakery'
          ? q.key === 'oven'
          : q.key === 'doorstep' && getVisitor() < 0)
    )
      return q;
  }
  return null;
}
function suggestedMoment() {
  if (!canStroll()) return null;
  const d = today(),
    l = state.life;
  if (l.walk) return momentAtIndex(l.walk.i);
  const order =
    d.day === 1
      ? [0, 1]
      : d.wet
        ? [6, 2]
        : d.hour >= 17
          ? [5, 4]
          : d.feast
            ? [7, 1]
            : [1, 3, 2, 4, 7, 6, 5, 0];
  for (const i of [...order, ...moments.map((_, j) => j)]) {
    if (!l.moments[i]) return momentAtIndex(i);
  }
  return momentAtIndex((d.day - 1) % moments.length);
}
function momentCaption() {
  if (unreadMoments().length) return '有邻居来信啦';
  if (state.life.walk) return '接着上次的散步';
  if (state.life.walkDay === today().day) return '今天的回忆';
  return freeHours() ? '出门走走' : '翻翻旧时光';
}
function momentHint(q) {
  const letters = unreadMoments().length;
  if (!q && !letters) return '';
  const line = q
    ? q.again
      ? '在这里坐一会儿'
      : q.step
        ? '接着上次的散步'
        : moments[q.i].cue
    : '有邻居寄来一封信';
  return `<button class="momentHint" data-act="life:nearMoment">${q ? blossom : icon('moments', 22)}<span>${line}</span><kbd>Q</kbd></button>`;
}
function openNearbyMoment() {
  const q = nearbyMoment();
  if (q) return walkToMoment(q.i);
  const [letter] = unreadMoments();
  if (letter != null) return readMoment(letter);
  return momentBook();
}
function momentChatButton(p) {
  const j = people.indexOf(p);
  const mail = unreadMoments().find((i) => moments[i].pair[1] === j);
  if (mail != null) return answer('life:mail:' + mail, '后来怎么样啦？', icon('moments', 20));
  const i = moments.findIndex((m) => m.pair[0] === j);
  if (i < 0 || !momentAtIndex(i) || getVisitor() >= 0) return '';
  return answer('life:moments:' + i, '一起走走？', icon('steps', 21));
}
function momentMailButton(j) {
  const i = unreadMoments().find((id) => moments[id].pair[1] === j);
  return i == null ? '' : lbtn('mail:' + i, '聊起那天的事', 'sub');
}
function momentBook(prefer) {
  const entries = state.life.moments;
  const q = momentAtIndex(Number(prefer)) || nearbyMoment() || suggestedMoment(),
    d = today();
  const notes = entries.flatMap((r, i) => (r ? [i] : [])).sort((a, b) => entries[b].day - entries[a].day);
  const messages = unreadMoments();
  const letter = messages
    .map((i) => {
      const n = people[moments[i].pair[1]];
      return `<button class="dailyMail g${n.group}" data-act="life:mail:${i}"><img src="${portrait(n)}" alt=""><span><b>${n.name}的来信</b><small>还记得「${moments[i].title}」吗？</small></span>${icon('moments', 25)}</button>`;
    })
    .join('');
  let outing = '';
  if (q) {
    const m = moments[q.i],
      a = people[m.pair[0]],
      b = people[m.pair[1]];
    const label =
      q.step === 2 && m.via && !q.again ? m.walk : q.again ? '故地重游' : q.step ? '接着听' : '过去看看';
    const title = q.again ? '再去看看' + keptTrinket(m, entries[q.i]) : q.step ? m.title : m.cue;
    const note = q.again
      ? '今天和' + b.name + '在老地方聊会儿天吧。'
      : q.step === 2 && m.via
        ? m.detail
        : q.step
          ? '上次和' + a.name + '在这儿停了一会儿。'
          : '听说' + a.name + '在' + q.name + '。路过的时候，停下来聊两句吧。';
    outing = `<div class="dailyPage g${a.group}"><div class="dailyFace"><img alt="" src="${portrait(a)}">${blossom}</div><div><small>${q.name}　·　${q.step ? '那天的事' : '今天路过'}</small><h3>${title}</h3><p>${note}</p>
   <div class="lifeRow">${lbtn('stroll:' + q.i, label)}${state.life.walk ? lbtn('pauseWalk', '改天再说', 'sub') : ''}</div></div></div>`;
  } else {
    const note =
      state.life.walkDay === d.day
        ? '今天的故事收好啦。明天再来看看，也许有人会寄信给你。'
        : '街灯亮着，大家都回家啦。早上 6 点以后再出门走走吧。';
    outing = `<p class="letterNote">${note}</p>`;
  }
  const pasted = notes
    .filter((i) => !messages.includes(i))
    .map((i) => {
      const m = moments[i],
        r = entries[i],
        p = people[m.pair[0]];
      return `<button class="dailyMemory g${p.group}" data-act="life:mail:${i}"><img alt="" src="${portrait(p)}"><span><b>${m.title}</b><small>第 ${r.day} 天 · ${keptTrinket(m, r)}</small></span>${icon('right', 16)}</button>`;
    })
    .join('');
  desk(
    '小镇日常',
    outing +
      letter +
      `<p class="note">路过时点点小花，或按 Q。一天留一段新回忆，错过了还能再遇见。</p>` +
      (pasted ? '<h3>那天的事</h3>' + pasted : '') +
      `<div class="lifeRow">${lifeBack()}${lbtn('tomorrow', '明天早晨', 'sub')}</div>`,
    'moments',
    'momentBook'
  );
}
function keptTrinket(m, r) {
  return r.talent != null ? handiwork[r.talent][3] : m.ends[r.choice][2];
}
function readMoment(value) {
  const i = +value,
    r = state.life.moments[i],
    m = moments[i];
  if (!r || !m) return momentBook();
  const [choiceText, , item, reply] =
      r.talent != null
        ? [handiwork[r.talent][0], null, handiwork[r.talent][3], handiwork[r.talent][4]]
        : m.ends[r.choice],
    a = people[m.pair[0]],
    b = people[m.pair[1]],
    arrived = today().day > r.day;
  if (arrived && !r.read) {
    r.read = true;
    save();
  }
  const text = arrived
    ? `<div class="dailyLetter g${b.group}"><img src="${portrait(b)}" alt=""><b>致 ${escapeLife(state.actor.name)}</b><p>${reply}</p><footer>—— ${b.name}</footer></div>`
    : '<p class="note">信还在路上，明天再来看看吧。</p>';
  desk(
    m.title,
    `<div class="dailySnippet">${blossom} 第 ${r.day} 天 · ${momentSite(i, 2).name}</div>
 <p>那天和${a.name}、${b.name}在一起。我说「${choiceText}」。</p>${text}
 <p class="note">留在镇上的纪念 · ${item}</p>
 <div class="lifeRow">${lifeBack('moments', '小镇日常')}${lbtn('revisit:' + i, '去那里看看')}</div>`,
    'moments'
  );
}
function walkToMoment(value) {
  const q = momentAtIndex(+value);
  if (!q) return momentBook();
  if (mode === 'town' && distance(state, q) < 2.45) return playMoment(+value);
  goSpot(q.x, q.z, 'arriveMoment:' + q.i, q.name);
}
function playMoment(i) {
  const q = momentAtIndex(+i);
  if (!q || mode !== 'town' || distance(q, state) > 2.47) return momentBook();
  const m = moments[q.i],
    [a, b] = m.pair;
  if (q.again) {
    const r = state.life.moments[q.i];
    showMoment(
      q,
      b,
      r.talent != null ? handiwork[r.talent][4] : m.later[r.choice],
      answer('life:rest:' + q.i, '再坐一会儿'),
      r.choice
    );
    return;
  }
  if (q.step === 0) {
    showMoment(
      q,
      a,
      m.first,
      answer('life:notice:' + q.i, m.action) + answer('close', '等会儿再来', icon('steps', 20))
    );
    return;
  }
  if (q.step === 1) {
    const next =
      m.walk ||
      ['听听阿拓的主意', '', '翻到下一页', '给它留个位置', '和石川喝杯茶', '坐到第一排', '问问小弦', ''][
        q.i
      ];
    showMoment(q, a, m.detail, answer('life:follow:' + q.i, next), null, true);
    return;
  }
  showMoment(
    q,
    b,
    m.other,
    m.ends
      .map((e, j) => answer('life:chooseMoment:' + q.i + ',' + j, e[0], j ? icon('sprout', 20) : blossom))
      .join('') + (q.i === 0 ? talentChoice() : '')
  );
}
// 只有在场时才能推进。走到一半关掉游戏，或等到次日再回来，都从这个驻足点继续。
function nextBeat(i, step) {
  const q = momentAtIndex(+i);
  if (!q || q.again || q.step !== step - 1 || mode !== 'town' || distance(state, q) > 2.47) return;
  state.life.walk = { i: +i, step };
  save();
  if (step === 2 && moments[q.i].via) return walkToMoment(q.i);
  playMoment(q.i);
}
function finishMoment(i, choice, craft = null) {
  const q = momentAtIndex(i);
  if (!q || q.step !== 2 || mode !== 'town' || distance(state, q) > 2.47) return;
  const l = state.life,
    m = moments[i];
  if (!q.again && ![0, 1].includes(choice)) return;
  l.walkDay = today().day;
  l.walk = null;
  if (!q.again) {
    l.moments[i] = { day: l.walkDay, choice, read: false, ...craft };
    const [a, b] = m.pair.map((j) => people[j]);
    for (const p of [a, b]) {
      const bond = (state.bonds[p.id] ??= { visits: 0, gifts: 0 });
      bond.shared = (bond.shared || 0) + 1;
    }
    noteLife(
      '和' +
        a.name +
        '、' +
        b.name +
        '一起，在' +
        q.name +
        '留下了' +
        (craft ? handiwork[craft.talent][3] : m.ends[choice][2]) +
        '。'
    );
  } else noteLife('在' + q.name + '停下脚步，又聊起「' + m.title + '」。');
  sharedMoment('stroll');
  save();
  if (q.again) return closeDialog();
  showMoment(
    q,
    m.pair[1],
    craft ? handiwork[craft.talent][2] : m.ends[choice][1],
    answer('close', '把这天记下来', icon('moments', 23)) +
      answer('life:momentPhoto', '一起拍张照', icon('camera', 22)),
    choice
  );
}
// 再访没有重复奖励。当天先看看刚做好的物件，第二天起能听到对应选择的后续。
function revisitMoment(value) {
  const i = +value;
  if (!state.life.moments[i]) return;
  const site = momentSite(i, 2);
  if (mode === 'town' && distance(state, site) < 2.45) return rememberMoment(i);
  goSpot(site.x, site.z, 'remember:' + i, site.name);
}
function rememberMoment(value) {
  const i = +value,
    r = state.life.moments[i],
    m = moments[i],
    site = momentSite(i, 2);
  if (!r || mode !== 'town' || distance(state, site) > 2.47) return;
  if (momentAtIndex(i)?.again) return playMoment(i);
  if (r.day === today().day || !freeHours()) {
    closeDialog();
    toast('还在这里呢。' + keptTrinket(m, r) + '。');
    return;
  }
  showMoment(
    { i, step: 2, again: true, ...site },
    m.pair[1],
    r.talent != null ? handiwork[r.talent][4] : m.later[r.choice],
    answer('close', '下次再聊', icon('steps', 21)) +
      answer('life:momentPhoto', '一起拍张照', icon('camera', 22)),
    r.choice
  );
}
Object.assign(lifeActions, {
  moments: momentBook,
  nearMoment: openNearbyMoment,
  mail: readMoment,
  stroll: walkToMoment,
  arriveMoment: playMoment,
  notice: (i) => nextBeat(i, 1),
  follow: (i) => nextBeat(i, 2),
  chooseMoment: (v) => finishMoment(...v.split(',').map(Number)),
  rest: (i) => finishMoment(+i),
  revisit: revisitMoment,
  remember: rememberMoment,
  touchMoment: (i) => (state.life.moments[i] ? revisitMoment(i) : walkToMoment(i)),
  pauseWalk: () => {
    state.life.walk = null;
    save();
    closeDialog();
    toast('换天再去，邻居们还会等你。');
  },
});
