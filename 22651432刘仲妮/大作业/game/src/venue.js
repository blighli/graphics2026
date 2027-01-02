// 四个公共场所共用的室内控制器。每个交互点有实体模型、停步点、朝向和动作。
// 街道坐标仍保存在 state，室内坐标只在本次游览期间使用。
function makeVenue(index) {
  const root = group(scene),
    shell = group(root),
    actor = makeActor(state.actor),
    player = actor.root;
  const park = index === 3,
    d = districts[index],
    walls = [],
    stations = [],
    gait = walkingCycle();
  document.body.classList.add(['library', 'greenhouse', 'studio', 'park'][index]);
  player.scale.setScalar(park ? 0.81 : 0.92);
  player.position.set(0, 0.066, park ? 2.62 : 2.273);
  player.rotation.y = 0.352;
  root.add(player);
  const feet = shadow(root, 0, 0, 1.55, 1.077, 0.079);
  const marker = ring(root, unlit('#ffeeb9'), 0, 0.091, 0, 0.312, 0.038);
  marker.rotation.x = -PI / 2;
  marker.visible = false;
  const block = (x, z, w, depth) => walls.push({ x, z, w: w / 2, d: depth / 2 });
  function station(label, icon, x, z, fn, angle = PI) {
    const mesh = group(root);
    mesh.userData.station = stations.length;
    stations.push({ label, icon, x, z, fn, angle, mesh });
    return mesh;
  }
  const selected = () => Math.max(0, state.excursions[index]);
  function choices(label, caption) {
    const options = d.options
      .map((name, k) => {
        const checked = selected() === k;
        const bookmark = index === 0 && state.trips.read[k] ? '<small>已读</small>' : '';
        return `<button data-act="outing:${index}:${k}" aria-pressed="${checked}" class="${checked ? 'tripSelected' : ''}">${name}${bookmark}</button>`;
      })
      .join('');
    dialog(
      label,
      '<p>' + caption + '</p><div class="visitChoices">' + options + '</div>',
      'streetPanel',
      d.icon
    );
  }
  let route = [],
    target = null,
    near = null,
    hovered = null,
    elapsed = 0,
    wave = 0;
  const view = [libraryHall, flowerHall, artHall, festivalPark][index]({
    root,
    shell,
    actor,
    block,
    station,
    selected,
    choices,
    d,
  });
  const bounds = park
    ? { x1: -7.84, x2: 7.84, z1: -2.72, z2: 4.103 }
    : { x1: -6.798, x2: 6.854, z1: -3.45, z2: 3.839 };
  const nav = makeNavigation(walls, bounds);
  const riding = () => !!view.riding?.();
  fuse(shell);
  function controls() {
    if (riding()) {
      el('room-tools').innerHTML =
        '<div class="placebar"><button data-act="endRide">' + icon('arrow', 18) + '提前下车</button></div>';
    } else {
      placeControls(stations.map(({ icon, label }, i) => ['station:' + i, icon, label]));
      stations.forEach(
        (s, i) => (s.button = el('room-tools').querySelector('[data-act="station:' + i + '"]'))
      );
    }
  }
  controls();
  function reset() {
    route = [];
    target = null;
    marker.visible = false;
  }
  function choose(k) {
    if (!Number.isInteger(k) || !d.options[k] || !view.choose) return;
    closeDialog();
    const old = state.excursions[index];
    state.excursions[index] = k;
    view.choose(k, old);
    save();
    chime(494, 659, 784);
  }
  function endRide() {
    if (!riding()) return;
    view.endRide(false);
    play.keys.clear();
    controls();
    reset();
  }
  function perform(s) {
    reset();
    play.keys.clear();
    player.rotation.y = s.angle;
    wave = 0.723;
    hover(0, 0, false);
    s.fn();
    if (riding()) controls();
  }
  function approach(i) {
    if (riding()) return;
    const s = stations[i];
    if (!s) return;
    if (!el('overlay').hidden) closeDialog();
    if (distance(player.position, s) < 0.7) return perform(s);
    walk(s, s);
  }
  function walk(to, s = null) {
    reset();
    route = nav.path(player.position, to);
    target = s;
    if (!route.length || (s && distance(route.at(-1), s) > 0.1)) {
      reset();
      return toast('从过道绕一下吧。');
    }
    const end = route.at(-1);
    marker.position.set(end.x, 0.1, end.z);
    marker.visible = true;
  }
  function interact() {
    if (riding()) return endRide();
    if (near) perform(near);
    else toast('靠近物件按 E，或点下方按钮自动走过去。');
  }
  function move(dt) {
    if (!el('overlay').hidden) {
      reset();
      return 0;
    }
    if (riding()) return 0;
    const k = play.keys,
      p = player.position;
    const held = (a, b) => Number(k.has(a) || k.has(b));
    let dx = held('KeyD', 'ArrowRight') - held('KeyA', 'ArrowLeft'),
      dz = held('KeyS', 'ArrowDown') - held('KeyW', 'ArrowUp');
    let speed = travelSpeed(k, true);
    if (dx || dz) reset();
    else if (route.length) {
      const goal = route[0];
      dx = goal.x - p.x;
      dz = goal.z - p.z;
      const len = Math.hypot(dx, dz);
      if (len <= speed * dt + 0.0001) route.shift();
      speed = Math.min(speed, len / dt);
    } else if (target) {
      if (distance(target, p) < 0.32) perform(target);
      else reset();
      return 0;
    } else marker.visible = false;
    const length = Math.hypot(dx, dz);
    if (length < 0.0001) return 0;
    const a = (dx * speed * dt) / length,
      b = (dz * speed * dt) / length,
      px = p.x,
      pz = p.z;
    if (nav.clear(p.x + a, p.z + b)) {
      p.x += a;
      p.z += b;
    } else if (nav.clear(p.x + a, p.z)) p.x += a;
    else if (nav.clear(p.x, p.z + b)) p.z += b;
    turn(player, Math.atan2(dx, dz), dt);
    const moved = Math.hypot(p.x - px, p.z - pz);
    if (moved < 0.00001) reset();
    return moved / dt;
  }
  function pick(x, y) {
    groundRay.setFromCamera(new T.Vector2((2 * x) / innerWidth - 1, 1 - (2 * y) / innerHeight), camera);
    const hits = groundRay.intersectObjects(
      stations.map((s) => s.mesh),
      true
    );
    for (const hit of hits) {
      let o = hit.object;
      while (o && o.visible && o.userData.station == null) o = o.parent;
      if (o?.visible && o.userData.station != null) return o.userData.station;
    }
    return -1;
  }
  function hover(x, y, inside) {
    const next = inside && !riding() ? stations[pick(x, y)] : null;
    if (hovered) hovered.button.classList.remove('pointed');
    hovered = next;
    if (next) next.button.classList.add('pointed');
    el('world').style.cursor = next ? 'pointer' : 'default';
  }
  function click(x, y) {
    if (riding()) return;
    const i = pick(x, y);
    if (i >= 0) return approach(i);
    const p = groundPoint(x, y);
    if (p) walk({ x: clamp(p.x, bounds.x1, bounds.x2), z: clamp(p.z, bounds.z1, bounds.z2) });
  }
  // 设施运行时平滑移近乘客，手机竖屏下保持角色在画面中。
  const center = new T.Vector3(),
    look = new T.Vector3();
  let height, framing, tilt;
  function aim(dt = 0) {
    const travel = riding();
    const focus = travel ? view.focus() : player.position;
    const span = Math.max(0, (park ? 9.22 : 8.32) - (height * innerWidth) / innerHeight / 2);
    const ease = dt ? 1 - Math.exp(-dt * (travel ? 3.18 : 4.73)) : 1;
    const pony = travel && view.onHorse();
    if (travel) {
      const amount = innerWidth < innerHeight ? 0.849 : 0.684;
      look.set(
        pony ? 5.947 + (focus.x - 5.947) * 0.29 : focus.x * amount,
        pony ? 2.721 : 4.21 + (focus.y - 4.21) * 0.694,
        pony ? -1.067 : focus.z
      );
    } else look.set(clamp(focus.x, -span, span), park ? 3.559 : 2.248, 0);
    const zoomHeight = travel
      ? Math.max(pony ? 6.828 : 7.249, Math.min(10.613, (4.491 * innerHeight) / innerWidth))
      : height;
    center.lerp(look, ease);
    framing += (zoomHeight - framing) * ease;
    tilt += ((travel ? 3.34 : park ? 8.92 : 11.13) - tilt) * ease;
    ortho(framing, 0.5, 0.49);
    camera.position.set(center.x + (park ? 2.06 : 3.14), center.y + tilt, 21.24 + center.z);
    camera.lookAt(center);
    camera.updateMatrixWorld();
  }
  function resize() {
    const aspect = innerWidth / innerHeight;
    height = Math.max(
      park ? 14.91 : 12.688,
      Math.min(park ? 21.85 : 19.31, (park ? 19.04 : 17.335) / aspect)
    );
    framing = height;
    tilt = 0;
    aim();
  }
  function update(t, dt) {
    if (!el('overlay').hidden) dt = 0;
    elapsed += dt;
    const speed = move(dt),
      walk = gait(speed, dt),
      p = player.position;
    const wasRiding = riding();
    view.tick?.(elapsed, dt);
    if (wasRiding && !riding()) {
      play.keys.clear();
      controls();
    }
    wave = Math.max(0, wave - dt);
    actor.animate(
      elapsed,
      walk.amount,
      riding() ? Math.max(0, Math.sin(elapsed * 2.09)) * 0.79 : Math.sin((PI * wave) / 0.723) * 0.47,
      walk.phase,
      view.onHorse?.()
    );
    feet.visible = !riding();
    feet.position.set(p.x, 0.077, p.z);
    if (dt > 0) aim(dt);
    near = null;
    if (!riding())
      for (const s of stations) {
        if (distance(p, s) < 1.36 && (!near || distance(s, p) < distance(near, p))) near = s;
      }
    for (const s of stations) {
      s.button.classList.toggle('reachable', s === near);
      s.button.classList.toggle('walking', s === target);
    }
  }
  toast(d.name + ' · 点击场景里的物件，或用方向键走近按 E', 3700);
  return {
    root,
    actor,
    player,
    index,
    nav,
    stations,
    click,
    hover,
    update,
    resize,
    interact,
    approach,
    choose,
    riding,
    endRide,
    sky: () => view.sky?.(),
  };
}

// 木板、陶砖和玻璃房的石板地面都沿同一个切面收边。
function hallBase(g, kind) {
  const base = ['#754530', '#487c72', '#955635'][kind];
  box(g, base, 0, -0.371, 0, 15.58, 0.708, 8.986);
  box(g, '#f3b671', 0, -0.201, 0, 15.671, 0.106, 9.032);
  const colors = [
    ['#da975e', '#e4ab72', '#d29863', '#e2a666'],
    ['#d8ccb0', '#ede1bd', '#c3cdb2', '#d4d3af'],
    ['#f0c89b', '#e2ac7a', '#f3d3a1', '#e7b678'],
  ][kind];
  for (let j = 0; j < 12; j++)
    for (let i = 0; i < 20; i++) {
      const x = (i - 9.5) * 0.765,
        z = (j - 5.5) * 0.736;
      box(g, colors[(j * 7 + i * 11 + (kind ? 0 : j % 3)) % 4], x, -0.036, z, 0.754, 0.104, 0.723);
      if ((i === 0 || i === 19 || j === 11) && kind !== 0)
        box(g, base, x, 0.02, z, 0.175, 0.011, 0.175).rotation.y = PI / 4;
    }
  if (kind !== 1) {
    const paint = kind === 0 ? '#507b73' : '#ffe3b4';
    for (const side of [0, -1, 1]) {
      const wall = group(g, side * 7.62, 0, side ? 0 : -4.365),
        width = side ? 8.97 : 15.48,
        h = side > 0 ? 0.794 : 5.142;
      wall.rotation.y = (-side * PI) / 2;
      box(wall, paint, 0, h / 2, 0, width, h, 0.215);
      for (const [y, c] of [
        [0.091, base],
        [h - 0.247, '#e8b677'],
        [h, base],
      ])
        box(wall, c, 0, y, 0.07, width + 0.155, 0.181, 0.257);
      if (side <= 0)
        for (let j = -1; j <= 1; j++)
          box(wall, base, j * (width / 2 - 0.086), h / 2, 0.077, 0.184, h, 0.206);
    }
  }
}
function hallTable(g, x, z, w, d, y = 1.06) {
  const table = group(g, x, 0, z);
  for (const k of [-1, 1])
    for (const s of [-1, 1]) {
      box(table, '#925537', k * (w / 2 - 0.17), y / 2, s * (d / 2 - 0.158), 0.135, y, 0.141);
      box(table, '#ffcb76', k * (w / 2 - 0.17), 0.23, s * (d / 2 - 0.158), 0.139, 0.089, 0.148);
    }
  box(table, '#935334', 0, y - 0.189, 0, w - 0.114, 0.259, d - 0.098);
  box(table, '#ebaf66', 0, y - 0.063, 0, w, 0.126, d);
  return table;
}
function hallLamp(g, x, y, z, c, s = 1) {
  const lamp = group(g, x, y, z);
  lamp.scale.setScalar(s);
  tube(lamp, '#623f31', 0, 0.811, 0, 0.022, 0.022, 1.526);
  tube(lamp, '#f3b94e', 0, 0.309, 0, 0.091, 0.135, 0.238);
  tube(lamp, c, 0, 0.015, 0, 0.145, 0.491, 0.418, 10);
  tube(lamp, '#ffd576', 0, -0.202, 0, 0.481, 0.487, 0.047);
  ball(lamp, unlit('#fff2b6'), 0, -0.216, 0, 0.191, 0.21, 0.191, 1);
  glowSprite(lamp, '#ffe094', 0, -0.267, 0.12, 1.66, 0.63);
}
function roundCarpet(g, x, z, r, colors) {
  const mat = group(g, x, 0.028, z);
  for (let k = 0; k < colors.length; k++)
    tube(mat, colors[k], 0, 0.006 * k, 0, r - 0.116 * k, r - 0.116 * k, 0.01, 40);
  for (let k = 0; k < 26; k++) {
    const a = (TAU * k) / 26;
    box(
      mat,
      colors[1],
      (r - 0.264) * Math.sin(a),
      0.024,
      (r - 0.264) * Math.cos(a),
      0.118,
      0.009,
      0.103
    ).rotation.y = PI / 4 + a;
  }
}
