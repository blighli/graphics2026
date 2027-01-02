// 室内外共用碰撞网格。自动步行会优先沿路，点地面和手动移动可自由穿过草地。
const distance = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);
function makeNavigation(walls, bounds = townLimits, roads = [], R = 0.32) {
  const obstacles=[],lanes=[];
  for(const a of walls)obstacles.push(a.x,a.z,a.r||0,a.w||0,a.d||0,a.sin||0,a.sin?a.cos:1);
  for(const r of roads)eachSegment(r,(x,z,u,v)=>lanes.push(x,z,u,v,r.width));
  const id=nativeMap([bounds.x1,bounds.x2,bounds.z1,bounds.z2,R],obstacles,lanes);
  if(id<0)throw Error('Invalid navigation grid');
  const nav={id,
    path:(p,q,follow=false)=>nativeRoute(id,p.x,p.z,q.x,q.z,follow),
    clear:(x,z)=>nativeClear(id,x,z),
    straight:(p,q)=>nativeStraight(id,p.x,p.z,q.x,q.z),
  };
  freePaths.register(nav,id);
  return nav;
}

function nearbyFooting({ x, z }, nav) {
  for (const r of [0.1, 0.2, 0.4]) {
    for (let i = 0; i < 16; i++) {
      const a = (i * TAU) / 16;
      const u = x + Math.sin(a) * r,
        v = z + Math.cos(a) * r;
      if (nav.clear(u, v)) return { x: u, z: v };
    }
  }
  return null;
}

const groundRay = new T.Raycaster(),
  horizontal = new T.Plane(new T.Vector3(0, 1, 0), 0);
function groundPoint(mx, my, unit = 1) {
  groundRay.setFromCamera(new T.Vector2((mx / innerWidth) * 2 - 1, 1 - (my / innerHeight) * 2), camera);
  return groundRay.ray.intersectPlane(horizontal, new T.Vector3())?.divideScalar(unit);
}
function project(x, y, z) {
  const a = new T.Vector3(x, y, z).multiplyScalar(townUnit).project(camera);
  return { x: ((a.x + 1) * innerWidth) / 2, y: ((1 - a.y) * innerHeight) / 2 };
}
function turn(actor, dir, dt) {
  const diff = dir - actor.rotation.y;
  actor.rotation.y += Math.atan2(Math.sin(diff), Math.cos(diff)) * (1 - Math.exp(-16 * dt));
}
// 保留已保存的步速档位。街上走快一点，店内仍用原来的步速，方便靠近物件。
function travelSpeed(keys, indoors = false) {
  const quick = keys.has('ShiftLeft') || keys.has('ShiftRight');
  const pace = settings.speed * (indoors ? 0.85 : 1.08);
  return pace * (quick ? 1.55 : 1);
}
// 实际移动距离决定步频，松开按键或碰到障碍后，四肢自然回到站姿。
function walkingCycle() {
  let phase = 0,
    amount = 0;
  return (speed, dt) => {
    [phase,amount]=nativeGait(phase,amount,speed,dt);
    return { phase, amount };
  };
}
function buildPlay() {
  const map = buildTown(),
    nav = makeNavigation(map.walls, townLimits, townPaths, 0.32 / townUnit),
    root = map.root;
  const keys = new Set(),
    plots = [],
    residents = [],
    camPos = new T.Vector3();
  const avatar = makeActor(state.actor),
    player = avatar.root;
  // 缩短室外路程，人物保持原来的世界尺寸。
  root.scale.setScalar(townUnit);
  player.scale.setScalar(0.833 / townUnit);
  root.add(player);
  const softLamp = new T.PointLight('#ffdbab', 0, 4.799);
  softLamp.position.set(0.68, 2.65, 1.406);
  player.add(softLamp);
  const entities = [{ kind: 'house', x: door.x, z: door.z + 0.24, h: 2.807, range: 1.908, name: '我的家' }];
  let speaker = null,
    chatView = false;
  const gait = walkingCycle();
  let zoom = 1,
    route = [],
    target = null,
    near = null,
    wave = 0,
    priorHint = '',
    prevSave = 0;
  for (const p of people) {
    const actor = makeActor(p);
    actor.root.scale.setScalar(0.73 / townUnit);
    root.add(actor.root);
    const npc = {
      kind: 'npc',
      actor,
      info: p,
      i: residents.length,
      x: 0,
      z: 0,
      gait: walkingCycle(),
      h: 2.029 / townUnit,
      range: 2.05 / townUnit,
      name: p.name + ' · ' + p.id,
    };
    residents.push(npc);
    entities.push(npc);
  }
  gardens.forEach((p, i) => {
    plots.push({ kind: 'farm', ...p, h: 0.386, range: 1.294, i, stage: -1, name: '农田' });
    entities.push(plots[i]);
  });
  const bakery = { kind: 'bakery', name: '麦穗面包屋', ...bakeryDoor, h: 3, range: 1.82 };
  const lookout = { kind: 'lookout', name: '河畔观星台', x: 4, z: 11.31, h: 1.09, range: 1.51 };
  entities.push(bakery, lookout);
  const houses = addresses.map(({ x, z }, i) => ({
    kind: 'neighbor',
    i,
    x,
    z,
    h: 3.2,
    range: 1.83,
    name: people[i].name + '的家',
  }));
  const venues = districts.map(({ x, z, name }, i) => ({
    kind: 'venue',
    i,
    x,
    z,
    h: 3.45,
    range: 1.88,
    name,
  }));
  const corners = streetCorners.map((c, i) => ({ ...c, i, kind: 'corner', range: 1.774 }));
  entities.push(...houses, ...venues, ...corners);
  const itinerary = makeRoutines(nav, projectPlan);
  let sampledAt = -1;
  function syncResidents(minutes = state.minutes, reset = false) {
    if (!reset && sampledAt === minutes) return;
    sampledAt = minutes;
    residents.forEach((e, i) => {
      const visit = companionVisit(i, e, minutes) || itinerary.sample(i, minutes);
      e.visit = visit;
      e.x = visit.x;
      e.z = visit.z;
      e.actor.root.visible = !visit.inside;
      e.actor.root.position.set(e.x, 0.032, e.z);
      if (reset) e.actor.root.rotation.y = visit.angle;
      const tag = e.tag?.querySelector('small');
      if (tag && tag.textContent !== visit.activity) tag.textContent = visit.activity;
    });
  }
  // 寻人时追踪本人。走得较远才重新寻路，避免对每一帧都作全图搜索。
  let lastPursuit = 0;
  function followResident(t) {
    if (target?.kind !== 'npc' || !el('overlay').hidden) return;
    const last = route.at(-1);
    if (last && (distance(last, target) < 1.04 || t - lastPursuit < 0.52)) return;
    if (distance(target, player.position) < target.range * 0.742) return;
    lastPursuit = t;
    const end = { x: target.x, z: target.z };
    route = nav.path(player.position, end, true);
    map.cursor.position.set(end.x, 0.155, end.z);
    map.cursor.visible = true;
  }
  // 默认走完整条路线。玩家主动搭车时，只跳过已经验证可走的路段，最后几步照常走。
  let walkingTrip = false;
  // 沿规划出的折线按弧长放置小光点。只画近处一截，避免遮住远处的角色。
  const trail = group(root);
  const rim = new T.MeshBasicMaterial({ color: '#e49a31' }),
    core = new T.MeshBasicMaterial({ color: '#fffbe0' });
  const marks = Array.from({ length: 9 }, (_, i) => {
    const mark = group(trail);
    for (const [material, y, r] of [
      [rim, 0, 0.111],
      [core, 0.012, 0.081],
    ]) {
      const dot = tube(mark, material, 0, y, 0, r, r, 0.01, 8);
      dot.castShadow = dot.receiveShadow = false;
    }
    mark.scale.setScalar(1 - i * 0.057);
    return mark;
  });
  trail.visible = false;
  function showPath() {
    trail.visible = walkingTrip && route.length > 0;
    if (!trail.visible) return;
    let p = player.position,
      remaining = 0.84;
    let k = 0;
    for (const mark of marks) {
      while (k < route.length && distance(p, route[k]) <= remaining) {
        remaining -= distance(p, route[k]);
        p = route[k++];
      }
      const q = route[k];
      mark.visible = !!q;
      if (!q) continue;
      const u = remaining / distance(p, q);
      mark.position.set(p.x + (q.x - p.x) * u, 0.091, p.z + (q.z - p.z) * u);
      remaining += 0.713;
    }
  }
  // 地标坐标也是离开室内时的落脚点。传送不建路线，也不推进游戏时钟。
  function teleport(pos, entity = null) {
    const landing = nav.clear(pos.x, pos.z) ? pos : nearbyFooting(pos, nav);
    if (!landing) return toast('这里暂时没有可以落脚的地方。');
    stop();
    state.x = landing.x;
    state.z = landing.z;
    player.position.set(state.x, 0.037, state.z);
    player.rotation.y = 0;
    camPos.copy(player.position);

    // 即使只从广场到码头，也要让同行者丢掉旧脚印，直接在身边落脚。
    const buddy = companion();
    if (buddy) residents[buddy.i].actor.root.userData.follow = null;
    if (play.petModel) play.petModel.root.userData.follow = null;
    if (entity) return interact(entity); // enterRoom 会保存刚更新的门外坐标。
    moveCam(0);
    moveTownBuddy(nav, player, residents, 0, false);
    showTags();
    save();
  }
  function travel(pos, entity = null) {
    if (entity) visit(entity);
    else go(pos, null, true);
    walkingTrip = route.length > 0 && distance(player.position, pos) * townUnit > 14;
  }
  function ride() {
    if (!walkingTrip || !route.length) return;
    let rest = 3.6 / townUnit;
    for (let i = route.length - 1; i >= 0; i--) {
      const start = i ? route[i - 1] : player.position,
        end = route[i],
        len = distance(start, end);
      if (rest >= len) {
        rest -= len;
        continue;
      }
      state.x = end.x + ((start.x - end.x) * rest) / len;
      state.z = end.z + ((start.z - end.z) * rest) / len;
      player.position.set(state.x, 0.037, state.z);
      camPos.copy(player.position);
      route = route.slice(i);
      save();
      break;
    }
    walkingTrip = false;
  }
  function meet(i) {
    travel(residents[i], residents[i]);
  }
  // 换档时复用街道网格，重新同步位置、居民日程和作物，清掉上一位玩家的操作。
  function restorePlayer() {
    stop();
    zoom = 1;
    speaker = null;
    wave = 0;
    pointer.inside = false;
    if (!nav.clear(state.x, state.z)) {
      // 原存档可能恰好贴着旧的碰撞边缘，先向旁边挪一小步。
      const start =
        nearbyFooting(state, nav) ??
        (Math.abs(state.x - farmCenter.x) < 10 && Math.abs(state.z - farmCenter.z) < 8
          ? farmCenter
          : newTown());
      state.x = start.x;
      state.z = start.z;
    }
    player.position.set(state.x, 0.037, state.z);
    camPos.copy(player.position);
    player.rotation.y = 0.017;
    syncResidents(state.minutes, true);
    for (const p of plots) p.stage = -1;
  }
  const labels = el('labels');
  labels.replaceChildren();
  for (const [i, e] of entities.entries()) {
    const tag = document.createElement('button');
    e.tag = tag;
    tag.hidden = true;
    tag.dataset.act = 'visit:' + i;
    tag.className = 'label ' + e.kind + (e.info ? ' g' + e.info.group : '');
    if (e.kind === 'npc')
      tag.innerHTML = '<i></i>' + e.info.name + ' <b>' + e.info.id + '</b><small></small>';
    if (e.kind === 'corner') tag.innerHTML = icon('pin', 15) + e.name;
    if (e.kind === 'house') tag.innerHTML = icon('house', 15) + ' 我的家';
    if (e.kind === 'neighbor' || e.kind === 'venue')
      tag.innerHTML = icon(e.kind === 'venue' ? districts[e.i].icon : 'house', 15) + e.name;
    if (e === bakery || e === lookout) tag.innerHTML = icon(e === bakery ? 'bread' : 'star', 16) + e.name;
    labels.appendChild(tag);
  }
  function updatePlants() {
    for (const p of plots) {
      const plot = state.plots[p.i],
        s = plotState(plot);
      if (p.stage !== s.stage) {
        const justRipened = p.stage > 0 && s.stage === 4;
        discard(p.mesh);
        p.mesh = plantMesh(plot, p, s.stage);
        root.add(p.mesh);
        p.stage = s.stage;
        p.h = s.stage === 4 ? 1.086 : s.stage >= 2 ? 0.761 : 0.432;
        p.tag.classList.toggle('ready', s.stage === 4);
        if (justRipened) {
          toast(crops[plot.crop].name + ' 成熟啦，去农场收获吧！');
          chime(784, 1047);
        }
      }
      const txt = !p.stage
        ? state.life.tilled[p.i]
          ? '已松土 · 播种'
          : field.tool === 1
            ? '松土'
            : '播种'
        : s.stage === 1
          ? '浇水'
          : s.stage === 4
            ? '收获'
            : s.left + ' 秒';
      if (p.text !== txt) {
        p.text = txt;
        p.tag.innerHTML = icon(s.stage === 1 ? 'water' : 'sprout', 16) + txt;
      }
    }
  }
  function resize() {
    const box = el('overlay').querySelector('.conversation');
    chatView = !!box && !!speaker;
    if (!chatView && speaker && !$('.gifting')) {
      speaker = null;
      syncResidents(state.minutes, true);
    }
    if (chatView) {
      // 以对话框上方的可见空间做双人构图，避免小屏幕上面板挡住角色。
      const space = Math.max(120, box.getBoundingClientRect().top);
      const height = Math.max(5.73, (3.19 * innerHeight) / space, (4.57 * innerHeight) / innerWidth);
      ortho(height, 0.5, (space / innerHeight) * 0.51 + 0.79 / height);
    } else ortho(Math.max(12.47, (10.38 * innerHeight) / innerWidth) * zoom, 0.5, 0.613);
    moveCam(1);
  }
  let arrival = -100,
    detailView = 0;
  function moveCam(dt) {
    const p = player.position;
    if (chatView) {
      const x = (speaker.x + p.x) * 0.5 * townUnit,
        z = (speaker.z + p.z) * 0.5 * townUnit;
      let yaw = Math.atan2(p.z - speaker.z, speaker.x - p.x);
      if (yaw > Math.PI / 2) yaw -= Math.PI;
      if (yaw < -Math.PI / 2) yaw += Math.PI;
      yaw = clamp(yaw + 0.206, -0.828, 0.828);
      camera.position.set(x + Math.sin(yaw) * 19.6, 11.3, z + Math.cos(yaw) * 19.6);
      camera.lookAt(x, 0, z);
    } else {
      const r = field.rest;
      const close = r && ['sit', 'visit', 'build'].includes(r.kind);
      detailView += (Number(!!close) - detailView) * (1 - Math.exp(-dt * 5));
      if (!dt || !el('overlay').hidden) detailView = 0;
      const intro = 1 - clamp((time - arrival) / 2.66, 0, 1);
      const reveal = intro * intro * (3 - 2 * intro);
      const aim = p.clone();
      if (close && r.e) {
        aim.z = r.e.cz + 0.63;
        aim.x = r.e.cx;
      }
      camPos.lerp(aim, 1 - Math.exp(-6.79 * dt));
      const district = Math.max(
        clamp((Math.abs(camPos.x) - 19) / 8, 0, 1),
        clamp((-27 - camPos.z) / 6, 0, 1)
      );
      const farmland = clamp((farmCenter.z + 11 - camPos.z) / 8, 0, 1) * (1 - district);
      const size = Math.max(
        12.47 + farmland * 2.054 + district * 2.92,
        ((10.38 + farmland * 6.87 + district * 3.57) * innerHeight) / innerWidth
      );
      const front = district * clamp((1.35 - camPos.z) / 3, 0, 1);
      ortho(
        (size + front * 0.934) * zoom * (1 - 0.364 * detailView + 0.49 * reveal),
        0.5,
        0.613 + farmland * 0.021 + front * 0.054
      );
      // 转弯时略微俯视，让玩家在屋顶上方保持可见。
      const bend = clamp(1 - Math.abs(camPos.z - (farmCenter.z + 8.3)) / 5.6, 0, 1) * (1 - district);
      camera.position.set(
        camPos.x * townUnit + 3 - farmland * 2 - reveal * 6.6,
        14.93 + farmland * 1.31 + bend * 3.8 + district * 2.55 - 5.49 * detailView + 3.25 * reveal,
        camPos.z * townUnit + 18
      );
      camera.lookAt(camPos.x * townUnit, 0, camPos.z * townUnit);
    }
    camera.updateMatrixWorld();
  }
  function stop(keepShift = false, arriving = false) {
    arrival = -100;
    if (!arriving) cancelField();
    walkingTrip = false;
    trail.visible = false;
    for (const k of keys) if (!keepShift || !k.startsWith('Shift')) keys.delete(k);
    target = null;
    route = [];
    map.cursor.visible = false;
  }
  function go(pos, e, follow = !!e) {
    stop(true);
    const pt = player.position;
    if (e && distance(pt, e) < e.range) {
      interact(e);
      return;
    }
    const end = {
      x: clamp(pos.x, townLimits.x1, townLimits.x2),
      z: clamp(pos.z, townLimits.z1, townLimits.z2),
    };
    route = nav.path(pt, end, follow);
    target = e;
    if (route.length) {
      const last = route[route.length - 1];
      map.cursor.position.set(last.x, 0.155, last.z);
      map.cursor.visible = true;
    } else {
      target = null;
      toast('这里走不过去，换个位置试试。');
    }
  }
  function visit(e) {
    if (!e) return;
    if (e.kind === 'farm' && busyPlot(e.i)) return;
    if (e.kind === 'house') go({ x: door.x, z: door.z + 1.071 }, e);
    else go(e, e);
  }
  function interact(e = near) {
    if (!e) {
      toast('靠近邻居、建筑入口或田地，再按 E 互动。');
      return;
    }
    stop(false, e.kind === 'farm');
    player.rotation.y = Math.atan2(e.x - player.position.x, e.z - player.position.z);
    if (e.kind === 'life') {
      openActivity(e.action);
      return;
    }
    if (e.kind === 'npc') {
      if (e.visit.inside === 'bakery') {
        enterRoom('bakery');
        home.serve('chat');
        return;
      }
      if (distance(e, player.position) * townUnit < 1.157) {
        for (const side of [1, -1]) {
          const x = player.position.x + (side * 1.377) / townUnit,
            z = player.position.z;
          if (nav.clear(x, z) && nav.straight(player.position, { x, z })) {
            e.x = x;
            e.z = z;
            break;
          }
        }
      }
      speaker = e;
      wave = 1;
      talk(e);
    }
    if (e.kind === 'corner') {
      const first = !state.stamps[e.i];
      state.stamps[e.i] = true;
      const count = state.stamps.filter(Boolean).length;
      toast(e.note + (first ? '  街角印章 ' + count + ' / ' + streetCorners.length : ''), 3400);
      if (e.key === 'show') chime(392, 494, 587, 784);
      else if (e.key === 'clock') chime(659, 523, 587, 392);
      else chime(659, 880);
      save();
      const build = projects.findIndex((pr) => pr.key === e.key);
      if (build >= 0) projectCard(build);
    }
    if (e.kind === 'neighbor') enterRoom('guest', e.i);
    if (e.kind === 'venue') enterRoom('venue', e.i);
    if (e.kind === 'house') enterRoom();
    if (e.kind === 'farm') startPlot(e.i);
    if (e.kind === 'leisure') useLeisure(e);
    if (e === bakery || e === lookout) enterRoom(e.kind);
  }
  // 拿着适用的农具时，单击与划过都选田块，避免路过的居民挡住作物。
  const pointer = { x: 0, y: 0, inside: false };
  let hovered = null;
  function pick(x, y) {
    const unit = (townUnit * innerHeight) / (camera.top - camera.bottom);
    const pos = groundPoint(x, y, townUnit);
    const plot =
      pos && plots.find((p) => Math.abs(p.x - pos.x) < 0.884 && Math.abs(p.z - pos.z - 0.135) < 0.878);
    if (plot && field.tool && seedable(plot.i, field.tool)) return plot;
    let picked = null,
      depth = -Infinity;
    for (const e of residents) {
      if (!e.actor.root.visible) continue;
      const a = project(e.x, 0, e.z),
        b = project(e.x, e.h - 0.09, e.z);
      if (
        Math.abs(a.x - x) < Math.max(17, (unit * 0.497) / townUnit) &&
        y < a.y + 6 &&
        y > b.y - 5 &&
        a.y > depth
      ) {
        picked = e;
        depth = a.y;
      }
    }
    if (picked) return picked;
    const keepsake = pickLittleObject(x, y, unit);
    if (keepsake) return keepsake;
    if (plot) return plot;
    const leisure = pickLeisure(x, y, unit);
    if (leisure) return leisure;
    // 对街角模型做射线拾取，空隙仍然可以点击行走。
    for (const c of corners) {
      const model = map.corners.models[c.i];
      if (!model.visible) continue;
      const a = project(c.x, 0, c.cz);
      if (
        Math.abs(x - a.x) < unit * (c.width / 2 + 0.69) &&
        y < a.y + unit * 1.2 &&
        y > a.y - unit * (c.h + 1.25) &&
        groundRay.intersectObject(model, true).length
      )
        return c;
    }
    if (pos && Math.abs(pos.x - 4) < 1.69 && pos.z >= 10.89 && pos.z <= 16.423) return lookout;
    for (const e of [...houses, ...venues]) {
      if (map.obscured.has(e.i + (e.kind === 'venue' ? houses.length : 0))) continue;
      const a = project(e.x - 0.24, 0, e.z);
      const h = (a.y - y) / unit,
        venue = e.kind === 'venue';
      if (
        h > 0.12 &&
        h < (venue ? (e.i === 3 ? 7.45 : 5.9) : 5.26) &&
        Math.abs(x - a.x + (venue ? 0 : Math.sin(addresses[e.i].yaw) * Math.min(3.28, h)) * unit) <
          unit * (venue ? 3.51 : 2.79)
      )
        return e;
    }
    const shop = project(4.85, 0, bakery.z);
    if (Math.abs(x - shop.x) < unit * 2.82 && y < shop.y + 0.286 * unit && y > shop.y - 5.312 * unit)
      return bakery;
    const d = entities[0],
      a = project(d.x - 0.36, 0, d.z);
    const up = (a.y - y) / unit,
      span = (x - a.x) / unit;
    if (
      up > -0.36 &&
      up < 5.1 &&
      Math.abs(span - up * 0.08) < Math.min(2.77, Math.max(0.584, (5.42 - up) * 2.16))
    )
      return d;
    return null;
  }
  function click(x, y) {
    const e = pick(x, y);
    if (e?.kind === 'keepsake') lifeActions.touchMoment(e.i);
    else if (e) visit(e);
    else {
      const pos = groundPoint(x, y, townUnit);
      if (pos) go(pos);
    }
  }
  function hover(x, y, inside) {
    pointer.x = x;
    pointer.y = y;
    pointer.inside = inside;
    showTags();
  }
  function move(dt, t) {
    const a = player.position;
    let dx = 0,
      dz = 0,
      speed = travelSpeed(keys) / townUnit;
    if (!el('overlay').hidden) return 0;
    const val = (key, key2) => (keys.has(key) || keys.has(key2) ? 1 : 0);
    const u = val('KeyD', 'ArrowRight') - val('KeyA', 'ArrowLeft'),
      v = val('KeyS', 'ArrowDown') - val('KeyW', 'ArrowUp');
    if (u || v) {
      arrival = -100;
      cancelField();
      walkingTrip = false;
      route = [];
      target = null;
      map.cursor.visible = false;
      dx = u + v / 6;
      dz = v - u / 6;
    } else if (target && distance(target, a) < (target.kind === 'farm' ? 0.758 : target.range * 0.742)) {
      interact(target);
      return 0;
    } else if (route.length) {
      const goal = route[0],
        d = distance(a, goal);
      dx = goal.x - a.x;
      dz = goal.z - a.z;
      speed = Math.min(speed, d / dt);
      if (d <= speed * dt + 0.000001) route.shift();
    } else if (map.cursor.visible) {
      map.cursor.visible = false;
      if (target && distance(a, target) <= target.range) interact(target);
      else if (target) toast('绕到正面再试试。');
      target = null;
    }
    if(Math.hypot(dx,dz)<.0001)return 0;
    const [x,z,rotation,moved]=nativeWalk(nav.id,a.x,a.z,player.rotation.y,dx,dz,speed,dt);
    a.x=x;a.z=z;player.rotation.y=rotation;
    state.x = a.x;
    state.z = a.z;
    if (t - prevSave > 1.147) {
      save();
      prevSave = t;
    }

    guideWalk(moved);
    if (moved < 0.00001 && route.length) stop();
    return (moved * townUnit) / dt;
  }
  function updateNPCs(t, dt) {
    const overlay = el('overlay');
    const paused = state.paused || (!overlay.hidden && !overlay.querySelector('.atlas,.handbook'));
    residents.forEach((e, i) => {
      const { actor, visit: v } = e;
      const chatting = chatView && e === speaker;
      actor.root.visible = !v.inside || chatting;
      if (!actor.root.visible) return;
      const d = distance(e, player.position);
      const speed =
        v.key === 'pal' ? v.speed * townUnit : paused ? 0 : (v.speed * townUnit * 24) / settings.dayMinutes;
      const step = e.gait(speed, dt);
      const hello = !v.moving && d < 2.8 && !chatView && Math.sin(t * 1.6 + i) > 0.426;
      if (chatting || hello)
        turn(actor.root, Math.atan2(player.position.x - e.x, player.position.z - e.z), dt * 0.6);
      else turn(actor.root, v.angle, dt * 0.78);
      actor.root.position.set(e.x, 0.032, e.z);
      actor.animate(t, step.amount, hello ? 0.832 : 0, step.phase);
      actor.head.rotation.x -= chatView ? 0.06 : 0.123;
      if (!chatting && !hello && !v.moving) actor.activity(v.gesture, t);
    });
  }
  function showTags() {
    const p = player.position;
    let closest = null;
    for (const e of entities)
      if (
        (!e.actor || (e.actor.root.visible && e.visit.key !== 'pal')) &&
        distance(e, p) < e.range &&
        (!closest || distance(e, p) / e.range < distance(closest, p) / closest.range)
      )
        closest = e;
    near = closest || nearSeat(p);
    const e =
      mode === 'town' && el('overlay').hidden && pointer.inside && !field.job
        ? pick(pointer.x, pointer.y)
        : null;
    if (hovered !== e) {
      if (hovered) hovered.tag.hidden = true;
      hovered = e;
      el('world').style.cursor = hovered ? 'pointer' : 'default';
    }
    const guided = !field.job && el('overlay').hidden ? guidePin.plotIndex : -1;
    markPlot(e?.kind === 'farm' ? e.i : (guided ?? -1));
    if (e) {
      const pos = project(e.cx ?? e.x, e.h, e.cz ?? e.z);
      const edge = e.kind === 'npc' ? Math.min(132, innerWidth / 2) : 78;
      e.tag.style.transform =
        'translate(' +
        Math.round(clamp(pos.x, edge, innerWidth - edge)) +
        'px,' +
        Math.round(clamp(pos.y, 65, innerHeight - 28)) +
        'px) translate(-50%,-100%)';
      e.tag.hidden = false;
    }
    if (walkingTrip && (!route.length || (route.length <= 3 && distance(route.at(-1), player.position) < 5)))
      walkingTrip = false;
    const msg = el('overlay').hidden
      ? walkingTrip
        ? '步行中'
        : near
          ? near.kind === 'leisure'
            ? near.name
            : near.kind === 'venue'
              ? '进入'
              : '互动'
          : ''
      : '';
    if (priorHint !== msg) {
      priorHint = msg;
      el('hint').innerHTML =
        walkingTrip && msg
          ? '<div class="walkingTrip"><span>' +
            icon('pin', 17) +
            ' 步行中</span><button data-act="ride">搭车到附近</button><button data-act="stopTrip" aria-label="停止步行">' +
            icon('close', 17) +
            '</button></div>'
          : msg
            ? '<button data-act="interact"><kbd>E</kbd>' + msg + '</button>'
            : '';
    }
  }
  function update(t, dt) {
    syncResidents();
    followResident(t);
    const mv = move(dt, t);
    if (mode !== 'town') return;
    const walking = gait(mv, dt);
    wave = Math.max(0, wave - dt);
    avatar.animate(t, walking.amount, Math.sin(wave * PI), walking.phase);
    avatar.head.rotation.x -= chatView ? 0.085 : 0.153;
    moveCam(dt);
    const me = project(player.position.x, (2.392 + Math.sin(t * 3.6) * 0.061) / townUnit, player.position.z);
    el('me').style.transform =
      'translate(' + Math.round(me.x) + 'px,' + Math.round(me.y) + 'px) translate(-50%,-50%) rotate(45deg)';
    moveTownBuddy(nav, player, residents, dt, chatView);
    updateNPCs(t, dt);
    if (chatView) {
      const m = camera.matrixWorld.elements,
        yaw = Math.atan2(m[8], m[10]);
      const dir = (speaker.x - state.x) * m[0] + (speaker.z - state.z) * m[2] > 0 ? 1 : -1;
      player.rotation.y = yaw + 0.957 * dir;
      speaker.actor.root.rotation.y = yaw - 0.957 * dir;
    }
    updatePlants();
    map.tick(t, state.x, state.z, chatView ? speaker : null);
    map.showOccupied(residents);
    showPath();
    // 进入屋后小路后，阴影相机平滑跟随至农场。
    const district = Math.max(clamp((Math.abs(state.x) - 12) / 9, 0, 1), clamp((-27 - state.z) / 5, 0, 1));
    const field = clamp((farmCenter.z + 14 - state.z) / 11, 0, 1) * (1 - district);
    sun.target.position.set(
      farmCenter.x * field + district * state.x,
      0,
      3 + (farmCenter.z - 3) * field + district * (state.z - 3)
    );
    sun.target.position.multiplyScalar(townUnit);
    sun.position.x = sun.target.position.x + clamp((daylight.hour - 12) * 3.384, -21, 21);
    sun.position.z = sun.target.position.z + 12;
    showTags();
  }
  function show() {
    priorHint = null;
    scene.add(root);
    scene.background = new T.Color('#a3dccc');
    scene.fog = new T.Fog('#c7ebe1', 29, 53);
    sunlight(0, 3, 25.5);
    sun.shadow.normalBias = 0.028;
    resize();
    updatePlants();
    showTags();
  }
  function magnify(n) {
    zoom = clamp(zoom + n, 0.725, 1.56);
    resize();
  }
  function replaceAvatar() {
    const a = makeActor(state.actor);
    a.root.scale.copy(player.scale);
    discard(avatar.body);
    while (player.children.length) discard(player.children[0]);
    player.add(...[...a.root.children], softLamp);
    // 保持用于寻路的根节点不变，换装后动作、表情和纪念照使用新模型。
    Object.assign(avatar, a, { root: player });
  }
  return {
    root,
    nav,
    avatar,
    player,
    entities,
    plots,
    scenery: map.scenery,
    welcomeView: () => {
      arrival = time;
      moveCam(0.016);
    },
    residents,
    houses,
    buildings: map.buildings,
    venues,
    corners,
    travel,
    teleport,
    ride,
    bakery,
    lookout,
    illuminate: (n) => {
      map.illuminate(n);
      softLamp.intensity = 2.598 * n;
    },
    keys,
    stop,
    visit,
    go,
    interact,
    update,
    updatePlants,
    resize,
    click,
    hover,
    magnify,
    replaceAvatar,
    restorePlayer,
    syncResidents,
    meet,
    show,
  };
}
