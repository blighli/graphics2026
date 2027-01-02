// 每季末只举办一天。春、夏、秋、冬分别用配对、顺序记忆、凑数和拼搭。
const feastInfo = [
  '翻找花田里三对相同的花。',
  '记住三轮烟花绽放的顺序。',
  '挑选总重量恰好符合订单的收成。',
  '按雪人图纸，依次搭好三层雪球。',
];
function lifeCalendar() {
  const d = today();
  const now = (d.day - 1) * 1440;
  const forecast = [6, 12, 18]
    .map((h) => {
      const r = townDate(now + 60 * h);
      return `<span>${h}:00 ${icon(weatherIcons[r.weather], 18)} ${weatherNames[r.weather]}</span>`;
    })
    .join('');
  desk(
    '四季日历',
    `<div class="jcover s${d.season}"><div><strong>第 ${d.day} 天 · ${seasons[d.season]}季第 ${d.date} 日</strong><p>每季 4 天，最后一天在喷泉广场过节。</p></div><img class="coverPic" src="${landmarkPicture(2)}" alt=""></div><div class="forecast">${forecast}</div>
 ${feastNames.map((name, i) => `<div class="seasonLine s${i}"><span>${name}<small>${state.life.festivals[i] ? '已留纪念章' : '尚未参加'}</small></span><div>${[1, 2, 3, 4].map((n) => `<i class="${d.season === i && n === d.date ? 'thisDate' : ''}">${n === 4 ? '节' : n}</i>`).join('')}</div></div>`).join('')}
 <div class="lifeRow">${lifeBack()}${lbtn('tomorrow', '明天早晨', 'sub')}${d.feast ? lbtn('festival', '参加今天的节日', 'sunny') : lbtn('nextFeast', '快进到节日', 'sunny')}</div>
 <p class="note">快进会结束当天的同行和来访。今天过完节后，可按 T 前往下一季的节日。</p>`,
    'calendar'
  );
}
function festivalMenu() {
  const d = today(),
    i = d.season;
  if (!d.feast) return lifeCalendar();
  const done = state.life.festivals[i] === d.day;
  desk(
    feastNames[i],
    `<div class="jcover s${i}"><div><strong>喷泉广场 · ${seasons[i]}季限定</strong><p>${feastInfo[i]}</p></div><img class="coverPic" src="${landmarkPicture(2)}"></div>
 <p>${done ? '今天已领过纪念章啦，欢迎再玩一局。' : '完成挑战获得本季纪念章和 6 叶币。可以邀请朋友来一起过节。'}</p>
 <div class="lifeRow">${lifeBack('calendar', '日历')}${lbtn('friends', '找朋友', 'sub')}${lbtn('feastTrip', '去广场参加', 'sunny')}</div>`,
    'star'
  );
}
function feastGame() {
  const d = today(),
    s = d.season;
  if (!d.feast || mode !== 'town' || distance(state, { x: 4.93, z: 5.1 }) > 5) return festivalMenu();
  const labels = [
    ['樱花', '雏菊', '鸢尾'],
    ['橘红', '金黄', '湖蓝', '藤紫'],
    ['南瓜', '草莓', '玉米', '番茄', '胡萝卜'],
    ['小雪球', '中雪球', '大雪球'],
  ][s];
  const round = nativeFestival(0,s);
  const { weights, target } = round;
  const n = s === 0 ? 6 : labels.length;
  const text = [
    '翻开两块花牌',
    '请看烟花绽放的顺序',
    '订单需要 ' + target + ' 斤 · 已选 0 斤',
    '大雪球打底，再放中号和小号',
  ][s];
  const btns = Array.from(
    { length: n },
    (_, j) =>
      `<button data-act="life:feastPick:${j}" class="feastPiece color${j}">${s === 0 ? '<b>?</b>' : s === 2 ? cropIcon([4, 1, 5, 3, 0][j]) + '<span>' + weights[j] + ' 斤</span>' : s === 3 ? '<i style="--size:' + (26 + j * 12) + 'px"></i>' + labels[j] : icon('star', 31) + labels[j]}</button>`
  ).join('');
  desk(
    feastNames[s],
    `<div class="feastArea s${s}"><div class="feastDisplay" id="feastStatus">${text}</div><div id="feastPieces" class="seasonGame game${s}">${btns}</div><p class="playMsg" id="feastHint">${feastInfo[s]}</p></div>
 <div class="lifeRow">${lifeBack('festival', '返回')}${lbtn('feastGame', '重新挑战', 'sub')}</div>`,
    'star',
    'actionDesk'
  );
  mini = {
    game: 'feast',
    time: 0,
    s,
    ...round,
    labels,
    buttons: [...document.querySelectorAll('.feastPiece')],
  };
  if (s === 1) showBurst(mini);
}
function showBurst(m) {
  m.time = 0;
  m.shown = -1;
  el('feastStatus').textContent = '第 ' + (m.done + 1) + ' 轮 · 看好烟花的顺序';
}
function feastTick(m) {
  if (m.s !== 1 || !m.lock) return;
  const k = Math.floor((m.time - 0.5) / 0.83),
    active = m.time - 0.5 - k * 0.83 < 0.62;
  if (m.shown !== k && k >= 0) {
    m.shown = k;
    if (k < m.seq.length) chime(520 + m.seq[k] * 120);
  }
  m.buttons.forEach((b, j) => b.classList.toggle('burst', active && m.seq[k] === j));
  if (k >= m.seq.length) {
    nativeFestival(1,0);
    m.lock = false;
    el('feastStatus').textContent = '轮到你了 · 按顺序点亮 ' + m.seq.length + ' 朵烟花';
  }
}
function feastPick(j) {
  j = +j;
  const m = mini;
  if (m?.game !== 'feast' || m.lock) return;
  const result = nativeFestival(2, j);
  if (result.ignored) return;
  Object.assign(m, result);
  if (m.won) return winFestival();
  const status = el('feastStatus');
  if (m.s === 0) {
    m.buttons.forEach((button, i) => {
      const bit = 1 << i, k = m.ids[i], visible = !!((m.turned | m.matched) & bit);
      button.disabled = !!(m.matched & bit);
      button.classList.toggle('reveal', visible);
      button.innerHTML = visible
        ? blossom.replace('#fffcde', ['#f99fbd','#fffdf5','#ac94d2'][k]) + m.labels[k]
        : '<b>?</b>';
    });
    if (m.miss) status.textContent = '不一样，再挑一张试试。';
    else if (!m.turned) status.textContent = '配对成功 · ' + m.done + ' / 3';
  } else if (m.s === 1) {
    if (m.replay) el('feastHint').textContent = '我们再试一次！';
    if (m.lock) return showBurst(m);
    status.textContent = '点亮 ' + m.at + ' / ' + m.seq.length;
  } else if (m.s === 2) {
    m.buttons[j].classList.toggle('picked', !!(m.selected & (1 << j)));
    status.textContent = '需要 ' + m.target + ' 斤 · 已选 ' + m.sum + ' 斤' +
      (m.sum > m.target ? '，去掉一点吧' : '');
  } else if (m.wrong) {
    status.textContent = '雪堆歪了，试试大一点的雪球。';
  } else {
    m.buttons[j].disabled = true;
    status.textContent = ['底座稳稳的！', '再放一颗小雪球'][m.done - 1];
  }
}
function winFestival() {
  const d = today(),
    s = d.season,
    l = state.life,
    first = l.festivals[s] !== d.day;
  if (first) {
    l.leaves += 6;
    l.festivals[s] = d.day;
    noteLife('在喷泉广场参加了' + feastNames[s] + '。');
    sharedMoment('festival');
    save();
  }
  desk(
    '庆典圆满！',
    `<div class="feastArea s${s}"><div class="seal">${icon('star', 36)}${seasons[s]}</div><h3>${feastNames[s]}</h3><p>${first ? '收下这枚纪念章和 6 叶币。' : '今天的纪念章已经收到了。'}</p></div>
 <div class="lifeRow">${lbtn('snap', '留张纪念照')}${lbtn('calendar', '看看日历', 'sub')}</div>`,
    'star'
  );
}
Object.assign(lifeActions, {
  calendar: lifeCalendar,
  festival: festivalMenu,
  feastTrip: () => goSpot(4.93, 5.1, 'feastGame', '喷泉广场'),
  feastGame,
  feastPick,
});
