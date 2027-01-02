// 小镇日记。入口、地点动作、每日状态和相册均随当前存档切换。
const lifeActions = Object.create(null);
const today = () => townDate(state.minutes);
const companion = () => activeCompanion(state);
const escapeLife = (s) => String(s).replace(/[<>&"']/g, (c) => '&#' + c.charCodeAt(0) + ';');
const lifeSymbol = {
  fish: '<path d="M2 6l5 4q7-10 15 2-8 12-15 2l-5 4 1-6z"/><circle cx="16" cy="11" r="1"/>',
  camera:
    '<path d="M4 6h4l2-3h4l2 3h4q2 0 2 2v10q0 2-2 2H4q-2 0-2-2V8q0-2 2-2z"/><circle cx="12" cy="13" r="4"/>',
  moments:
    '<rect x="2" y="5" width="20" height="14" rx="3"/><path d="m3 7 9 6 9-6"/><path d="M12 16l-3-3q-1-3 3-2 4-1 3 2z" fill="#eb896e" stroke="#eb896e"/>',
  pet: '<path d="M6 15q6-9 12 0t-6 5q-11 4-6-5Z"/><g fill="currentColor"><circle cx="4" cy="9" r="1.4"/><circle cx="9" cy="5" r="1.4"/><circle cx="15" cy="5" r="1.4"/><circle cx="20" cy="9" r="1.4"/></g>',
  calendar: '<rect x="3" y="5" width="18" height="16" rx="3"/><path d="M8 2v5m8-5v5M3 10h18M8 15h3m3 0h2"/>',
  journal:
    '<rect x="5" y="3" width="15" height="18" rx="2"/><path d="M3 7h4m-4 5h4m-4 5h4M11 8h5m-5 4h3m1 9v-4"/>',
  rain: '<path d="M6 15a5 5 0 010-10 6 6 0 0111 2 4 4 0 010 8M9 15l-2 5m6-5-2 5m6-5-2 5"/>',
  cloud: '<path d="M6 18a5 5 0 010-10 6 6 0 0111 2 4 4 0 010 8Z"/>',
  snow: '<path d="M12 2v20M3 7l18 10M3 17 21 7M9 4l3 3 3-3M9 20l3-3 3 3"/>',
};
Object.assign(icons, lifeSymbol);
const weatherIcons = ['sun', 'cloud', 'rain', 'snow'];
const lbtn = (act, label, style = '') =>
  `<button type="button" class="lbtn ${style}" data-act="life:${act}">${label}</button>`;
const lifeBack = (act = 'journal', label = '小镇日记') => lbtn(act, icon('left', 15) + label, 'sub');
function noteLife(text) {
  const a = state.life.diary;
  a.push('第 ' + today().day + ' 天 · ' + text);
  if (a.length > 36) a.shift();
}
function leaves() {
  return `<b class="leafSum">${icon('sprout', 18)} ${state.life.leaves} 叶币</b>`;
}
function desk(title, body, symbol = 'journal', kind = '') {
  dialog(title, body, 'journalDesk ' + kind, symbol);
}
function tile(a, s, title, detail, tone = '') {
  return `<button class="entry ${tone}" data-act="life:${a}"><i>${icon(s, 26)}</i><span><b>${title}</b><small>${detail}</small></span></button>`;
}
function calendarLine() {
  const d = today();
  return `<div class="dateLine">${icon(weatherIcons[d.weather], 19)} ${seasons[d.season]}季第 ${d.date} 日 · ${weatherNames[d.weather]} ${lbtn('calendar', '看月历', 'sub')}</div>
 <div class="lifeRow">${lbtn('tomorrow', '明早 09:00')}${lbtn('nextFeast', '去下个节日', 'sub')}</div>`;
}
function jumpDays(feast) {
  const d = today(),
    day = feast ? (d.feast ? d.day + seasonDays : d.next) : d.day + 1;
  state.minutes = (day - 1) * 1440 + (feast ? 18 : 9) * 60;
  closeDialog();
  updateTime(0, true);
  save();
  if (feast) festivalMenu();
  else journal();
}
function listDiary() {
  desk(
    '我们的回忆',
    `<div class="lifeRow">${lifeBack()}${lbtn('cards', '明信片 · ' + state.life.outings.filter(Boolean).length + ' / 16', 'sunny')}</div>` +
      `<div class="diaryList">${
        state.life.diary
          .slice()
          .reverse()
          .map((t) => `<p>${escapeLife(t)}</p>`)
          .join('') || '<p>和朋友完成第一次约定，写下第一行回忆吧。</p>'
      }</div>`,
    'heart'
  );
}
function journal() {
  const d = today(),
    l = state.life,
    b = companion(),
    guest = getVisitor(),
    n = people.filter((p) => relation(p).friend).length;
  const mail = dailyInvite();
  const current = guest >= 0 ? people[guest] : b ? people[b.i] : null;
  const caption =
    guest >= 0
      ? '正在家里做客'
      : b
        ? b.done
          ? '约定已完成 · 继续同行'
          : taskInfo[b.task][0]
        : '和朋友去散步';
  const animal = l.pet ? escapeLife(l.pet.name) : d.day >= 3 ? '镇长来信了！' : '第 3 天领养';
  const msg = d.feast
    ? feastNames[d.season] + ' · 今天在喷泉广场见！'
    : d.wet
      ? '今天不用浇水，去桥上试试运气吧。'
      : d.day === 1
        ? '试着给新邻居送一份收成吧。'
        : '再过 ' + (d.next - d.day) + ' 天就是' + feastNames[d.season] + '啦。';
  const cover = `<div class="jcover s${d.season}"><div><strong>${icon(weatherIcons[d.weather], 22)} ${seasons[d.season]}季第 ${d.date} 日　${weatherNames[d.weather]}</strong><p>${msg}</p>${leaves()}</div><img class="coverPic" alt="" src="${landmarkPicture(d.feast ? 9 : 0)}"></div>`;
  const friends = `<button class="buddyStrip" data-act="life:${guest >= 0 ? 'host' : b ? 'party' : 'friends'}">
 <span class="miniFaces">${(current ? [current] : [people[5], people[0], people[7]]).map((p) => `<img class="g${p.group}" src="${portrait(p)}" alt="">`).join('')}</span>
 <span><b>${current ? current.name + ' · ' + current.id : mail ? people[mail.i].name + '约你出门' : '好友邀约'}</b><small>${current ? caption : mail ? taskInfo[mail.task][0] + ' · 今天有空吗？' : n + ' 位朋友 · 好感满 9 点就能结伴'}</small></span>
 <em>${current ? '聊一聊' : mail ? '读邀请' : '找朋友'} ${icon('right', 14)}</em></button>`;
  desk(
    '小镇日记',
    cover +
      friends +
      `<div class="entries">
 ${tile('fish', 'fish', '湖岸钓鱼', l.catches.filter(Boolean).length + ' / 8 种鱼', 'blue')}
 ${tile('farm', 'sprout', '屋后农场', state.plots.filter((p) => plotState(p).stage === 4).length + ' 块可收获')}
 ${tile('kitchen', 'bread', '烘焙工坊', l.chef.filter(Boolean).length + ' / 9 道食谱', 'orange')}
 ${tile('moments', 'moments', '小镇日常', momentCaption(), 'peach')}
 ${tile('pet', 'pet', '宠物小屋', animal, 'peach')}
 ${tile('calendar', 'calendar', '四季节日', d.feast ? '今天过节！' : feastNames[d.season], 'gold')}
 ${tile('album', 'camera', '相片簿', l.photos.length + ' / 10 张', 'blue')}
 ${tile('townBuild', 'build', '小镇共建', l.commons.filter(Boolean).length + ' / 6 处改造', 'gold')}
 ${tile('ties', 'heart', '友情手账', '偏好与信物', 'blue')}
 ${tile('diary', 'heart', '好友回忆', l.diary.length + ' 条记录', 'peach')}
 ${tile('pantry', 'bag', '储物篮', '收成与料理', 'orange')}
 </div><div class="lifeRow">${lbtn('snap', icon('camera', 18) + ' 拍张照　P')}${lbtn('home', '回家待客', 'sub')}${d.feast ? lbtn('festival', '参加节日', 'sunny') : ''}</div>`,
    'journal',
    'mainJournal'
  );
}
function goSpot(x, z, action, label) {
  closeDialog();
  if (mode !== 'town') leaveRoom();
  const goal = { kind: 'life', x, z, range: 1.65, action };
  play.travel(goal, goal);
  if (el('overlay').hidden)
    toast('去' + label + (action === 'fish' ? ' · 到岸后可抛竿' : ' · 到达后自动开始'));
}
function openActivity(action) {
  const [cmd, v] = action.split(':');
  lifeActions[cmd]?.(v);
}
let clockOwner = null,
  lifeHour = -1,
  barCode = '';
function syncLifeClock() {
  const l = state.life,
    d = today(),
    h = Math.floor(state.minutes / 60);
  if (clockOwner === l && lifeHour === h) return;
  const old = clockOwner === l ? lifeHour : h;
  clockOwner = l;
  lifeHour = h;
  let watered = 0;
  for (let k = Math.max(old + 1, h - 96); k <= h; k++)
    if (townDate(k * 60).wet) {
      watered = waterInRain(state.plots);
      break;
    }
  if (d.wet) watered += waterInRain(state.plots);
  if (watered) toast('下雨啦，雨水浇好了 ' + watered + ' 块田。');
  if (l.buddy && !companion()) {
    const p = people[l.buddy.i];
    noteLife('和' + p.name + '道了晚安。');
    l.buddy = null;
    toast(p.name + ' 回家啦，明天见！');
  }
  if (getVisitor() >= 0 && (d.hour >= 21 || d.hour < 6 || l.visitDay !== d.day)) endVisit();
  if (d.day >= 3 && !l.pet && old < 48 && h >= 48) toast('镇长来信了！点小镇日记，选一只小伙伴吧。', 4100);
  if (d.feast && old < h && d.hour === 6) toast(feastNames[d.season] + '开始啦，来喷泉广场玩吧！');
}
function activityNearby() {
  if (mode !== 'town') return null;
  const d = today();
  if (d.feast && distance(state, { x: 5, z: 4 }) < 6) return ['festival', feastNames[d.season], 'star'];
  if (fishingPlace() >= 0) return ['fish', '钓鱼 · F', 'fish'];
  if (atFarm()) return ['farm', '农场管理', 'sprout'];
  return null;
}
function refreshLifeBar() {
  const l = state.life,
    b = companion(),
    g = getVisitor(),
    d = today(),
    spot = activityNearby(),
    i = g >= 0 ? g : b?.i;
  const notice = !l.pet && d.day >= 3;
  const local = nearbyMoment();
  const key = [
    mode,
    local?.i,
    local?.step,
    local?.again,
    unreadMoments().length,
    d.day,
    d.weather,
    spot?.[0],
    i,
    b?.done,
    notice,
    g,
  ].join('/');
  if (barCode === key && l === el('lifeBar').life) return;
  barCode = key;
  el('lifeBar').life = l;
  const jump = (act, s, n, extra = '') =>
    `<button data-act="life:${act}" class="${extra}" title="${n}">${icon(s, 18)}${n}</button>`;
  el('lifeBar').innerHTML =
    `<div>${jump('journal', 'journal', '小镇日记', 'jtab')}${jump('snap', 'camera', '拍照', 'camtab')}</div>
 ${jump('calendar', weatherIcons[d.weather], seasons[d.season] + ' · ' + weatherNames[d.weather] + (d.feast ? '　' + feastNames[d.season] : ''), 'skyChip')}
 ${i != null ? `<button class="walkPal g${people[i].group}" data-act="life:${g >= 0 ? 'host' : 'party'}"><img src="${portrait(people[i])}" alt="">${people[i].name} · ${g >= 0 ? '来访' : b.done ? '已完成' : '同行'}</button>` : notice ? jump('pet', 'pet', '镇长来信', 'newPet') : ''}
 ${spot ? jump(spot[0], spot[2], spot[1], 'localAct') : ''}
 ${momentHint(local)}`;
}
function tickLife(t, dt) {
  miniTick(dt);
  refreshLifeBar();
  tickCompanions(t, dt);
  wallPhoto();
  tickClimate(t, dt);
  updateMomentArt(t);
  tickField(t, dt);
  tickNeighbors(t, dt);
  tickCommons(t, dt);
  refreshGuide();
}
function endLifeOverlay() {
  stopMini();
  stopCamera();
  endMomentView();
}
Object.assign(lifeActions, {
  journal,
  diary: listDiary,
  home: () => gameAction('walkTo', '0'),
  tomorrow: () => jumpDays(false),
  nextFeast: () => jumpDays(true),
});
