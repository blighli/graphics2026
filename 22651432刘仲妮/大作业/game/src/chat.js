// 小镇聊天。首轮记录选择，重逢时再回看同一件小事。对白为本地手写文本。
const blossom = `<svg aria-hidden="true" viewBox="0 0 32 32" width="26" height="26">
  <g fill="#fffcde" stroke="#efc469" stroke-width="1.25">${Array.from({ length: 6 }, (_, i) => '<ellipse cx="16" cy="9" rx="5.3" ry="7" transform="rotate(' + 60 * i + ' 16 16)"/>').join('')}</g>
  <circle cx="16" cy="16" r="5.5" fill="#fcb53b"/></svg>`;
function answer(action, label, img = '') {
  return `<button class="answer" data-act="${action}">${img || blossom}<span>${label}</span></button>`;
}
function say(p, text, buttons, award = '') {
  endLifeOverlay();
  play.stop();
  const actor =
    mode !== 'town' && (getVisitor() === people.indexOf(p) || companion()?.i === people.indexOf(p))
      ? home.palModel || home.host
      : mode === 'guest'
        ? home.host
        : mode === 'bakery'
          ? home.baker
          : play.residents.find((n) => n.info === p)?.actor;
  actor?.react(time);
  play.hover(0, 0, false);
  const over = el('overlay');
  over.hidden = false;
  over.innerHTML = `<section class="conversation g${p.group}" role="dialog" aria-label="和${p.name}聊天">
  <div class="letter">
   <div class="namepin"><img width="78" height="78" alt="${p.name}头像" src="${portrait(p)}"><div>${p.name} <b>${p.id}</b></div>${blossom}</div>
   <button class="bye" aria-label="结束对话" data-act="close">${icon('close', 19)}</button>
   <p id="speech"></p>
   <div class="sprig">${icon('sprout', 36)}${blossom}</div>
   ${award ? '<span class="friendship">' + icon('heart', 15) + award + '</span>' : ''}
  </div>
  <div class="answers">${buttons}</div>
 </section>`;
  if (guiding(state.life.guide, 'invite') && freeHours() && !companion() && getVisitor() < 0)
    over.querySelector('[data-act^="life:invite:"]')?.classList.add('guideGlow');
  // 始终把昵称写入纯文本节点，单字入场效果不改变整句的排版。
  const line = el('speech');
  const delay = p.id.startsWith('E') ? 22 : 32;
  let n = 0;
  function print(phrase, s, isName) {
    for (const char of s) {
      const glyph = document.createElement('span');
      glyph.textContent = char;
      glyph.style.animationDelay = Math.min(1.56, (n++ * delay) / 1000) + 's';
      if (isName) glyph.className = 'nicknameInk';
      phrase.appendChild(glyph);
    }
  }
  // 优先在停顿处换行。窄屏上过长的句子依然可以折行。
  for (const sentence of text.match(/[^。！？…]*[。！？…]+[”」]?|[^。！？…]+$/gu) || [text]) {
    const phrase = document.createElement('i');
    phrase.className = 'phrase';
    const parts = sentence.split('{你}');
    parts.forEach((part, i) => {
      if (i) print(phrase, state.actor.name, true);
      print(phrase, part, false);
    });
    line.appendChild(phrase);
  }
  line.addEventListener('click', () => line.classList.add('shown'));
  if (mode === 'town') play.resize();
}
function currentStory(id) {
  const b = state.bonds[id],
    s = stories[id];
  if (!b || !b.visits) return s.first;
  // 先完成初见和回访两段故事，之后再根据当地时间切换话题。
  if (b.visits >= 2 && daylight.night > 0.72) return s.night;
  const memory = b.first ?? b.last ?? 0;
  return { line: s.later.line[memory], choices: s.later.choices };
}
function talk(e) {
  const p = e.info,
    id = p.id,
    story = currentStory(id);
  const options = story.choices
    .map(([a], i) => answer('reply:' + id + ':' + i, a, i ? icon('sprout', 24) : blossom))
    .join('');
  say(
    p,
    welcomeLine(p, story.line),
    options + (state.bonds[id] ? giftButton(id) : '') + inviteButton(p) + momentChatButton(p)
  );
}
function giftButton(id) {
  if (state.bonds[id]?.giftDay === today().day) return '';
  if (![...state.items, ...state.life.stock, ...state.life.food, ...state.life.fish].some((n) => n > 0))
    return '';
  return answer('gifts:' + id, '送你点东西', icon('heart', 21));
}
function bondAward(p, before, points) {
  const now = relation(p);
  if (!before.friend && now.friend) return '成为朋友啦 · 可以邀约和串门了';
  if (!points) return '今天聊过啦 · ' + bondName(now.score);
  return '好感 +' + points + ' · ' + bondName(now.score) + ' ' + now.score;
}
function reply(id, i) {
  const p = person[id],
    story = currentStory(id),
    before = relation(p);
  const b = (state.bonds[id] ??= { gifts: 0, visits: 0, first: i });
  if (!b.visits) b.first = i;
  const fresh = b.chatDay !== today().day;
  if (fresh) b.visits++;
  b.chatDay = today().day;
  b.last = i;
  learn(state.life.guide, 'chat');
  save();
  chime(659, 784);
  say(
    p,
    story.choices[i][1],
    giftButton(id) + inviteButton(p) + answer('close', '回头见！', icon('sprout', 24)),
    bondAward(p, before, fresh ? 1 : 0)
  );
}
function gifts(id) {
  if (!state.bonds[id] || state.bonds[id].giftDay === today().day) return;
  return giftDesk(id);
}
function give(id, i) {
  if (!state.bonds[id] || !state.items[i] || state.bonds[id].giftDay === today().day) return;
  const before = relation(person[id]);
  state.items[i]--;
  const extra = markGift(id, 0, i);
  save();
  chime(523, 659, 784, 1047);
  say(
    person[id],
    (extra ? kindWords(id) : stories[id].gifts[i]) ||
      '刚摘的' + crops[i].name + '，还带着田里的香气呢。谢谢你！',
    inviteButton(person[id]) + answer('close', '下次再聊～'),
    bondAward(person[id], before, giftPoints + extra)
  );
  passParcel(id);
}
if (document.fonts)
  document.fonts
    .load('22px "ZCOOL KuaiLe"', '小镇')
    .then(() => {
      if (document.querySelector('.conversation') && mode === 'town') play.resize();
    })
    .catch(() => {});
