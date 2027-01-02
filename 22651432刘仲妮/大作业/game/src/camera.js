// 独立取景镜头。只读取三维场景，不拍 HUD、昵称或对话框。
let photoSession = null,
  photoProof = null;
function stopCamera() {
  const shot = photoSession;
  if (!shot) return;
  for (const [model, yaw] of shot.yaws) model.rotation.y = yaw;
  photoSession = null;
}
function photoWhere() {
  if (mode === 'room') return '我的家';
  if (mode === 'bakery') return '麦穗面包屋';
  if (mode === 'lookout') return '河畔观星台';
  if (mode === 'guest') return people[home.ownerIndex].name + '的家';
  if (mode === 'venue') return districts[home.index].name;
  let near = '小镇漫步',
    best = 8;
  for (const [name, , x, z] of destinations) {
    const d = distance(state, { x, z });
    if (d < best) {
      best = d;
      near = name;
    }
  }
  return near;
}
function startCamera() {
  if (mode === 'venue' && home.riding()) return toast('下车以后再来拍合影吧。');
  if (!el('overlay').hidden) closeDialog();
  play.stop();
  play.hover(0, 0, false);
  dialog(
    '拍张照',
    `<div class="frameCorners"></div><div class="finderBtns">
 ${lbtn('yaw:-1', '向左', 'lens')}${lbtn('yaw:1', '向右', 'lens')}
 ${lbtn('zoom:-1', '缩小', 'lens')}${lbtn('zoom:1', '放大', 'lens')}
 ${lbtn('pose', '姿势 · 挥手', 'lens')}${lbtn('shutter', icon('camera', 25) + ' 快门', 'shutter')}</div>`,
    'viewfinder',
    'camera'
  );
  const ctx = mode === 'town' ? play : home;
  photoSession = { yaw: 0, zoom: 1.34, pose: 1, cam: camera.clone(), yaws: new Map(), owner: state.life };
  photoProof = null;
  tickCompanions(time, 0);
  posePhoto(ctx, time);
  teach('photo', '取景 · 1/2', '调整角度和远近，选好姿势后点「快门」。', '[data-act="life:shutter"]');
}
function photoView() {
  const s = photoSession;
  if (!s || !inGame() || s.owner !== state.life) return null;
  const c = s.cam,
    ctx = mode === 'town' ? play : home;
  const focusPoint = (ctx.actor || ctx.avatar).root.getWorldPosition(new T.Vector3());
  focusPoint.y += 1.05;
  const offset = camera.position.clone().sub(focusPoint);
  offset.applyAxisAngle(UP, s.yaw);
  c.position.copy(focusPoint).add(offset);
  c.lookAt(focusPoint);
  c.left = -(camera.right - camera.left) * 0.5;
  c.right = -c.left;
  c.top = (camera.top - camera.bottom) * 0.5;
  c.bottom = -c.top;
  c.zoom = s.zoom;
  c.updateProjectionMatrix();
  c.updateMatrixWorld();
  return c;
}
function posePhoto(ctx, t) {
  if (!photoSession) return;
  const b = companion(),
    others = [
      ctx.actor || ctx.avatar,
      ctx.palModel,
      ctx.host,
      mode === 'town' && b ? play.residents[b.i].actor : null,
    ];
  const cam = photoView();
  if (!cam) return;
  const yaw = Math.atan2(cam.matrixWorld.elements[8], cam.matrixWorld.elements[10]);
  others.forEach((a, i) => {
    if (!a?.root.visible) return;
    if (!photoSession.yaws.has(a.root)) photoSession.yaws.set(a.root, a.root.rotation.y);
    a.root.rotation.y = yaw + (i ? -0.23 : 0.18);
    const pose = photoSession.pose;
    a.animate(t, 0, pose === 1 ? 0.97 : 0);
    if (pose === 2) a.head.rotation.z = i ? -0.21 : 0.21;
  });
  if (ctx.petModel) ctx.petModel.root.rotation.y = yaw;
}
function shutter() {
  const s = photoSession;
  if (!s) return;
  const ctx = mode === 'town' ? play : home;
  tickCompanions(time, 0);
  posePhoto(ctx, time);
  renderer.render(scene, photoView());
  const who =
    getVisitor() >= 0
      ? getVisitor()
      : (companion()?.i ?? (mode === 'guest' && home.host.root.visible ? home.ownerIndex : null));
  const day = today();
  const caption =
    '第 ' +
    day.day +
    ' 天 · ' +
    photoWhere() +
    ' · ' +
    weatherNames[day.weather] +
    (who != null ? ' · 和' + people[who].name : '') +
    (state.life.pet ? ' · ' + state.life.pet.name : '');
  previewPrint(caption, who);
}
// 故事结束时拍一帧无界面的合影。横屏和竖屏都保留三比二的横向构图。
function momentPhoto() {
  const s = momentView;
  if (!s || s.choice == null || !state.life.moments[s.q.i]) return;
  const group = s.folks.filter((i) => i >= 0),
    day = today();
  const names = group.map((i) => people[i].name).join('、');
  const caption =
    '第 ' +
    day.day +
    ' 天 · ' +
    moments[s.q.i].title +
    ' · 和' +
    names +
    (state.life.pet ? '、' + state.life.pet.name : '');
  const who = companion()?.i ?? group.find((i) => relation(people[i]).friend);
  updateMomentArt(time);
  drawWorld(true);
  previewPrint(caption, who, true);
}
function previewPrint(caption, who, postcard = false) {
  const c = document.createElement('canvas'),
    src = renderer.domElement,
    w = postcard ? Math.min(src.width, src.height * 1.5) : src.width,
    h = postcard ? w / 1.5 : src.height,
    scale = Math.min(1, 760 / Math.max(w, h));
  c.width = Math.round(w * scale);
  c.height = Math.round(h * scale);
  const pen = c.getContext('2d');
  pen.fillStyle = '#a5d9f3';
  pen.fillRect(0, 0, c.width, c.height);
  pen.drawImage(src, (src.width - w) / 2, (src.height - h) / 2, w, h, 0, 0, c.width, c.height);
  let url = c.toDataURL('image/jpeg', 0.83);
  for (let quality = 0.74; url.length > 119000 && quality >= 0.24; quality -= 0.1)
    url = c.toDataURL('image/jpeg', quality);
  if (url.length >= 130000) return toast('这张照片太大了，请换个角度再试。');
  photoProof = { src: url, caption, who, owner: state.life };
  desk(
    '这张喜欢吗？',
    `<figure class="print"><img src="${url}" alt="游戏场景照片"><figcaption>${escapeLife(caption)}</figcaption></figure>
 <div class="lifeRow">${lbtn('keep', '收入相册')}${postcard ? lbtn('album', '看看相册', 'sub') : lbtn('snap', '再拍一次', 'sub')}<a class="lbtn sub" download="十六小镇.jpg" href="${url}">下载照片</a></div>
 <p class="note">每个存档最多 10 张。满了会提示你先整理照片。</p>`,
    'camera'
  );
  if (!postcard)
    teach(
      'photo',
      '留住这一刻 · 2/2',
      '喜欢就点「收入相册」。下载照片只会把它存到设备上。',
      '[data-act="life:keep"]'
    );
}
function keepPhoto() {
  const l = state.life,
    p = photoProof;
  if (!p || l !== p.owner) return;
  if (l.photos.length >= 10)
    return desk(
      '相册装满啦',
      '<p>请先下载或移除一张旧照片。整理后可保存这次拍摄的照片。</p>' + lbtn('album', '整理相册'),
      'camera'
    );
  l.photos.push({ src: p.src, caption: p.caption });
  if (!save(true)) {
    l.photos.pop();
    return;
  }
  learn(l.guide, 'photo');
  const newGoals = [
    p.who != null,
    !!l.pet,
    daylight.night > 0.62,
    today().feast && photoWhere() === '喷泉广场',
  ];
  newGoals.forEach((hit, i) => {
    if (hit && !l.photoGoals[i]) {
      l.photoGoals[i] = 1;
      l.leaves += 2;
    }
  });
  if (p.who != null && p.who === companion()?.i) sharedMoment('photo');
  noteLife('拍下了「' + p.caption + '」。');
  photoProof = null;
  save();
  album();
}
function album() {
  const l = state.life;
  const list = l.photos
    .map(
      (p, i) =>
        `<button class="photoItem" data-act="life:picture:${i}"><img src="${p.src}" alt="第 ${i + 1} 张照片"><small>${l.frame === i ? '★ ' : ''}${escapeLife(p.caption)}</small></button>`
    )
    .reverse()
    .join('');
  desk(
    '回忆相册 · ' + l.photos.length + ' / 10',
    `<div class="lifeRow">${lifeBack()}${lbtn('snap', '拍张照')}${photoProof?.owner === l && l.photos.length < 10 ? lbtn('keep', '保存待收照片', 'sunny') : ''}</div><p class="note">摄影心愿 · 每项首次完成奖励 2 叶币</p>
 <div class="photoGoals">${['朋友合影', '宠物入镜', '夜色', '节日广场'].map((n, i) => `<span>${l.photoGoals[i] ? '✓ ' : '○ '}${n}</span>`).join('')}</div>
 <div class="albumGrid">${list}</div>${list ? '' : '<p class="letterNote">你的第一张小镇照片会放在这里。按 P 打开相机，试试和朋友一起挥手。</p>'}`,
    'camera'
  );
}
function photoDetail(i) {
  const l = state.life,
    p = l.photos[i];
  if (!p) return;
  desk(
    '旧日留影',
    `<figure class="print"><img src="${p.src}" alt="留影"><figcaption>${escapeLife(p.caption)}</figcaption></figure>
 <div class="lifeRow">${lifeBack('album', '相册')}${lbtn('frame:' + i, l.frame === +i ? '取下照片' : '挂到家里')}<a class="lbtn sub" download="十六小镇-${+i + 1}.jpg" href="${p.src}">下载</a>${lbtn('drop:' + i, '移除', 'sub')}</div>`,
    'camera'
  );
}
function wallPhoto() {
  if (mode !== 'room') return;
  const p = state.life.photos[state.life.frame];
  if (home.picture === p) return;
  discard(home.wallPrint);
  home.picture = p;
  home.mantel.visible = !p;
  home.wallClock.position.x = p ? 0.56 : 0;
  if (!p) return;
  const stand = (home.wallPrint = group(home.root, 0.23, 2.92, -3.303));
  const w = 1.84,
    h = 1.25;
  box(stand, '#925334', 0, 0, 0, w + 0.2, h + 0.21, 0.08);
  box(stand, '#fff6da', 0, 0, 0.05, w + 0.11, h + 0.12, 0.02);
  mountPrint(stand, p, w, h);
}
function mountPrint(stand, p, w, h) {
  const image = new Image();
  image.onload = () => {
    if (!stand.parent) return;
    const tex = new T.Texture(image);
    tex.needsUpdate = true;
    tex.colorSpace = T.SRGBColorSpace;
    const mat = new T.MeshBasicMaterial({ map: tex });
    mat.userData.own = mat.userData.ownMap = true;
    const ratio = Math.min(w / image.width, h / image.height);
    const geo = new T.PlaneGeometry(image.width * ratio, image.height * ratio);
    geo.userData.baked = true;
    const plane = new T.Mesh(geo, mat);
    plane.position.z = 0.067;
    stand.add(plane);
  };
  image.src = p.src;
}
Object.assign(lifeActions, {
  snap: startCamera,
  album,
  keep: keepPhoto,
  shutter,
  momentPhoto,
  picture: photoDetail,
  zoom: (n) => {
    if (photoSession) photoSession.zoom = clamp(photoSession.zoom + 0.24 * n, 0.78, 2.76);
  },
  yaw: (n) => {
    if (photoSession) photoSession.yaw = clamp(photoSession.yaw + n * 0.14, -0.78, 0.78);
  },
  pose: () => {
    const s = photoSession;
    if (!s) return;
    s.pose = (s.pose + 1) % 3;
    $('[data-act="life:pose"]').textContent = '姿势 · ' + ['站好', '挥手', '歪头'][s.pose];
  },
  frame: (i) => {
    const l = state.life;
    l.frame = l.frame === +i ? -1 : +i;
    save();
    wallPhoto();
    photoDetail(i);
  },
  drop: (i) =>
    desk(
      '移除照片？',
      '<p>移除后无法恢复，想保留的话可以先下载。</p><div class="lifeRow">' +
        lbtn('picture:' + i, '取消', 'sub') +
        lbtn('erase:' + i, '确认移除') +
        '</div>',
      'camera'
    ),
  erase: (i) => {
    const l = state.life;
    l.photos.splice(+i, 1);
    if (l.frame === +i) l.frame = -1;
    else if (l.frame > +i) l.frame--;
    save();
    wallPhoto();
    album();
  },
});
