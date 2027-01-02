// 桌面端的主循环由 AppKit 调度，所有 3D 帧由 C++ 生成。
const renderer=new DesktopStage(el('world'));
const camera = new T.OrthographicCamera(-1, 1, 1, -1, 0.1, 160);
const scene = new T.Scene(),
  sun = new T.DirectionalLight(0xfff1d3, 1.96);
sun.castShadow = true;
sun.shadow.mapSize.set(1536, 1536);
sun.shadow.normalBias = 0.021;
sun.shadow.bias = -0.00035;
const hem = new T.HemisphereLight(0xfffcf6, 0xffe6e1, 2.24),
  back = new T.DirectionalLight(0xfff4d5, 1.46);
back.position.set(2, 5, -6);
scene.add(hem, sun, back, sun.target);
function sunlight(x, z, r) {
  const cam = sun.shadow.camera;
  Object.assign(cam, { left: -r, right: r, bottom: -r, top: r, near: 0.2, far: 85 });
  cam.updateProjectionMatrix();
  sun.position.set(x - 14, 25, z + 12);
  sun.target.position.set(x, 0, z);
}
function ortho(height, cx = 0.5, cy = 0.5) {
  const width = (height * innerWidth) / innerHeight;
  camera.left = -width * cx;
  camera.right = width * (1 - cx);
  camera.top = height * cy;
  camera.bottom = -height * (1 - cy);
  camera.updateProjectionMatrix();
}
let state = newTown();
let toastTimer;
function toast(text, duration = 2200) {
  clearTimeout(toastTimer);
  el('toast').textContent = text;
  el('toast').classList.add('show');
  toastTimer = setTimeout(() => el('toast').classList.remove('show'), duration);
}
loadSettings();
let audioCtx;
function chime(...notes) {
  if (!settings.sound) return;
  try {
    audioCtx ??= new (window.AudioContext || window.webkitAudioContext)();
    if (audioCtx.state === 'suspended') audioCtx.resume();
    notes.forEach((freq, i) => {
      const t = audioCtx.currentTime + i * 0.081,
        osc = audioCtx.createOscillator(),
        gain = audioCtx.createGain();
      osc.type = 'sine';
      osc.frequency.value = freq;
      gain.gain.setValueAtTime(0.0001, t);
      gain.gain.exponentialRampToValueAtTime(0.065, t + 0.019);
      gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.38);
      osc.connect(gain).connect(audioCtx.destination);
      osc.start(t);
      osc.stop(t + 0.4);
    });
  } catch (e) {
    settings.sound = false;
  }
}
let mode = 'title',
  draft = { ...state.actor },
  preview,
  play,
  home,
  angle = -0.21,
  targetAngle = angle,
  wiggle = 0,
  time = 0;
const platform = floatingGarden();
el('sky').innerHTML = panorama();
function inGame() {
  return mode !== 'title' && mode !== 'creator';
}
function systemUI() {
  el('system').innerHTML =
    (inGame()
      ? circleButton('book', 'book', '居民手册 · B') +
        circleButton('bag', 'bag', '背包与心愿 · I') +
        circleButton('map', 'map', '小镇地图 · M')
      : '') +
    (mode === 'title' ? '' : circleButton('settings', 'gear', '游戏设置')) +
    circleButton('audio', settings.sound ? 'sound' : 'mute', settings.sound ? '关闭音效' : '开启音效') +
    circleButton('help', 'help', '玩法帮助');
}
function previewCamera() {
  const rect = el('stage').getBoundingClientRect(),
    small = rect.width > innerWidth * 0.9;
  const h = Math.max(small ? 4.31 : 5.08, ((small ? 4.04 : 4.63) * rect.height) / rect.width);
  ortho(
    (h * innerHeight) / rect.height,
    (rect.left + rect.width * 0.5) / innerWidth,
    (rect.top + rect.height * (small ? 0.482 : 0.455)) / innerHeight
  );
  camera.position.set(0, 3.81, 11);
  camera.lookAt(0, 0.971, 0);
}
function resize() {
  renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 1.8, Math.max(1, 1900 / innerWidth)));
  renderer.setSize(innerWidth, innerHeight, false);
  if (mode === 'title') welcome.resize();
  else if (mode === 'creator') previewCamera();
  else (mode === 'town' ? play : home)?.resize();
  if (!el('overlay').hidden) placeAtlasMarker();
}
function creator() {
  normalLight();
  hem.intensity = 2.24;
  sun.intensity = 1.96;
  back.intensity = 1.46;
  mode = 'creator';
  document.body.className = 'creator';
  el('hud').hidden = true;
  scene.background = null;
  scene.fog = null;
  scene.add(platform.g);
  sunlight(0, 0, 2.56);
  sun.position.set(-11, 17, 22);
  sun.shadow.normalBias = 0.009;
  angle = targetAngle = -0.21;
  draft = outfitFor(state.actor);
  editingPart = null;
  el('nickname').value = draft.name || '';
  syncName();
  systemUI();
  resize();
  drawCreator();
}
function syncName() {
  draft.name = el('nickname').value;
  el('namecount').textContent = draft.name.length + '/12';
}
el('nickname').addEventListener('input', syncName);
let editingPart = null,
  stylePage = 0;
const pageSize = 8;
function selectedPage() {
  return Math.floor(looksFor(draft.id, editingPart, draft.gender).indexOf(draft[editingPart]) / pageSize);
}
function openCatalog(part) {
  editingPart = part;
  stylePage = part ? selectedPage() : 0;
  drawChoices();
}
function drawChoices() {
  const current = person[draft.id];
  const activePart = wardrobe[editingPart];
  const panel = el('panel');
  panel.className = 'paper g' + current.group;
  panel.querySelector('h1').innerHTML = activePart
    ? '<button class="backToTypes" data-act="types">' +
      icon('left') +
      '选人格</button><span class="catalogTitle">' +
      current.id +
      ' · ' +
      activePart.label +
      '</span>'
    : icon('sprout') + '选择人格';
  panel.querySelector('[data-act="random"]').hidden = !!activePart;
  el('stylePages').hidden = !activePart;
  el('types').hidden = !!activePart;
  el('catalog').hidden = !activePart;
  if (!activePart) {
    el('types').innerHTML = people
      .map((p) => {
        const active = p.id === draft.id;
        return `<button class="type g${p.group}" data-act="type:${p.id}" aria-pressed="${active}"><strong>${p.id}</strong><small>${p.title}</small>${active ? '<span class="chosen">' + icon('check') + '</span>' : ''}</button>`;
      })
      .join('');
  } else {
    const choices = looksFor(draft.id, editingPart, draft.gender);
    const start = stylePage * pageSize;
    el('stylePages')
      .querySelector('[data-act="page:-1"]')
      .setAttribute('aria-label', '上一页' + activePart.label);
    el('stylePages')
      .querySelector('[data-act="page:1"]')
      .setAttribute('aria-label', '下一页' + activePart.label);
    el('stylePageNumber').textContent = stylePage + 1 + ' / ' + Math.ceil(choices.length / pageSize);
    el('catalog').className = editingPart;
    el('catalog').innerHTML = choices
      .slice(start, start + pageSize)
      .map((index, i) => {
        const { name, scope } = styleLabel(draft.id, editingPart, index, draft.gender);
        const src = portrait({ ...draft, [editingPart]: index }, editingPart);
        const selected = index === draft[editingPart];
        return `<button class="swatch" data-act="wear:${index}" aria-pressed="${selected}" aria-label="${name} · ${scope}">
       <img src="${src}" draggable="false" alt=""><span class="scope s${Math.min(2, start + i)}">${scope}</span>
       <strong>${name}</strong>${selected ? '<i class="chosen">' + icon('check') + '</i>' : ''}</button>`;
      })
      .join('');
  }
  const row = (img, title, html) => `<div class="pick"><label>${icon(img)}${title}</label>${html}</div>`;
  function styleRow(part) {
    const w = wardrobe[part],
      options = looksFor(draft.id, part, draft.gender);
    const index = options.indexOf(draft[part]);
    const { name, scope } = styleLabel(draft.id, part, draft[part], draft.gender);
    return row(
      w.icon,
      w.label,
      `<div class="step ${editingPart === part ? 'editing' : ''}">
    <button data-act="${part}:-1" aria-label="上一款${w.label}">${icon('left')}</button>
    <button class="styleName" data-act="catalog:${part}" aria-controls="catalog" aria-expanded="${editingPart === part}" title="看图挑选${w.label} · ${index + 1}/${options.length}">
     <span class="scope s${Math.min(index, 2)}">${scope}</span>${name}${icon('tiles')}
    </button>
    <button data-act="${part}:1" aria-label="下一款${w.label}">${icon('right')}</button></div>`
    );
  }
  el('custom').innerHTML =
    row(
      'person',
      '性别',
      `<div class="gender">${['女生', '男生'].map((name, i) => `<button data-act="gender:${i}" class="${draft.gender === i ? 'active' : ''}" aria-pressed="${draft.gender === i}">${icon(i ? 'male' : 'female')}${name}</button>`).join('')}</div>`
    ) + styleKeys.map(styleRow).join('');
}
function drawCreator() {
  discard(preview?.root);
  preview = makeActor(draft);
  preview.root.rotation.y = angle;
  scene.add(preview.root);
  const current = person[draft.id];
  drawChoices();
  el('nametag').className = 'g' + current.group;
  el('nametag').innerHTML = `<div><b>${draft.id}</b><b>${current.title}</b></div><p>${current.traits}</p>`;
  const label = !pendingSlot ? '返回小镇' : pendingSlot.raw ? '覆盖并搬入' : '搬入小镇';
  el('movein').innerHTML = label + icon('arrow', 25);
}
function handleCreator(cmd, v) {
  if (cmd === 'rotate') {
    targetAngle += (Number(v) * PI) / 4;
    return;
  }
  if (cmd === 'enter' || cmd === 'confirmOverwrite') {
    const first = !!pendingSlot;
    syncName();
    if (pendingSlot?.raw && cmd === 'enter') return confirmOverwrite();
    if (cmd === 'confirmOverwrite') {
      if (!pendingSlot?.raw || !$('.confirmOverwrite')) return;
      closeDialog();
    }
    state.actor = outfitFor({ ...draft, name: draft.name.trim() || '小芽' });
    if (first) state.life.guide = readGuide({ version: 2 });
    if (!save(true)) return;
    discard(preview.root);
    preview = null;
    scene.remove(platform.g);
    startTown(first);
    return;
  }
  if (cmd === 'catalog' && styleKeys.includes(v)) {
    openCatalog(editingPart === v ? null : v);
    return;
  }
  if (cmd === 'page' && editingPart) {
    const n = Math.ceil(looksFor(draft.id, editingPart, draft.gender).length / pageSize);
    stylePage = (stylePage + Number(v) + n) % n;
    drawChoices();
    return;
  }
  if (cmd === 'types') {
    openCatalog(null);
    return;
  }
  if (cmd === 'type' && Object.hasOwn(person, v)) {
    draft = outfitFor(draft, v);
    editingPart = null;
  } else if (cmd === 'random') {
    const pick = (a) => a[Math.floor(Math.random() * a.length)];
    draft.id = pick(people).id;
    draft.gender = pick([0, 1]);
    for (const key of styleKeys) draft[key] = pick(looksFor(draft.id, key, draft.gender));
    editingPart = null;
  } else if (cmd === 'gender') draft = switchGender(draft, Number(v));
  else if (styleKeys.includes(cmd)) {
    const options = looksFor(draft.id, cmd, draft.gender);
    draft[cmd] = options[(options.indexOf(draft[cmd]) + Number(v) + options.length) % options.length];
    if (editingPart) {
      editingPart = cmd;
      stylePage = selectedPage();
    }
  } else if (
    cmd === 'wear' &&
    editingPart &&
    looksFor(draft.id, editingPart, draft.gender).includes(Number(v))
  ) {
    draft[editingPart] = Number(v);
  } else return;
  wiggle = 1;
  targetAngle = -0.21;
  drawCreator();
}
let drag = null;
el('stage').addEventListener('pointerdown', (e) => {
  if (e.target.closest('button')) return;
  el('stage').setPointerCapture(e.pointerId);
  drag = { x: e.clientX, start: targetAngle };
});
el('stage').addEventListener('pointermove', (e) => {
  if (drag) targetAngle = drag.start + (e.clientX - drag.x) * 0.015;
});
el('stage').addEventListener('lostpointercapture', (e) => {
  if (drag && Math.abs(e.clientX - drag.x) < 5) wiggle = 1;
  drag = null;
});
document.addEventListener('click', (e) => {
  const btn = e.target.closest('button[data-act]');
  if (!btn || btn.disabled || (!el('overlay').hidden && !btn.closest('#overlay'))) return;
  const [cmd, v, v2] = btn.dataset.act.split(':');
  if (['set', 'defaults', 'audio'].includes(cmd)) {
    changePreference(cmd, v, v2);
    return;
  }
  chime(640);
  if (cmd === 'watchFilm') return showFilm(false);
  if (cmd === 'settings') return settingsMenu();
  if (cmd === 'title') return showTitle();
  if (cmd === 'saveCopy') return saveCopy();
  if (mode === 'title' && slotAction(cmd, v)) return;
  if (cmd === 'help') {
    help();
    return;
  }
  if (cmd === 'close') {
    closeDialog();
    return;
  }
  if (mode === 'creator') handleCreator(cmd, v);
  else if (inGame()) gameAction(cmd, v, v2);
});
window.addEventListener('resize', resize);
let prev = performance.now();
document.addEventListener('visibilitychange', () => {
  // 返回小镇时避免将窗口暂停渲染的那段时间算进游戏时钟。
  prev = performance.now();
  if (document.hidden && inGame()) save();
});
function frame(now) {
  // 短片使用独立的媒体时钟，放映时暂停三维场景和小镇日程。
  if (filmSession) {
    film.tick();
    prev = now;

    return;
  }
  const dt = clamp((now - prev) / 1000, 0.001, 0.073);
  updateTime(clamp((now - prev) / 1000, 0, 2));
  prev = now;
  time += dt;
  if (mode === 'title') welcome.animate(time);
  else if (mode === 'creator') {
    angle += (targetAngle - angle) * (1 - Math.exp(-dt * 12));
    wiggle = Math.max(0, wiggle - dt * 1.23);
    preview.root.rotation.y = angle;
    preview.animate(time, 0, Math.sin(PI * wiggle));
    platform.animate(time);
  } else if (mode === 'town') play.update(time, dt);
  else home.update(time, dt);
  if (inGame()) tickLife(time, dt);
  drawWorld();

}
showTitle();
window.townSuspend=()=>{
  if (inGame()) save();
  play?.keys?.clear();
  if (filmSession) film.pause();
};
window.townFrame=()=>frame(performance.now());
