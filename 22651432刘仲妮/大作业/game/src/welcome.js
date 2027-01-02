// 过场用真实的游戏场景预先录制。是否首次搬入由创建存档的流程决定，读档、出门和换装均不触发。
// AVFoundation decodes the included film and supplies the audio clock.
const film = {
  context: el('welcomeMovie').getContext('2d'),
  duration:36,currentTime:0,muted:true,paused:true,readyState:0,error:null,
  start(){
    this.readyState=0;this.currentTime=0;this.error=null;this.paused=true;
    this.image=this.context.createImageData(1280,720);
    this.context.clearRect(0,0,1280,720);
    nativeMovie(0,this.muted);
  },
  play(){nativeMovie(1,this.muted); this.paused=false; filmControls();},
  pause(){nativeMovie(2,this.muted);this.paused=true;this.onpause();},
  tick(){
    if(this.paused)return;
    const time=nativeScene(8,0,this.image.data);
    if(time===-2){this.onended();return;}
    if(time<0){this.pause();this.error=Error("解码失败");this.onerror();return;}
    if(!time||time===this.currentTime)return;
    this.context.putImageData(this.image,0,0);
    if(!this.readyState){this.readyState=4;this.onplaying();}
    this.currentTime=time;this.ontimeupdate();
  }
};
let filmSession = null;

// 给竖屏和屏幕阅读器一份跟随短片进度的文字，横屏保留原取景。
const filmHints = [
  [0, '一封春日来信', '寄给即将搬来的你'],
  [3.85, '亲爱的新邻居', '欢迎来到河湾边的十六小镇。'],
  [8.55, '一封合写的信', '听说你要搬来，我们十六个都想在信里添一句。'],
  [12.9, '知远的地图', '知远画了张地图，连路灯都一盏盏标好了。'],
  [17.45, '小满的雏菊', '小满说，跟着她种的雏菊走，一样能找到家。'],
  [21.83, '安安的面包', '安安给你烤了面包，怕你一路上饿着。'],
  [26.52, '为你留的灯', '要是来得晚，就认那座亮着灯的绿屋顶小屋。'],
  [31.32, '欢迎回家。', '—— 你的十六位邻居'],
];
function filmCaption() {
  const box = el('filmText');
  let cue = filmHints[0];
  for (const row of filmHints) {
    if (row[0] > film.currentTime) break;
    cue = row;
  }
  if (box.cue === cue) return;
  box.cue = cue;
  box.innerHTML = '<strong>' + cue[1] + '</strong>' + cue[2];
}

function filmControls() {
  if (!filmSession) return;
  const paused = film.paused;
  const playButton = el('filmPlay'),
    sound = el('filmSound');
  playButton.innerHTML = paused
    ? icon('play', 21)
    : '<svg aria-hidden="true" width="20" height="20" viewBox="0 0 20 20" fill="currentColor"><rect x="4" y="3" width="4" height="14" rx="2"/><rect x="12" y="3" width="4" height="14" rx="2"/></svg>';
  playButton.title = (paused ? '继续' : '暂停') + ' · 空格';
  playButton.setAttribute('aria-label', paused ? '继续' : '暂停');
  sound.innerHTML = icon(film.muted ? 'mute' : 'sound', 20) + (film.muted ? '打开声音' : '静音');
  sound.title = '只调整本次短片声音';
}

function filmError() {
  if (!filmSession) return;
  el('filmNotice').textContent = '短片暂时无法播放，点右下角继续。';
  el('filmLeave').innerHTML = '继续' + icon('arrow', 18);
  el('filmPlay').disabled = el('filmSound').disabled = true;
}

function playFilm(){if(filmSession) film.play();}

function showFilm(first) {
  if (filmSession) return;
  if (!el('overlay').hidden) closeDialog();
  if (mode === 'town') play.stop();
  filmSession = { first };
  for (const id of ['titleScreen', 'system', 'creator', 'hud', 'world']) el(id).inert = true;
  document.body.classList.add('inCinema');
  el('arrivalFilm').hidden = false;
  el('filmNotice').textContent = '正在放映 · 一封春日来信';
  el('filmProgress').value = 0;
  if (!el('filmHeading').firstChild) el('filmHeading').innerHTML = titleLogo();
  el('filmPlay').disabled = el('filmSound').disabled = false;
  el('filmLeave').innerHTML = (first ? '跳过' : '返回') + '<kbd>Esc</kbd>' + icon('right', 16);
  film.muted = !settings.sound;
  film.start();
  filmCaption();
  filmControls();
  playFilm();
}

function finishFilm(skipped) {
  if (!filmSession) return;
  const { first } = filmSession;
  filmSession = null;
  film.pause();nativeMovie(4,true);film.image=null;
  el('arrivalFilm').hidden = true;
  document.body.classList.remove('inCinema');
  for (const id of ['titleScreen', 'system', 'creator', 'hud', 'world']) el(id).inert = false;
  prev = performance.now();
  if (!first) return;
  if (!skipped && !matchMedia('(prefers-reduced-motion: reduce)').matches) play.welcomeView();
  refreshGuide();
  toast(
    saves.persistent ? '欢迎搬来，' + state.actor.name + '！' : '本次无法存档，退出后进度会丢失。',
    saves.persistent ? 2100 : 4800
  );
  chime(440, 554, 659, 880);
}

function filmKey(e) {
  if (e.altKey || e.ctrlKey || e.metaKey) return;
  if (e.code === 'Escape' || e.code === 'Space') {
    e.preventDefault();
    if (e.repeat) return;
    if (e.code === 'Escape') finishFilm(true);
    else el('filmPlay').click();
  }
}
el('filmPlay').onclick = () => (film.paused ? playFilm() : film.pause());
el('filmSound').onclick = () => {
  film.muted = !film.muted;nativeMovie(3,film.muted);
  filmControls();
};
el('filmLeave').onclick = () => finishFilm(true);
film.onplaying = () => {
  el('filmNotice').textContent = '';
  filmControls();
};
film.onpause = filmControls;
film.onended = () => finishFilm(false);
film.onerror = filmError;
film.ontimeupdate = () => {
  if (!filmSession) return;
  if (Number.isFinite(film.duration)) el('filmProgress').max = film.duration;
  el('filmProgress').value = film.currentTime;
  filmCaption();
};
document.addEventListener('visibilitychange', () => {
  if (filmSession && document.hidden) film.pause();
});

// 在对应的场景里显示当前操作。卡片只是提示，完成条件来自移动、回答和农活本身。
const guideBox = el('firstSteps'),
  guidePin = el('guidePin');
let walkingGuide,
  walked = 0;
function guideWalk(moved) {
  const g = state.life.guide;
  if (!g || g.done.includes('walk')) return;
  if (walkingGuide !== g) {
    walkingGuide = g;
    walked = 0;
  }
  walked += moved;
  if (walked >= 1.15 && learn(g, 'walk')) save();
}

function guideNeighbor() {
  let best,
    d = Infinity;
  for (const e of play.residents) {
    if (e.visit.inside || e.visit.key === 'pal' || !e.actor.root.visible) continue;
    const r = distance(state, e);
    if (r < d) {
      d = r;
      best = e;
    }
  }
  return best;
}

// 在场景内投影出小花。点花和点居民或地块走同一条路线。
function pointGuide(target) {
  guidePin.target = target;
  guidePin.plotIndex = target?.kind === 'farm' ? target.i : -1;
  if (!target) {
    guidePin.hidden = true;
    return;
  }
  if (!guidePin.firstChild) guidePin.innerHTML = blossom;
  const p = project(target.x, target.kind === 'npc' ? target.h + 0.14 : 0.58, target.z);
  guidePin.hidden =
    !target.tag.hidden || p.x < 22 || p.x > innerWidth - 22 || p.y < 50 || p.y > innerHeight - 50;
  if (!guidePin.hidden)
    guidePin.style.transform =
      'translate(' + Math.round(p.x) + 'px,' + Math.round(p.y) + 'px) translate(-50%,-100%)';
}

function gardenProgress(g) {
  // 兼容雨天、自动洒水、批量农活及在已有农田上重开教学。
  let changed = learn(g, 'farm');
  if (!g.done.includes('plant') && state.plots.every(Boolean)) {
    const thirsty = state.plots.findIndex((p) => p && !p.water);
    changed = learn(g, 'plant', Math.max(thirsty, 0)) || changed;
  }
  if (g.done.includes('plant') && !g.done.includes('water') && state.plots[g.plot]?.water)
    changed = learn(g, 'water', g.plot) || changed;
  if (changed) save();
}
function guidedPlot(step, g) {
  if (step === 'plant') {
    if (field.aim >= 0 && !state.plots[field.aim]) return field.aim;
    let nearest = -1,
      dist = Infinity;
    gardens.forEach((q, i) => {
      const d =
        distance(q, state) +
        (play.residents.some((e) => e.actor.root.visible && distance(e, q) < 2.4) ? 3 : 0);
      if (!state.plots[i] && d < dist) {
        dist = d;
        nearest = i;
      }
    });
    return nearest;
  }
  const preferred = state.plots[g.plot];
  if (step === 'water')
    return preferred && !preferred.water ? g.plot : state.plots.findIndex((p) => p && !p.water);
  // 优先指向已成熟的作物，不要求非得采收第一株。
  const ripe = state.plots.findIndex((p) => plotState(p).stage === 4);
  return ripe >= 0 ? ripe : preferred?.water ? g.plot : state.plots.findIndex((p) => p?.water);
}

function gardenTip(step, g) {
  let i = guidedPlot(step, g);
  // 重开时存在不同阶段的作物，或目标刚被另一种农活收走时，提供能实际操作的下一步。
  if (i < 0 && step === 'pick') {
    i = guidedPlot('water', g);
    if (i >= 0) step = 'water';
  }
  if (i < 0) {
    step = 'plant';
    i = guidedPlot(step, g);
  }
  const target = play.plots[i];
  if (step === 'plant') {
    if (field.tray)
      return {
        title: '挑一包种子',
        text: field.aim >= 0 ? '点一种种子，种进刚才选的田里。' : '推荐胡萝卜。选好后，点小花标出的空地。',
        target,
        glow: 'seeds',
      };
    if (field.tool === 2)
      return {
        title: '种下' + crops[field.seed].name,
        text: '点小花下的空地。小人会走过去，亲手把种子埋好。',
        target,
      };
    return {
      title: '第一颗种子',
      text: '按 2 打开种子袋，选一种种子，再点一块空地。',
      target,
      act: '2',
      glow: '2',
      label: '选种子',
    };
  }
  const crop = crops[state.plots[i].crop].name;
  if (step === 'water')
    return field.tool === 3
      ? { title: '浇一点水', text: '点小花标出的田，给' + crop + '浇水。', target }
      : {
          title: '给' + crop + '浇水',
          text: '按 3 拿起水壶，点刚种下的那块田。',
          target,
          act: '3',
          label: '拿水壶',
          glow: '3',
        };
  const left = plotState(state.plots[i]).left;
  if (left)
    return {
      title: crop + '还要 ' + left + ' 秒',
      text: '等它长大吧。成熟后按 4 拿篮子，再点作物。',
      target,
    };
  return field.tool === 4
    ? { title: crop + '成熟啦', text: '点小花下的作物，把它收进篮子。', target }
    : {
        title: crop + '成熟啦',
        text: '按 4 拿篮子，点成熟的作物，收下第一份成果。',
        target,
        act: '4',
        label: '拿篮子',
        glow: '4',
      };
}

// 街上的小花和提示卡只在对应地点出现。路过湖边或离开房间不会被判作学会了。
function localGuide(g) {
  if (mode === 'room' && guiding(g, 'decor')) {
    if (!g.done.includes('decorSelect'))
      return {
        section: 'decor',
        title: '想先换哪一样？',
        text: '点房间里的家具，或在下方选一类。比如，试试换一块地毯。',
        glow: 'parts',
      };
    return {
      section: 'decor',
      title: '试试另一款',
      text: '点款式名两侧的箭头切换。喜欢哪一款，就停在哪一款。',
      glow: 'style',
    };
  }
  if (mode === 'bakery' && guiding(g, 'cook'))
    return {
      section: 'cook',
      title: '面包出炉前',
      text: '点下方「烤点心」看食谱，也可以走到烤箱旁按 E。',
      glow: 'oven',
      act: 'oven',
      label: '看食谱',
    };
  if (mode !== 'town') return;
  if (fishingPlace() >= 0) {
    if (guiding(g, 'fish'))
      return {
        section: 'fish',
        title: '水面有动静',
        text: '点下方的钓竿，或按 F。先来试试抛竿，第一次咬钩会等你。',
        glow: 'fish',
        act: 'cast',
        label: '拿起钓竿',
      };
    return;
  }
  if (atFarm()) {
    if (!guiding(g, 'garden')) return;
    gardenProgress(g);
    const step = guideSections.garden[2].find((k) => !g.done.includes(k));
    return { section: 'garden', ...gardenTip(step, g) };
  }
  if (guiding(g, 'walk') && distance(state, door) < 8.8)
    return {
      section: 'walk',
      title: '出门走走吧',
      text: '点路面，或按住 WASD、方向键走几步。想去哪儿都可以。',
    };
  if (guiding(g, 'chat')) {
    const target = guideNeighbor();
    if (target && distance(target, state) < 5.4)
      return {
        section: 'chat',
        title: '和邻居打声招呼',
        text: '点小花下的邻居，或走近按 E。选一句话回应对方。',
        target,
        act: 'meet',
        label: '去打招呼',
      };
  }
}

function hideLocalGuide() {
  if (guideBox.hidden) return;
  guideBox.hidden = true;
  guideBox.replaceChildren();
  guideBox.signature = '';
  pointGuide(null);
  delete document.body.dataset.lesson;
}

function refreshGuide() {
  const g = state.life.guide;
  if (!g || filmSession || !el('overlay').hidden) return hideLocalGuide();
  const tip = localGuide(g);
  if (!tip) return hideLocalGuide();
  const section = tip.section,
    folded = g.collapsed.includes(section);
  pointGuide(folded || field.job ? null : tip.target);
  const key = [section, folded, tip.title, tip.text, tip.act, tip.glow].join('|');
  if (key === guideBox.signature && !guideBox.hidden) return;
  guideBox.hidden = false;
  guideBox.signature = key;
  guideBox.classList.toggle('teaching', !folded);
  document.body.dataset.lesson = folded ? '' : tip.glow || '';
  guideBox.classList.toggle('folded', folded);
  const [name, , steps] = guideSections[section];
  const index = steps.findIndex((k) => !g.done.includes(k));
  const heading = `<button class="guideHeading" data-act="guide:fold:${section}" aria-expanded="${!folded}" title="${folded ? '展开指引' : '收起指引'}">
    ${blossom} ${name}<small>${steps.length > 1 ? index + 1 + ' / ' + steps.length : '指引'}</small>
    ${icon('right', 15)}</button>`;
  const marks =
    steps.length === 1
      ? ''
      : `<div class="guideMarks" aria-hidden="true">${steps.map((k, i) => '<i class="' + (g.done.includes(k) ? 'done' : i === index ? 'now' : '') + '"></i>').join('')}</div>`;
  guideBox.innerHTML =
    heading +
    (folded
      ? ''
      : `<div class="guidePage">${marks}
    <div aria-live="polite"><strong>${tip.title}</strong><p>${tip.text}</p></div>
    <div class="guideFoot"><button data-act="guide:skip:${section}">跳过这项</button>
    ${tip.act ? '<button data-act="guide:' + tip.act + '">' + tip.label + icon('arrow', 16) + '</button>' : ''}</div></div>`);
}

// 面板里的提示和玩法共用一个弹窗，不拦截操作。切换阶段只替换提示，不重建游戏按钮。
function clearLesson() {
  el('inPlaceLesson')?.remove();
  for (const node of el('overlay').querySelectorAll('.guideGlow')) node.classList.remove('guideGlow');
}
function teach(section, heading, text, selector) {
  clearLesson();
  if (!guiding(state.life.guide, section)) return;
  const panel = el('overlay').querySelector('.modal');
  if (!panel) return;
  const strip = document.createElement('div');
  strip.id = 'inPlaceLesson';
  strip.dataset.section = section;
  strip.innerHTML = `${blossom}<div role="status"><strong></strong><span></span></div><button data-act="guide:skip:${section}" title="只跳过这一项">跳过这项</button>`;
  strip.querySelector('strong').textContent = heading;
  strip.querySelector('span').textContent = text;
  panel.querySelector('header').after(strip);
  if (selector) panel.querySelector(selector)?.classList.add('guideGlow');
}

function guideBook() {
  const g = state.life.guide;
  const lines = Object.entries(guideSections).map(([id, [name, where]]) => {
    const skip = g.skipped.includes(id),
      done = guideComplete(g, id);
    return `<div class="manualRow"><div><b>${name}</b><small>${where}</small></div>
      <span>${skip ? '已跳过' : done ? '已学会' : '已开启'}</span>
      <button data-act="guide:${skip || done ? 'reset' : 'skip'}:${id}">${skip || done ? '重新学' : '跳过'}</button></div>`;
  });
  dialog(
    '新手指引',
    `<p>走到相应地点或打开玩法时，才会看到提示。重新学习只会重置这一项的指引。</p>
    <div class="manualList">${lines.join('')}</div><div class="lifeRow">
    <button class="lbtn sub" data-act="guide:allOff">全部关闭</button>
    <button class="lbtn" data-act="guide:allOn">全部重学</button>
    <button class="lbtn sunny" data-act="close">完成</button></div>`,
    'manualDesk',
    'sprout'
  );
}
function guideAction(action, section) {
  if (!inGame() || filmSession) return;
  const g = state.life.guide;
  if (!g) return;
  if (action === 'book') return guideBook();
  if (action === 'pin' && mode === 'town') {
    const q = guidePin.target;
    if (!q || guidePin.hidden) return;
    if (q.kind === 'npc') return play.meet(q.i);
    const tool = [2, 3, 0, 0, 4][plotState(state.plots[q.i]).stage];
    if (tool && field.tool !== tool) return selectTool(tool);
    if (!tool) return toast('等它长大，再来采收。');
    return play.visit(q);
  }
  if (action === 'meet' && mode === 'town') {
    const e = guideNeighbor();
    if (e) play.meet(e.i);
    return;
  }
  if (action === 'cast' && mode === 'town') return quickFish();
  if (action === 'oven' && mode === 'bakery') return home.serve('oven');
  if (['2', '3', '4'].includes(action)) return selectTool(+action);
  if (action === 'allOff') g.skipped = Object.keys(guideSections);
  else if (action === 'allOn') state.life.guide = readGuide({ version: 2 });
  else if (!Object.hasOwn(guideSections, section)) return;
  else if (action === 'fold') {
    if (g.collapsed.includes(section)) g.collapsed = g.collapsed.filter((k) => k !== section);
    else g.collapsed.push(section);
  } else if (action === 'skip') {
    if (!g.skipped.includes(section)) g.skipped.push(section);
    clearLesson();
    if (section === 'fish' && mini?.game === 'fish' && mini.phase === 'bite') mini.start = mini.time;
  } else if (action === 'reset') {
    g.done = g.done.filter((k) => !guideSections[section][2].includes(k));
    g.skipped = g.skipped.filter((k) => k !== section);
    g.collapsed = g.collapsed.filter((k) => k !== section);
    if (section === 'garden') g.plot = -1;
  } else return;
  save();
  if ($('.manualDesk')) {
    const top = $('.manualDesk').scrollTop;
    guideBook();
    $('.manualDesk').scrollTop = top;
  } else refreshGuide();
}
