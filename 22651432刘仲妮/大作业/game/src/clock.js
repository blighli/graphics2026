// 存档依然保留镇内分钟（含小数），只在整点更新读数，环境光独立渐变。
const minutesPerDay = 24 * 60;
function townMinutes(seconds, dayMinutes = settings.dayMinutes) {
  return (seconds * 24) / dayMinutes;
}
function wholeHour(minutes) {
  return Math.floor(minutes / 60) % 24;
}
const townTimes = [
  ['清晨', 360],
  ['正午', 720],
  ['黄昏', 1080],
  ['夜晚', 1260],
];
const daylight = { hour: 9, day: 1, light: 1, orange: 0, night: 0 };
let lastLighting = '',
  lastClock = '',
  lastClockSave = 0;
const blend=(x,a,b)=>{const q=clamp((x-a)/(b-a),0,1);return q*q*(3-2*q);};
function climate(minutes) {
  const [hour,day,light,night,orange]=nativeDay(minutes);
  return {hour,day,light,night,orange};
}
function clockText(value) {
  return String(wholeHour(value)).padStart(2, '0') + ':00';
}
function timeMenu() {
  dialog(
    '小镇时钟',
    `<div class="bigclock">${clockText(state.minutes)}</div><p>第 ${daylight.day} 天　·　一天 ${settings.dayMinutes} 分钟，仅显示整点</p>
 ${calendarLine()}<div class="mapdest">${townTimes.map(([name, m], i) => choice('skip:' + i, name, clockText(m))).join('')}</div>
 <p class="note">点击时段快进到下一次对应时刻。作物依照实际秒数生长。${companion() || getVisitor() >= 0 ? '过了 21 点朋友会回家。' : ''}</p>${choice('pauseclock', state.paused ? '继续走时' : '停在此刻')}`,
    'clockdialog',
    'sun'
  );
}
function nextTime(minutes,slot){return nativeSkip(minutes,slot);}
function skipTime(i) {
  state.minutes = nextTime(state.minutes, i);
  closeDialog();
  updateTime(0, true);
  save();
  chime(392, 523, 659);
}
const skyBase = new T.Color(),
  skyGold = new T.Color();
function tint(target, day, night, sunset) {
  target.set(day).lerp(skyBase.set(night), daylight.night).lerp(skyGold.set(sunset), daylight.orange);
}
function updateTime(dt = 0, force = false) {
  if (!inGame()) return;
  const overlay = el('overlay');
  const live = !overlay.hidden && overlay.querySelector('.atlas,.handbook');
  if (!state.paused && !document.hidden && (overlay.hidden || live)) state.minutes += townMinutes(dt);
  if (typeof syncLifeClock === 'function') syncLifeClock();
  play?.syncResidents(state.minutes, force);
  if (live) refreshScheduleView(force);
  const key = mode + '-' + Math.floor(state.minutes);
  if (!force && key === lastLighting) return;
  lastLighting = key;
  Object.assign(daylight, climate(state.minutes));
  const { hour: h, light, night, orange, day } = daylight;
  const outdoor = mode === 'town' || mode === 'lookout';
  const readout = Math.floor(state.minutes / 60) + '-' + state.paused;
  if (lastClock !== readout) {
    lastClock = readout;
    const hour = wholeHour(state.minutes);
    const dark = hour < 6 || hour >= 19;
    el('clock').classList.toggle('night', dark);
    el('clock').innerHTML =
      `${icon(dark ? 'moon' : 'sun', 25)}<span>第 ${day} 天</span><strong>${clockText(state.minutes)}</strong>${state.paused ? '<b>Ⅱ</b>' : ''}`;
  }
  if (outdoor) {
    tint(hem.color, '#fffcf6', '#8ba9fc', '#ffd4ae');
    tint(hem.groundColor, '#ffe6e1', '#9581be', '#ebb0a5');
    tint(sun.color, '#fff1d3', '#91b5ff', '#ff9954');
    tint(back.color, '#fff4d5', '#878ffe', '#ffbd72');
    hem.intensity = 1.349 + 0.481 * light + 0.09 * orange;
    sun.intensity = 0.694 + 0.936 * light + 0.66 * orange;
    back.intensity = 0.532 + 0.402 * light;
    const weather = townDate(state.minutes).weather;
    if (weather) {
      sun.intensity *= weather === 1 ? 0.79 : 0.51;
      hem.color.lerp(skyBase.set('#b1d7f8'), 0.34);
    }
    const offset = (h - 12) * 3.384;
    if (mode === 'town') {
      sun.position.set(
        sun.target.position.x + clamp(offset, -21, 21),
        25 - 11 * orange,
        sun.target.position.z + 12
      );
      tint(scene.fog.color, '#c7ebe1', '#3b4984', '#fad3bd');
      play.illuminate(night);
    } else {
      sun.position.set(-9, 19, 12);
      home?.sky?.();
    }
  } else {
    // 入夜后室内使用偏暖的灯光，保持换装和家具颜色可辨。
    document.body.style.setProperty('--shade', (night * 0.79).toFixed(3));
    hem.color.set('#fffaf1');
    hem.groundColor.set('#ffdfc7');
    sun.color.set('#ffecd4');
    back.color.set('#fff2db');
    hem.intensity = 2.12 - 0.209 * night;
    sun.intensity = 1.64 - 0.119 * night;
    back.intensity = 0.89;
    home?.sky?.();
  }
  if (Math.abs(state.minutes - lastClockSave) >= townMinutes(15)) {
    lastClockSave = state.minutes;
    save();
  }
}
function normalLight() {
  hem.color.set('#fffcf6');
  hem.groundColor.set('#ffe6e1');
  sun.color.set('#fff1d3');
  back.color.set('#fff4d5');
}
function unlit(c) {
  const mat = new T.MeshBasicMaterial({ color: c, side: T.DoubleSide });
  mat.userData.own = true;
  return mat;
}
function glowMap() {
  const c = document.createElement('canvas');
  c.width = c.height = 96;
  const cx = c.getContext('2d'),
    f = cx.createRadialGradient(48, 48, 2, 48, 48, 48);
  f.addColorStop(0, '#fff');
  f.addColorStop(0.33, '#ffffff8a');
  f.addColorStop(1, '#ffffff00');
  cx.fillStyle = f;
  cx.fillRect(0, 0, 96, 96);
  return new T.CanvasTexture(c);
}
// 街灯和观星台共用这一张光晕贴图，首次建立街道时创建。
let lightMap;
function nightLights(root, lamps, obscured) {
  lightMap ??= glowMap();
  const g = group(root),
    warm = new T.MeshBasicMaterial({ color: '#ffd581', transparent: true, depthWrite: false }),
    halo = new T.SpriteMaterial({
      map: lightMap,
      color: '#ffbd68',
      transparent: true,
      depthWrite: false,
      blending: T.AdditiveBlending,
    }),
    floor = new T.MeshBasicMaterial({
      map: lightMap,
      color: '#ffb851',
      transparent: true,
      depthWrite: false,
      blending: T.AdditiveBlending,
    });
  function pool(x, z, s, parent = g) {
    const o = solid(
      parent,
      geom('s', () => new T.PlaneGeometry()),
      floor,
      x,
      0.044,
      z,
      s,
      s
    );
    o.rotation.x = -PI / 2;
    o.castShadow = false;
  }
  function shine(o, x, y, z, size) {
    const sprite = new T.Sprite(halo);
    sprite.position.set(x, y, z);
    sprite.scale.setScalar(size);
    o.add(sprite);
  }
  for (const o of lamps) {
    const lit = tube(o, warm, 0, 2.665, 0, 0.244, 0.19, 0.546, 6);
    lit.castShadow = false;
    shine(o, 0, 2.695, 0.232, 1.911);
    pool(o.position.x, o.position.z, 4.287);
  }
  const windows = [];
  for (const [x, z, id] of [
    [door.x, door.z - 2.32],
    [-15.82, -9.14],
    [5, -7.76],
    [11.56, -10.078],
    [18, -7.153],
    ...addresses.map((a, i) => [0, 0, i]),
  ]) {
    let house = g;
    if (id != null) {
      const a = addresses[id];
      house = windows[id] = group(g, a.centerX, 0, a.centerZ);
      house.rotation.y = a.yaw;
    }
    for (const s of [-1, 1]) {
      const xx = x + 1.679 * s;
      for (const side of [-1, 1])
        for (const row of [-1, 1]) {
          box(
            house,
            warm,
            xx + side * 0.229,
            1.698 + row * 0.25,
            z + 2.466,
            0.374,
            0.423,
            0.009
          ).castShadow = false;
        }
      shine(house, xx, 1.778, z + 2.714, 2.055);
    }
    disc(house, warm, x, 1.956, z + 2.603, 0.248, 0.024, 16).castShadow = false;
    disc(house, warm, x, 3.518, z + 2.477, 0.34, 0.011, 18).castShadow = false;
    if (id != null) pool(0, 3.36, 3.292, house);
    else pool(x, z + 3.41, 3.292);
  }
  shine(g, 5, 2.51, 2.28, 1.623);
  function illuminate(n) {
    const k = blend(n, 0.34, 0.87);
    g.visible = k > 0.008;
    warm.opacity = 0.993 * k;
    halo.opacity = 0.733 * k;
    floor.opacity = 0.352 * k;
  }
  // 窗灯在屋主回家时点亮。屋顶被镜头淡化时同步隐藏灯影。
  function showOccupied(residents) {
    if (g.visible)
      windows.forEach((o, i) => {
        o.visible = !obscured.has(i) && residents[i].visit.inside === 'home';
      });
  }
  return { illuminate, showOccupied };
}
