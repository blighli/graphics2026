// 每位居民的心愿、邀请回信、到访对白和两种回应。按 people 顺序索引。
const socialLines = [
  [
    'stroll',
    '今天给散步留了半个钟头。路线嘛……先看看路上谁会叫住我们。',
    '沙发到窗边，刚好是七步。这里适合放一张什么桌子？',
    '图纸桌',
    '那我会把第一张设计图留在你这里。',
    '拼图桌',
    '一人拼一边，看看先碰头的是哪两块。',
  ],
  [
    'star',
    '我算过了，今晚的流星可能从东边来。嗯，或者……我们亲自看看？',
    '窗子里也有一颗月亮。你猜，是光在走，还是我们在走？',
    '试个实验',
    '等等，我去借一面镜子！',
    '就看一会儿',
    '好。偶尔也可以不急着找答案。',
  ],
  [
    'farm',
    '分工吧，你挑作物，我负责把篮子装满。',
    '这张茶几可以变成咱们的集市指挥台。第一件事做什么？',
    '排一张日程表',
    '我来划重点，休息时间也圈上了。',
    '先泡茶',
    '很好，开会前得照顾好我的搭档。',
  ],
  [
    'stroll',
    '我发现了个绝妙的旅行办法，出门不带地图。敢不敢陪我试试？',
    '如果把这屋子的地板换成弹簧，你觉得会怎样？',
    '沙发会起飞',
    '那就给它装一对翅膀，名字我都想好了！',
    '邻居会抗议',
    '有道理，那我先发明一双静音拖鞋。',
  ],
  [
    'read',
    '有篇故事我舍不得读完。最后一页，留给你翻。',
    '在这里写信，连笔尖的声音都能听见。寄往哪里好呢？',
    '寄给未来',
    '那就等下一个春天一起拆开。',
    '寄给老朋友',
    '我想，那个人会把它收进最喜欢的书里。',
  ],
  [
    'flower',
    '小路旁的花都醒了。能一起去温室，扎一束像今天的花吗？',
    '你家的光落在地毯上，像一小块融化的蜂蜜。给它取个名字吧。',
    '午后的岛',
    '我在岛边停好小船，今天就不赶路了。',
    '光的来信',
    '那我就用一朵压花给太阳回信。',
  ],
  [
    'festival',
    '广场那边在准备庆典，大家都等着呢。你来带第一声欢呼吧！',
    '大家来你家玩，会不会有点挤？我在想座位怎么排。',
    '围成一圈',
    '正好！这样谁说话，大家都能看见。',
    '留个安静角落',
    '我去放个靠垫，想独处的人也会舒服。',
  ],
  [
    'photo',
    '相机带了吗？我要把今天画进绘本，封面得有咱们俩！',
    '啊，你这里简直像一本没写完的旅行日记！下一站去哪？',
    '追一朵云',
    '出发出发！就算迷路也是新的一页。',
    '躲在被子里',
    '那就是枕头山探险啦！我负责带零食！',
  ],
  [
    'fish',
    '鱼漂、线轴、抄网，我都清点过了。出发前再确认一遍地点。',
    '门边的鞋子我顺手排好了。轮到收拾书架了。',
    '按日期排',
    '从第一本开始，一天的事就都有了位置。',
    '按颜色排',
    '我记一下色序。下回找书就很快了。',
  ],
  [
    'cook',
    '面团已经醒好了。一起去烤点心吧，我会提醒你戴手套的。',
    '我带了两块小饼干。你想把哪一块留到明早？',
    '留香草的',
    '那我用油纸包起来，早晨还会很酥。',
    '和你分着吃',
    '嗯，刚好趁热。明早我再给你送一袋。',
  ],
  [
    'farm',
    '今天的收获清单我带来了。先从熟透的那一畦开始。',
    '这边光线不错。你最常在哪儿做计划？',
    '就在茶几上',
    '那就放一本日历，每天划掉一件事。',
    '边走边想',
    '下次沿河走一圈，我来帮你记要点。',
  ],
  [
    'cook',
    '我有张茶会食谱。一起烤一盘，等大家来尝，好不好？',
    '杯子都摆好了！等会儿还有谁会来吗？',
    '今天只有我们',
    '那我能把最近的小事都讲给你听啦。',
    '叫上邻居吧',
    '我再摆几只杯子，连窗边也有位子。',
  ],
  [
    'fish',
    '线轮修好了。走，去水边试一竿。',
    '柜脚有点晃。手边有软木片吗？',
    '递给他木片',
    '垫上了。试试，稳了。',
    '跟着学',
    '先找短的那只脚。对，就那儿。',
  ],
  [
    'art',
    '今天的河水里有一抹蓝，我想和你一起把它留住。',
    '窗边还缺一点颜色。你想添什么？',
    '一小片海蓝',
    '好。像把远处的海搬了过来。',
    '一抹杏黄',
    '阳光落在上面，屋子就暖了。',
  ],
  [
    'ride',
    '去乐园跑一圈！摩天轮到顶的时候，谁先找到自己家？',
    '从你家走到滑板坡，你猜我能多快？',
    '现在就计时',
    '先把这杯水喝完，马上出发！',
    '慢慢逛过去',
    '行，今天比谁发现的小路多。',
  ],
  [
    'photo',
    '快，给我三秒摆个姿势！今天的照片要像演出海报一样闪亮。',
    '这一小块地毯就是舞台。你来点个开场动作吧！',
    '转一个圈',
    '哒哒！掌声送给我的首席编舞。',
    '一起谢幕',
    '第一场客厅演出圆满结束！再来一场？',
  ],
];
const taskInfo = {
  fish: ['一起钓鱼', '在桥上或码头钓到一条鱼', 'fish'],
  cook: ['分一炉点心', '在面包屋亲手做完一道料理', 'bread'],
  photo: ['拍张合影', '用相机拍一张照片并收入相册', 'camera'],
  farm: ['田间帮手', '在农场收获一次，批量收获也可以', 'sprout'],
  read: ['共读一本书', '到森林书屋，把短篇翻到末页', 'book'],
  ride: ['乐园兜风', '在乐园完整乘坐一次游乐设施', 'star'],
  art: ['河畔写生', '到画坊画完一幅画并装裱', 'edit'],
  flower: ['花束之约', '在温室扎好一束花', 'sprout'],
  star: ['一起看流星', '天黑后去观星台看见一颗流星', 'moon'],
  stroll: ['街角漫步', '一起停下来，听完街角的小故事', 'moments'],
  commons: ['街角搭档', '一起建一个项目，或在建好的街角体验一次活动', 'build'],
  festival: ['去赶庆典', '一起完成当天的节日挑战', 'calendar'],
};
let visitor = null;
function getVisitor() {
  return visitor?.life === state.life && mode === 'room' ? visitor.i : -1;
}
function endVisit() {
  if (visitor) {
    visitor = null;
    play?.syncResidents(state.minutes, true);
  }
}
function gainPal(i, n) {
  const b = state.bonds[people[i].id];
  if (b) b.shared = (b.shared || 0) + n;
}
function friendGrid() {
  const l = state.life,
    b = companion();
  const rows = people.map((p, i) => ({ p, i, r: relation(p) })).sort((a, b) => b.r.score - a.r.score);
  desk(
    '好友邀约',
    `<div class="lifeRow">${lbtn('ties', '友情手账 · 礼物与纪念', 'sub')}</div><p>好感满 9 点可以结伴或请到家里。每天 06:00 至 21:00 可以一起玩，晚上各自回家。</p>
 ${b ? lbtn('party', '正在和' + people[b.i].name + '同行') : ''}
 ${dayLetter()}<div class="palGrid">${rows
   .map(
     ({
       p,
       i,
       r,
     }) => `<button class="palCard g${p.group}" data-act="life:${r.friend ? 'invite' : 'find'}:${i}">
 <img src="${portrait(p)}" alt=""><div><b>${p.name} <small>${p.id}</small></b><small>${r.friend ? '最爱 · ' + taskInfo[socialLines[i][0]][0] : '好感 ' + r.score + ' / 9'}</small></div><em>${r.friend ? '邀请' : '去找'}</em></button>`
   )
   .join('')}</div>
 <div class="lifeRow">${lifeBack()}${lbtn('diary', '翻看回忆', 'sub')}</div>`,
    'heart'
  );
  if (b || getVisitor() >= 0) return;
  if (!freeHours())
    teach('invite', '邻居们休息啦', '每天早上 6 点到晚上 9 点前可以邀约。点时钟可以把时间调到正午。');
  else if (rows.some((row) => row.r.friend))
    teach(
      'invite',
      '选个朋友 · 1/2',
      '点标着「邀请」的朋友，看看对方喜欢去哪里。',
      '[data-act^="life:invite:"]'
    );
  else
    teach(
      'invite',
      '先从打招呼开始',
      '好感满 9 点就能相约。点「去找」，每天第一次聊完加 1 点，送礼至少加 2 点。',
      '.palCard'
    );
}
function inviteButton(p) {
  const i = people.indexOf(p);
  if (!relation(p).friend) return '';
  if (getVisitor() === i) return answer('life:host', '招待朋友', icon('house', 21));
  if (companion()?.i === i) return answer('life:party', '今天的约定', icon('heart', 21));
  return answer('life:invite:' + i, '一起出去玩', icon('heart', 21));
}
function palIntro(i, text) {
  const p = people[i];
  return `<div class="palIntro g${p.group}"><img src="${portrait(p)}" alt=""><div><b>${p.name} · ${p.id}</b><p>${text}</p></div></div>`;
}
function freeHours() {
  const h = today().hour;
  return h >= 6 && h < 21;
}
function invite(i) {
  i = +i;
  const p = people[i],
    l = state.life;
  if (!p || !relation(p).friend) return friendGrid();
  if (companion()) return party();
  if (getVisitor() >= 0) return hostGuest();
  if (!freeHours()) {
    desk(
      '晚安，明天见',
      palIntro(i, '今天有点晚啦，明早 6 点以后再约我吧。') +
        calendarLine() +
        lifeBack('friends', '我的朋友'),
      'moon'
    );
    return teach(
      'invite',
      '等天亮再出门',
      '点「明早 09:00」会直接到第二天。想留在今天，可以先关掉这页。',
      '[data-act="life:tomorrow"]'
    );
  }
  const [fav, line] = socialLines[i];
  const keys = [
    ...new Set([
      fav,
      'photo',
      'fish',
      'farm',
      'cook',
      'read',
      'art',
      'ride',
      'flower',
      'star',
      'stroll',
      'commons',
      'festival',
    ]),
  ].filter((k) => availableTask(k));
  desk(
    '约' + p.name + '出门',
    palIntro(i, availableTask(fav) ? line : '今天去哪里好呢？我带了相机，想和你多留几张合照。') +
      `<div class="entries inviteGrid">${keys.map((k) => tile('join:' + i + ',' + k, taskInfo[k][2], taskInfo[k][0], fav === k ? '最喜欢 · 好感 +3' : '一起完成 · 好感 +2', fav === k ? 'peach' : '')).join('')}</div>
 <div class="lifeRow">${lifeBack('friends', '换个朋友')}${l.visitDay !== today().day ? lbtn('teaVisit:' + i, '请到家里坐坐', 'sunny') : ''}</div><p class="note">结伴 ${l.outings[i]} 次 · 来访 ${l.visits[i]} 次。每天可招待一位来客。</p>`,
    'heart'
  );
  teach(
    'invite',
    '约好去哪儿 · 2/2',
    availableTask(fav)
      ? '点一项活动就能结伴。一起完成「最喜欢」的活动，好感加 3 点。'
      : '选一项今天能一起做的事，点一下就能结伴。',
    '.inviteGrid .entry'
  );
}
function availableTask(k) {
  if (k === 'festival') return today().feast && state.life.festivals[today().season] !== today().day;
  if (k === 'stroll') return canStroll();
  return true;
}
function joinPal(arg) {
  const [id, task] = arg.split(','),
    i = Number(id);
  if (
    !people[i] ||
    !relation(people[i]).friend ||
    !freeHours() ||
    !outingTypes.includes(task) ||
    !availableTask(task) ||
    companion() ||
    getVisitor() >= 0
  )
    return;
  learn(state.life.guide, 'invite');
  state.life.inviteDay = today().day;
  state.life.buddy = { i, task, day: today().day, done: false };
  play.syncResidents(state.minutes, true);
  save();
  party();
}
function partWays() {
  const b = companion();
  if (!b) return;
  const p = people[b.i];
  state.life.buddy = null;
  play.syncResidents(state.minutes, true);
  save();
  closeDialog();
  toast(p.name + ' 挥挥手，继续今天的安排啦。');
}
function party() {
  const b = companion();
  if (!b) return friendGrid();
  const { task, i, done } = b,
    p = people[i],
    fav = socialLines[i][0] === task;
  desk(
    '今天的约定',
    palIntro(i, done ? friendNotes[i] : fav ? socialLines[i][1] : '好呀，今天就听你的。我们一起出发！') +
      `<h3>${done ? '已完成 · ' : ''}${taskInfo[task][0]}</h3><p>${taskInfo[task][1]}。${done ? '这件事已写进好友回忆。' : '完成后好感 +' + (fav ? 3 : 2) + '，还能获得 3 叶币。'}</p>
 <div class="lifeRow">${!done ? lbtn('lead', icon('steps', 17) + ' 去完成约定') : lbtn('cards', '读明信片') + lbtn('snap', '再拍一张合影', 'sub')}${lbtn('chatBuddy', '聊聊天', 'sub')}${lbtn('part', '结束同行', 'sub')}</div><p class="note">好感 ${relation(p).score} · ${p.name}会陪你到晚上 9 点。点左侧头像可以回到这里。</p>`,
    'heart'
  );
}
function leadBuddy() {
  const b = companion();
  if (!b) return;
  const k = b.task;
  if (k === 'photo') return startCamera();
  if (k === 'fish') return fishingMenu();
  if (k === 'commons') return townBuild();
  if (k === 'stroll') return momentBook();
  if (k === 'festival') return festivalMenu();
  if (k === 'farm' && atFarm()) return farmDesk();
  if (k === 'cook' && mode === 'bakery') return kitchen();
  const to = { farm: 1, cook: 4, read: 6, flower: 7, art: 8, ride: 9, star: 5 }[k];
  if (mode === 'venue' && home.index === to - 6) {
    closeDialog();
    toast(taskInfo[k][1]);
    return;
  }
  gameAction('walkTo', String(to));
}
function sharedMoment(task) {
  const b = companion();
  if (!b || b.done || b.task !== task) return '';
  const p = people[b.i],
    n = socialLines[b.i][0] === task ? 3 : 2;
  b.done = true;
  state.life.outings[b.i]++;
  gainPal(b.i, n);
  state.life.leaves += 3;
  const line = '和' + p.name + '完成了「' + taskInfo[task][0] + '」 · 好感 +' + n;
  noteLife(line + (state.life.outings[b.i] === 1 ? '，收到了一张明信片。' : ''));
  save();
  toast(line + ' · 叶币 +3', 3900);
  return line;
}
function enterLifeRoom() {
  if (mode !== 'room' || companion() || !freeHours() || state.life.visitDay === today().day) return;
  const friends = people.map((p, i) => (relation(p).friend ? i : -1)).filter((i) => i >= 0);
  if (!friends.length) return;
  const i = friends[(today().day - 1) % friends.length];
  knockAtHome(i);
}
function knockAtHome(i) {
  desk(
    '叩叩，有客人来啦',
    palIntro(i, '路过你家，想进来坐坐。现在方便吗？') +
      `<div class="lifeRow">${lbtn('welcome:' + i, '快进来吧')}${lbtn('decline', '改天再来', 'sub')}</div>`,
    'house'
  );
}
function teaVisit(v) {
  const i = +v;
  if (
    !relation(people[i]).friend ||
    !freeHours() ||
    state.life.visitDay === today().day ||
    companion() ||
    getVisitor() >= 0
  )
    return;
  if (mode === 'room') return welcomeGuest(i, true);
  goSpot(door.x, door.z + 1.05, 'openDoor:' + i, '家门口');
}
function welcomeGuest(i, invited = false) {
  i = +i;
  if (
    mode !== 'room' ||
    !relation(people[i]).friend ||
    !freeHours() ||
    companion() ||
    getVisitor() >= 0 ||
    state.life.visitDay === today().day
  )
    return;
  if (invited) learn(state.life.guide, 'invite');
  visitor = { life: state.life, i, answered: false, served: false };
  state.life.visitDay = today().day;
  state.life.visits[i]++;
  noteLife(people[i].name + '来家里做客了。');
  save();
  play.syncResidents(state.minutes, true);
  hostGuest();
}
function hostGuest() {
  const i = getVisitor();
  if (i < 0) return;
  const [, , line, a, ra, b, rb] = socialLines[i];
  const theme = furniture[0][state.decor[0] + 1];
  const text = visitor.answered ? visitor.text : '坐在' + theme + '上真舒服。' + line;
  const dishes = state.life.food
    .map((n, j) => (n ? lbtn('serve:' + j, dishNames[j], 'sunny') : ''))
    .join('');
  desk(
    '客厅小聚',
    palIntro(i, text) +
      (!visitor.answered
        ? `<div class="lifeRow">${lbtn('hostReply:0', a)}${lbtn('hostReply:1', b, 'sub')}</div>`
        : '') +
      (!visitor.served && dishes
        ? '<h3>拿出自己做的点心</h3><div class="lifeRow">' + dishes + '</div>'
        : '') +
      `<div class="lifeRow">${momentMailButton(i)}${lbtn('snap', '合影留念', 'sub')}${lbtn('byeGuest', '送朋友出门', 'sub')}</div><p class="note">关掉这张卡片就能一起坐坐。离开小屋或晚上 9 点，朋友会回家。</p>`,
    'house'
  );
}
function replyGuest(n) {
  const i = getVisitor();
  if (i < 0 || visitor.answered) return;
  visitor.answered = true;
  visitor.text = socialLines[i][+n ? 6 : 4];
  gainPal(i, 2);
  state.life.leaves += 2;
  noteLife(people[i].name + '在我家说「' + visitor.text + '」');
  visitor.text += '　好感 +2 · 叶币 +2';
  save();
  hostGuest();
}
function serveFriend(v) {
  const i = getVisitor(),
    j = +v,
    l = state.life;
  if (i < 0 || visitor.served || !l.food[j]) return;
  visitor.served = true;
  l.food[j]--;
  gainPal(i, 2);
  noteLife('和' + people[i].name + '分享了' + dishNames[j] + '。');
  save();
  hostGuest();
  $('.journalDesk header').insertAdjacentHTML('afterend', '<p>点心一下就吃完了！好感 +2</p>');
}
Object.assign(lifeActions, {
  friends: friendGrid,
  find: (i) => gameAction('meet', i),
  invite,
  join: joinPal,
  party,
  lead: leadBuddy,
  part: partWays,
  chatBuddy: () => {
    const b = companion();
    if (!b) return;
    closeDialog();
    if (mode === 'town') play.interact(play.residents[b.i]);
    else talk({ info: people[b.i] });
  },
  teaVisit,
  openDoor: (i) => {
    if (!freeHours()) return toast('太晚了，明天再约吧。');
    enterRoom();
    welcomeGuest(i, true);
  },
  welcome: welcomeGuest,
  decline: () => {
    state.life.visitDay = today().day;
    closeDialog();
    save();
  },
  host: hostGuest,
  hostReply: replyGuest,
  serve: serveFriend,
  byeGuest: () => {
    endVisit();
    closeDialog();
    toast('下次再来呀！');
  },
});

// 每日来信使用当日日期与好友名单挑选。约会插图和卡片由游戏自身的头像与地点模型绘制。
const friendNotes = [
  '原计划只有四十分钟。我特意把回家的路线多画了一道弯。和你同行的时候，绕路也很好。',
  '观察记录第七条，两个人看见同一片云，会说出两种完全不同的形状。明天还要再试一次。',
  '下次集市，最好的摊位给你留着。至于搬桌子这件事，交给我。',
  '我想了一路，终于找到一个你反驳不了的论点。今天一起出门，是个好主意。对吧？',
  '信封里夹了一片叶子。很久以后，你只要看一眼叶脉，就能想起今天走过的路。',
  '有一朵小花悄悄跟了我们一路。回家才发现，它藏在袖口，已经睡着了。',
  '排练时我给你留了个位置。你跟着哼也好，坐着听也好，大家都很想见你。',
  '画到最后一页，才发现把我们俩画得太大啦！只好把地图折起来，塞进你的口袋里。',
  '今天的车票已按日期收好，你那张也在。下一班出发前，我在老地方等你。',
  '回家的时候风有点凉。我往你口袋里塞了个小面包，摸到的时候应该还是热的。',
  '今日清单还剩一项，向我的好搭档道谢。好了，写完这张卡就可以打勾了。',
  '我留了两只花边杯子。下次你来，先挑一只，另一只就归我啦。',
  '你背包的扣子，我拧紧了。下次走远点也行。',
  '今天的颜色我调出来了。两份湖蓝，一份奶白，还有一点点，只有你能看见的金色。',
  '我发现一条更快的近路。可跟你边走边聊，走那条长长的路也很带劲。',
  '今天的掌声分你一半！下次登台前，我们就用刚才那一下挥手当暗号吧。',
];
function dailyInvite() {
  const l = state.life,
    d = today();
  if (l.inviteDay === d.day || getVisitor() >= 0 || companion() || !freeHours()) return null;
  const ids = people.map((p, i) => (relation(p).friend ? i : -1)).filter((i) => i >= 0);
  if (!ids.length) return null;
  const i = ids[(d.day - 1) % ids.length],
    fav = socialLines[i][0];
  const task = availableTask(fav) ? fav : d.feast && availableTask('festival') ? 'festival' : 'photo';
  return {
    i,
    task,
    line:
      task === fav
        ? socialLines[i][1]
        : task === 'festival'
          ? '广场上挂起彩旗了，你愿意陪我去看看吗？'
          : '我带着相机呢，今天一起拍张照好不好？',
  };
}
function dayLetter() {
  const a = dailyInvite();
  if (!a) return '';
  return `<div class="invitation">${palIntro(a.i, a.line)}<div class="lifeRow">${lbtn('acceptDay', '赴约 · ' + taskInfo[a.task][0])}${lbtn('laterDay', '改天吧', 'sub')}</div></div>`;
}
function cards() {
  const l = state.life,
    ids = people.map((p, i) => i).filter((i) => l.outings[i] > 0);
  desk(
    '朋友寄来的明信片',
    `<p>和一位朋友完成第一次约定，就能收到一张明信片。已收到 ${ids.length} / 16 张。</p>
 <div class="lifeRow">${lifeBack('diary', '好友回忆')}${lbtn('friends', '去邀约')}</div>
 ${ids.map((i) => `<article class="keepsake g${people[i].group}"><div><b>致 ${escapeLife(state.actor.name)}</b><img src="${portrait(people[i])}" alt=""></div><p>${friendNotes[i]}</p><footer>${icon('heart', 17)} 同行 ${l.outings[i]} 次 <b>${people[i].name} · ${people[i].id}</b></footer></article>`).join('')}`,
    'heart'
  );
}
Object.assign(lifeActions, {
  cards,
  acceptDay: () => {
    const a = dailyInvite();
    if (a) joinPal(a.i + ',' + a.task);
    else friendGrid();
  },
  laterDay: () => {
    // 婉拒来信不代表已经学会发出邀约。
    state.life.inviteDay = today().day;
    save();
    friendGrid();
  },
});
