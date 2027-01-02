// 界面与游戏规则。HTML 按钮使用 data-act 转发事件，与 3D 场景中的走近交互调用同一套函数。
function startTown(first = false) {
  mode = 'town';
  document.body.className = 'town';
  el('hud').hidden = false;
  el('room-tools').innerHTML = '';
  if (!play) play = buildPlay();
  else if (play.player.userData.look !== JSON.stringify(state.actor)) play.replaceAvatar();
  if (play.slot !== activeSlot) {
    play.slot = activeSlot;
    play.restorePlayer();
    lastClockSave = state.minutes;
  }
  play.player.userData.look = JSON.stringify(state.actor);
  hem.intensity = 1.83;
  sun.intensity = 1.628;
  back.intensity = 0.934;
  play.show();
  updateTime(0, true);
  systemUI();
  statusBar();
  el('controls').innerHTML =
    '<div class="guide"><span><kbd>WASD</kbd> 移动</span><span><kbd>E</kbd> 互动</span><span>点击地面行走</span><span>滚轮缩放</span></div>';
  renderBelt();
  prepareGuides(state);
  refreshGuide();
  if (first) return showFilm(true);
  if (!saves.persistent) toast('目前无法写入存档，退出小镇后进度可能丢失。', 4800);
  chime(440, 554, 659, 880);
}
// 从角色的同一套 3D 几何体生成圆形半身头像。仅在换装后重绘，无需额外图片资源。
const portraitCache = new Map();
function portrait(config = state.actor, crop = 'head') {
  const key = [config.id, config.gender, config.hair, config.outfit, crop].join('-');
  if (portraitCache.has(key)) return portraitCache.get(key);
  const stage = new T.Scene(),
    a = makeActor(config);
  if (crop === 'outfit') a.head.visible = false;
  const wide =
    [11, 16].includes(config.hair) || (config.hair === 5 && ['ESTP', 'INTP', 'ENTJ'].includes(config.id));
  const [half, y] = crop === 'outfit' ? [0.751, 0.647] : [wide ? 1.097 : 0.986, 1.755];
  const cam = new T.OrthographicCamera(-half, half, half, -half, 0.1, 15);
  cam.position.set(0, y + 0.265, 5);
  cam.lookAt(0, y, 0);
  const keyLight = new T.DirectionalLight(0xfff2dd, 2.21);
  keyLight.position.set(-3, 5, 6);
  a.root.rotation.y = crop === 'outfit' ? -0.218 : 0.217;
  a.head.rotation.z = a.tilt * 0.85;
  stage.add(a.root, keyLight, new T.HemisphereLight(0xfffcf7, 0xffded7, 2.292));
  const portraitURL = renderSticker(stage, cam, 168, 168);
  if (portraitCache.size >= 36) portraitCache.delete(portraitCache.keys().next().value);
  portraitCache.set(key, portraitURL);
  discard(a.root);
  return portraitURL;
}
function statusBar() {
  const p = person[state.actor.id];
  el('playerbar').innerHTML =
    `<button class="profile g${p.group}" data-act="look" aria-label="修改形象" title="修改形象">
  <div class="photo"><img alt="${p.id} 角色头像" src="${portrait()}" draggable="false"><i>${icon('edit', 12)}</i></div>
  <div class="profiletext"><strong id="playername"></strong><div class="place"><b>${p.id}</b> ${p.title}</div></div></button>`;
  // 昵称是用户输入，始终按纯文本显示。
  el('playername').textContent = state.actor.name;
}
function dialog(title, content, kind = '', symbol = 'sprout') {
  endLifeOverlay();
  play?.stop();
  play?.hover(0, 0, false);
  for (const panel of ['titleScreen', 'system', 'creator', 'hud']) el(panel).inert = true;
  el('overlay').hidden = false;
  el('overlay').innerHTML =
    `<section class="modal paper ${kind}" role="dialog" aria-modal="true" aria-label="${title}"><header><h2>${icon(symbol, 25)}${title}</h2>${circleButton('close', 'close', '关闭')}</header>${content}</section>`;
  if (mode === 'town') play.resize();
}
function closeDialog() {
  endLifeOverlay();
  for (const panel of ['titleScreen', 'system', 'creator', 'hud']) el(panel).inert = false;
  el('overlay').hidden = true;
  el('overlay').replaceChildren();
  if (mode === 'town') play.resize();
}
function choice(action, name, detail = '', symbol = 'right') {
  return `<button class="option" data-act="${action}"><span>${name}</span>${detail ? '<small>' + detail + '</small>' : ''}${icon(symbol, 19)}</button>`;
}
function help() {
  const saveInfo = saves.persistent
    ? '「开始游戏」可以新建或覆盖存档。「加载存档」可以选择已有角色，进度自动保存到所选存档。存档保存在这台 Mac 上。'
    : '目前无法写入存档，退出小镇后进度可能丢失。';
  const tips =
    mode === 'creator'
      ? `<p>选好人格，填写昵称，或保留默认名「小芽」。点发型或服装名称看图试穿，发型和服装各有两页，用右上角箭头翻页。换性别时通用款保留，其余切换到对应款。点「选人格」返回。专属款跟随人格，组内款在同色组共享，通用款自由搭配。拖动小人可以转身。</p>`
      : '';
  dialog(
    '小镇生活指南',
    tips +
      `
  <div class="tip">${icon('heart')}<p><b>小镇日记 J</b>　按 J 邀请满 9 点好感的朋友、照看农场、翻小镇日常、领宠物和查看节日。按 F 钓鱼，按 P 拍照。时钟 T 可以快进到明天或节日。</p></div>
  <div class="tip">${icon('moments')}<p><b>小镇日常 Q</b>　白天经过街角，点点花朵旁的小物件，或按 Q 停一停。可以听邻居聊天，凑近看一看，或一起去别的地方。次日打开 J 里的「小镇日常」收信。</p></div>
  <div class="tip">${icon('map')}<p><b>散步</b>　按 WASD 或方向键移动，也可以点地面行走。按住 Shift 加速，滚轮缩放。点齿轮可以调步速、一天时长和音效。</p></div>
  <div class="tip">${icon('chat')}<p><b>认识邻居</b>　悬停查看名字，点击居民或走近按 E，每天首次回应加 1 点，送礼加 2 至 4 点。好感满 ${friendAt} 点就能去对方家里做客。按 B 找人，按 M 选「居民住宅」查门牌。</p></div>
  <div class="tip">${icon('sprout')}<p><b>种植</b>　沿小屋右侧的小路往后走，或按 M 前往屋后的农场，数字键 1 至 4 选择松土、种子、浇水或采收。按住划过多块田，角色会按顺序照料。松土可多收一份。按 I 查看背包和心愿。</p></div>
  <div class="tip">${icon('build')}<p><b>一起建设 G</b>　看邻居的心愿，去现场交材料。隔天就能看到发起人来帮忙。路上还可以摇苹果树、摸宠物、摘花或在门前荡秋千。</p></div>
  <div class="tip">${icon('house')}<p><b>布置小屋</b>　点击绿屋顶小屋进入，选择家具和款式。点左上角头像可换装，Esc 关闭面板或出门。</p></div>
  <div class="tip">${icon('sun')}<p><b>时间与出游</b>　时钟只显示整点，按 T 可快进或暂停昼夜。按 M 点地标立即传送，有内景的建筑可直接进入。点头像找人或点住宅串门会沿路步行，长途可点「搭车到附近」。手动移动或按 Esc 可中途停下。绿点表示正在活动，脚印表示赶路，月亮表示在家。打开地图和居民手册时会继续走时。晚上可以在门口和邻居聊天。</p></div>
  <div class="tip">${icon('star')}<p><b>逛新街区</b>　打开地图的「街角手账」，点缩略图去收集 12 枚印章。点场景里的物件或底部按钮会自动走近，也能靠近按 E。书屋有三枚书签可以收集。温室的花束和画坊的画可以带回家。乐园里能坐摩天轮和旋转木马，按 Esc 可提前下车。</p></div>
  <p class="note">${saveInfo}</p>`,
    'help',
    'help'
  );
}
function cropIcon(i) {
  const svg = [
    '<path fill="#fa853c" d="M7 9q8-7 12 3L6 24Q3 26 3 22Z"/><path fill="#55a456" d="M12 7L11 1l4 1 1 4 4-6 3 3-5 5 7-2 1 4-8 1Z"/><path d="M7 13l3 2m0 3 3-3" stroke="#e76529" stroke-width="1.8"/>',
    '<path fill="#f36258" d="M4 6Q14 2 23 7Q28 14 14 25Q4 22 2 12Z"/><path fill="#619f48" d="M14 10L8 6 2 8 9 2 12 4 15 0 16 4 24 3 18 7 19 11Z"/><path d="M7 12v2m5 3v2m2-7v2m6-3v2" stroke="#ffe7ad" stroke-width="2"/>',
    '<path stroke="#4b9646" stroke-width="2" d="M13 12v14"/><path fill="#72b44f" d="M13 24q1-9 11-6-4 6-11 6M13 24q-1-9-11-6 4 6 11 6"/>' +
      Array.from(
        { length: 8 },
        (_, j) =>
          '<ellipse cx="13" cy="4.4" rx="3" ry="5" transform="rotate(' + j * 45 + ' 13 10)" fill="#ffc12b"/>'
      ).join('') +
      '<circle cx="13" cy="10" r="5.2" fill="#985232"/>',
  ];
  svg.push(
    '<circle cx="13" cy="14" r="11" fill="#eb553a"/><path d="M4 4l7 1 2-6 3 6 8-2-7 6-9 2z" fill="#41a956"/>',
    '<path d="M12 8V0" stroke="#43784a" stroke-width="4"/><ellipse cx="13" cy="14" rx="13" ry="10" fill="#ea742f"/><ellipse cx="13" cy="14" rx="7" ry="10" fill="#ffa23c"/>',
    '<ellipse cx="13" cy="12" rx="7" ry="13" fill="#ffbf34"/><path d="M13 26Q2 25 2 10Q12 16 13 26Q14 13 25 8Q23 25 13 26" fill="#60ae41"/>'
  );
  return '<svg viewBox="0 -2 27 30" width="29" height="32">' + svg[i] + '</svg>';
}
function farm(i) {
  const plot = state.plots[i],
    s = plotState(plot);
  if (!plot) {
    dialog(
      '第 ' + (i + 1) + ' 块田',
      '<p>选择种子。种子不限量，浇水后开始生长。</p>' +
        crops.map((c, j) => choice('seed:' + i + ':' + j, cropIcon(j) + c.name, c.seconds + ' 秒')).join(''),
      'farmUI'
    );
    return;
  }
  const name = crops[plot.crop].name;
  if (s.stage === 1) {
    dialog(
      '浇灌' + name,
      '<p>第 ' +
        (i + 1) +
        ' 块地已经播好种子。给它浇一次水，约 ' +
        crops[plot.crop].seconds +
        ' 秒就能收获。</p><button class="primary" data-act="water:' +
        i +
        '">' +
        icon('water') +
        ' 浇水</button>'
    );
    return;
  }
  if (s.stage !== 4) {
    toast(name + '还要 ' + s.left + ' 秒成熟，不需要再浇水了。');
    return;
  }
  const n = bringIn(i);
  sharedMoment('farm');
  save();
  play.updatePlants();
  chime(587, 740, 880);
  toast('收获了 ' + n + ' 份' + name + '！可以送给邻居。');
}
function backpack() {
  const tasks = [
    ['认识一位邻居', Object.keys(state.bonds).length > 0],
    ['收获任意作物', state.fun > 0],
    ['装饰自己的小屋', state.decorated],
  ];
  const completed = tasks.filter((a) => a[1]).length;
  dialog(
    '我的背包',
    `<div class="inventory">${crops.map((c, i) => '<div>' + cropIcon(i) + '<b>' + c.name + '</b> × ' + state.items[i] + '</div>').join('')}</div>
  <p class="note">烘焙 ${state.cooked.reduce((a, b) => a + b, 0)} 次　·　喝茶 ${state.tea} 次　·　观测流星 ${state.stars} 次</p>
  <p class="note">书签 ${state.trips.read.filter(Boolean).length} / 3　·　游乐设施 ${state.trips.rides} 次　·　家中纪念品 ${[state.trips.bouquet >= 0 ? '花束' : '', state.trips.framed ? '画作' : '', state.life.frame >= 0 ? '照片' : ''].filter(Boolean).join('、') || '暂无'}</p>
  <button class="lifeLink" data-act="life:pantry">查看鱼篓、农场食材与点心 · ${state.life.leaves} 叶币</button><h3>入住心愿　${completed} / 3</h3><div class="tasks">${tasks.map(([name, done]) => '<div class="' + (done ? 'done' : '') + '"><i>' + (done ? icon('check', 15) : '') + '</i>' + name + '</div>').join('')}</div>
  <p class="note">${completed === 3 ? '心愿已全部达成！窗边的小星灯已点亮。' : '完成全部心愿，家里会亮起一盏小星灯。'}</p>
  <p>累计收获 ${state.fun} 份　·　累计送礼 ${Object.values(state.bonds).reduce((n, b) => n + b.gifts, 0)} 次</p>`,
    '',
    'bag'
  );
}
function allDone() {
  return Object.keys(state.bonds).length > 0 && state.fun > 0 && state.decorated;
}
function knock(i) {
  const p = people[i],
    a = addresses[i],
    b = relation(p);
  dialog(
    p.name + '的家',
    '<div class="visitorCard g' +
      p.group +
      '"><img src="' +
      portrait(p) +
      '" alt=""><div><b>' +
      a.street +
      ' ' +
      a.number +
      ' 号 · ' +
      a.title +
      '</b><p>好感 ' +
      b.score +
      ' / ' +
      friendAt +
      '　还差 ' +
      b.left +
      ' 点</p></div></div>' +
      '<p>成为朋友后就可以来做客啦。每天首次聊完加 1 点，送一份心爱之物额外加 1 点。</p>' +
      '<div class="visitChoices"><button data-act="close">改天再来</button><button data-act="meet:' +
      i +
      '" class="tripSelected">' +
      (play.residents[i].visit.inside === 'home' ? '门口聊聊' : '去找' + p.name) +
      '</button></div>',
    'locked',
    'lock'
  );
}
function book() {
  const known = people.filter((p) => state.bonds[p.id]?.visits).length;
  const cards = people
    .map((p, i) => {
      const b = relation(p),
        spot = play.residents[i].visit;
      const line = bondName(b.score) + ' · ' + b.score + (b.friend ? '' : ' / ' + friendAt);
      return (
        '<article class="g' +
        p.group +
        '"><button data-act="meet:' +
        i +
        '" aria-label="寻找' +
        p.name +
        ' ' +
        p.id +
        '">' +
        '<img src="' +
        portrait(p) +
        '" alt="" draggable="false"><span><b>' +
        p.name +
        ' <small>' +
        p.id +
        '</small></b><em>' +
        p.job +
        '</em>' +
        '<i>' +
        icon('pin', 13) +
        '<span>' +
        spot.status +
        '</span>' +
        '</i></span>' +
        (state.bonds[p.id] ? '<strong aria-label="已认识">' + icon('check', 13) + '</strong>' : '') +
        '</button>' +
        '<button class="visitHome" data-act="knock:' +
        i +
        '" aria-label="前往' +
        p.name +
        '的家，' +
        line +
        '">' +
        icon(b.friend ? 'house' : 'lock', 14) +
        line +
        '　' +
        (b.friend ? '去做客' : '去敲门') +
        '</button></article>'
      );
    })
    .join('');
  dialog(
    '居民手册',
    '<div class="bookIntro"><button class="lifeLink" data-act="life:friends">邀约</button><b>已认识 ' +
      known +
      ' / 16</b><span>点头像去找居民。每天初聊 +1，送礼 +2 起，好感满 ' +
      friendAt +
      ' 点就能串门。</span></div><div class="booklist">' +
      cards +
      '</div>' +
      '<div class="bookActions"><button data-act="map">' +
      icon('map', 18) +
      ' 小镇地图</button><button data-act="homes">' +
      icon('house', 18) +
      ' 居民住宅</button></div>',
    'handbook',
    'book'
  );
  refreshScheduleView(true);
}
function gameAction(cmd, v, arg) {
  if (cmd === 'guide') return guideAction(v, arg);
  if (cmd === 'life') return lifeActions[v]?.(arg);
  const i = Number(v);
  switch (cmd) {
    case 'clock':
      timeMenu();
      break;
    case 'pauseclock':
      state.paused = !state.paused;
      closeDialog();
      updateTime(0, true);
      save();
      break;
    case 'skip':
      skipTime(i);
      break;
    case 'cafe':
      home.serve(v);
      break;
    case 'bake':
      home.bake(i);
      break;
    case 'observe':
      home.observe();
      break;
    case 'visit':
      play.visit(play.entities[i]);
      break;
    case 'interact':
      play.interact();
      break;
    case 'map':
      mapMenu();
      break;
    case 'ride':
      if (mode === 'town') play.ride();
      break;
    case 'stopTrip':
      if (mode === 'town') play.stop();
      break;
    case 'travel':
    case 'walkTo': {
      if (!Number.isInteger(i) || !destinations[i]) break;
      closeDialog();
      if (mode !== 'town' && mode !== 'creator') leaveRoom();
      const [title, , x, z] = destinations[i];
      const entity =
        i >= 6 && i < 10 ? play.venues[i - 6] : { 0: play.entities[0], 4: play.bakery, 5: play.lookout }[i];
      // 地图上的地标直接到达。日记、烘焙和好友邀约保留原有的步行路线。
      if (cmd === 'travel') play.teleport({ x, z }, entity);
      else {
        toast('前往' + title, 1400);
        play.travel({ x, z }, entity);
      }
      break;
    }
    case 'corners':
      cornerMenu();
      break;
    case 'corner': {
      closeDialog();
      if (mode !== 'town') leaveRoom();
      const e = play.corners[i];
      play.travel(e, e);
      break;
    }
    case 'homes':
      homeMap();
      break;
    case 'knock': {
      closeDialog();
      if (mode !== 'town') leaveRoom();
      const e = play.houses[i];
      play.travel(e, e);
      break;
    }
    case 'host':
      if (mode === 'guest') {
        closeDialog();
        home.chat();
      }
      break;
    case 'story':
      if (mode === 'guest') home.story();
      break;
    case 'station':
      if (mode === 'venue') home.approach(i);
      break;
    case 'outing':
      if (mode === 'venue' && home.index === i) home.choose(Number(arg));
      break;
    case 'endRide':
      if (mode === 'venue') home.endRide();
      break;
    case 'book':
      book();
      break;
    case 'bag':
      backpack();
      break;
    case 'meet':
      if (getVisitor() === i) return hostGuest();
      if (companion()?.i === i && mode !== 'town') return party();
      closeDialog();
      if (mode === 'guest' && home.ownerIndex === i && play.residents[i].visit.inside === 'home') {
        home.chat();
        break;
      }
      if (mode === 'bakery' && play.residents[i].visit.inside === 'bakery') {
        home.serve('chat');
        break;
      }
      if (mode !== 'town' && mode !== 'creator') leaveRoom();
      play.meet(i);
      break;
    case 'reply':
      reply(v, Number(arg));
      break;
    case 'gifts':
      gifts(v);
      break;
    case 'give':
      give(v, Number(arg));
      break;
    case 'seed':
      if (state.plots[i]) break;
      state.plots[i] = { crop: Number(arg), water: today().wet || state.life.farmLevel[2] ? Date.now() : 0 };
      save();
      play.updatePlants();
      if (state.plots[i].water) {
        closeDialog();
        toast('播好啦，已经自动浇水。');
      } else farm(i);
      break;
    case 'water':
      if (state.plots[i] && !state.plots[i].water) {
        state.plots[i].water = Date.now();
        save();
        closeDialog();
        play.updatePlants();
        chime(523, 784);
        toast('已浇水，' + crops[state.plots[i].crop].name + '开始生长了。');
      }
      break;
    case 'leave':
      leaveRoom();
      break;
    case 'furnish':
      home.select(i);
      break;
    case 'variant':
      home.change(i);
      break;
    case 'look':
      if (mode !== 'town' && mode !== 'creator') leaveRoom();
      play.stop();
      play.hover(0, 0, false);
      scene.remove(play.root);
      save();
      creator();
      break;
  }
}
// 输入层。打开任意弹窗或小镇窗口失去焦点时清空按键，避免角色持续行走。
el('overlay').addEventListener('click', (e) => {
  if (e.target === el('overlay')) closeDialog();
});
document.addEventListener('pointermove', (e) => {
  if (filmSession) return;
  if (mode === 'venue' && e.pointerType !== 'touch') {
    home.hover(e.clientX, e.clientY, e.target === el('world') && el('overlay').hidden);
    return;
  }
  if (mode !== 'town' || e.pointerType === 'touch') return;
  if (e.target.closest('.label')) return;
  play.hover(e.clientX, e.clientY, e.target === el('world'));
});
document.documentElement.addEventListener('pointerleave', () => {
  if (mode === 'town') play.hover(0, 0, false);
  if (mode === 'venue') home.hover(0, 0, false);
});
el('world').addEventListener('click', (e) => {
  if (!el('overlay').hidden) return;
  if (mode === 'town' && !consumeTrail(e)) play.click(e.clientX, e.clientY);
  else if (mode !== 'town' && home) home.click(e.clientX, e.clientY);
});
el('world').addEventListener(
  'wheel',
  (e) => {
    if (mode === 'town' && el('overlay').hidden) {
      e.preventDefault();
      if (e.shiftKey) return cycleTool(e.deltaY);
      play.magnify(clamp(e.deltaY * 0.0011, -0.12, 0.12));
    }
  },
  { passive: false }
);
document.addEventListener('keydown', (e) => {
  if (filmSession) return filmKey(e);
  const k = e.code;
  if (mode === 'title' && el('overlay').hidden) {
    if (k === 'Enter' && !e.repeat && !e.target.closest('button')) el('begin').click();
    return;
  }
  if (k === 'Escape') {
    if (!el('overlay').hidden) closeDialog();
    else if (mode === 'venue' && home.riding()) home.endRide();
    else if (mode === 'creator' && editingPart) openCatalog(null);
    else if (mode !== 'town' && mode !== 'creator') leaveRoom();
    else if (mode === 'town') {
      play.stop();
      holster();
    }
    return;
  }
  if (!el('overlay').hidden || !inGame() || e.metaKey || e.ctrlKey || e.altKey) return;
  if (
    (mode === 'town' || mode === 'bakery' || mode === 'venue') &&
    [
      'KeyW',
      'KeyA',
      'KeyS',
      'KeyD',
      'ArrowLeft',
      'ArrowRight',
      'ArrowDown',
      'ArrowUp',
      'ShiftLeft',
      'ShiftRight',
    ].includes(k)
  ) {
    e.preventDefault();
    play.keys.add(k);
    return;
  }
  if (e.repeat) return;
  if (mode === 'town' && fieldKey(k)) return;
  if (k === 'KeyQ') return openNearbyMoment();
  if (k === 'KeyJ') return journal();
  if (k === 'KeyP') return startCamera();
  if (k === 'KeyF') return quickFish();
  if (k === 'KeyT') timeMenu();
  else if (k === 'KeyB') book();
  else if (k === 'KeyI') backpack();
  else if (k === 'KeyM') mapMenu();
  else if (mode === 'guest' && (k === 'KeyE' || k === 'Space')) {
    e.preventDefault();
    home.chat();
  } else if ((mode === 'town' || mode === 'bakery' || mode === 'venue') && (k === 'KeyE' || k === 'Space')) {
    e.preventDefault();
    if (mode === 'bakery' || mode === 'venue') home.interact();
    else play.interact();
  }
});
window.addEventListener('keyup', (e) => play?.keys.delete(e.code));
window.addEventListener('blur', () => play?.keys.clear());
window.addEventListener('pagehide', () => {
  if (inGame()) save();
});
