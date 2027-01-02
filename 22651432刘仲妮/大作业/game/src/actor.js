// 角色由可独立运动的头、躯干、双腿和双臂组成。同一套模型同时用于登记页与游戏。
function makeActor(config) {
  const { gender } = config,
    spec = person[config.id],
    id = spec.id;
  const customCut = config.hair === wardrobe.hair.signature,
    customSuit = config.outfit === wardrobe.outfit.signature;
  const [deep, main, light, pale, , , accent] = spec.colors,
    tag = spec.detail;
  const skin = '#ffcc9f',
    blush = '#f49079',
    cream = '#fff3d7',
    gold = '#ffca59';
  const root = group(),
    body = group(root),
    head = group(body, 0, 1.735, 0.005),
    torso = group(body),
    face = group(head),
    eyes = group(head);
  let prop = null;
  const arms = [],
    legs = [];
  shadow(root, 0, 0, 1.36, 0.89, 0.025);
  // 脸颊的下半圈略宽，留出额前发束的空间。
  loft(
    face,
    skin,
    [
      [-0.47, 0.09, 0.115, 0, 0.055],
      [-0.43, 0.255, 0.26, 0, 0.055],
      [-0.335, 0.434, 0.387, 0, 0.038],
      [-0.19, 0.538, 0.476, 0, 0.02],
      [0.032, 0.561, 0.492, 0, 0.01],
      [0.24, 0.532, 0.451],
      [0.42, 0.38, 0.34],
      [0.5, 0.12, 0.1],
    ],
    20
  );
  for (const s of [-1, 1]) {
    ball(face, skin, 0.538 * s, -0.122, 0, 0.09, 0.12, 0.084, 1);
    ball(face, blush, 0.563 * s, -0.13, 0.058, 0.039, 0.063, 0.035, 1);
    const cheek = group(face, s * 0.351, -0.212, 0.372);
    cheek.rotation.y = 0.67 * s;
    ball(cheek, blush, 0, 0, 0.008, 0.078, 0.039, 0.014, 1);
    for (let k = -1; k <= 1; k++)
      ball(cheek, '#ffbe95', k * 0.032, 0.005 * (k % 2), 0.02, 0.007, 0.013, 0.006, 0, -0.3);
    if (!gender) ball(face, gold, 0.56 * s, -0.222, 0.04, 0.032, 0.047, 0.031, 1);
  }
  ball(face, '#f5ac83', 0, -0.192, 0.495, 0.026, 0.023, 0.018, 1);
  const { lip, tilt, mood } = expression(head, face, eyes, spec, gender);
  let response = 0;
  buildHair(face, spec, gender, config.hair);
  // 识别配饰独立于预设，换装后照样保留。
  personalityMark(face, spec, gender, customCut, config.hair);
  const clip = group(face, -0.477, 0.209, 0.396);
  clip.rotation.set(-0.22, -0.59, 0.14);
  if (tag === 'daisy' || tag === 'laurel' || tag === 'leaf') {
    for (const s of [-1, 1]) ball(clip, light, s * 0.086, s * 0.115, 0.018, 0.056, 0.136, 0.032, 0, -0.8);
    if (tag === 'daisy') {
      petal(clip, cream, 0, 0, 0.056, 0.126, 7);
      petal(clip, '#fffbee', -0.114, -0.134, 0.033, 0.071, 6);
    } else if (tag === 'leaf') ball(clip, gold, 0.05, 0, 0.07, 0.053, 0.14, 0.035, 0, -0.6);
    else
      for (let j = 0; j < 4; j++)
        ball(clip, gold, j * 0.063 - 0.056, 0.06 * j - 0.05, 0.072, 0.032, 0.081, 0.028, 0, 0.31);
  }
  if (tag === 'star') {
    star(clip, gold, 0, 0, 0.06, 0.155);
    star(clip, cream, 0.16, 0.112, 0.035, 0.078);
  }
  if (tag === 'round' || tag === 'square') {
    for (const s of [-1, 1]) {
      const frame = group(face, 0.218 * s, -0.12, 0.519);
      frame.rotation.y = s * 0.26;
      if (tag === 'round') ring(frame, '#463744', 0, 0, 0, 0.151, 0.014);
      else
        for (const k of [-1, 1]) {
          box(frame, '#373748', 0, k * 0.104, 0, 0.299, 0.023, 0.019);
          box(frame, '#373748', k * 0.147, 0, 0, 0.021, 0.217, 0.019);
        }
      rod(face, '#453647', [s * 0.354, -0.08, 0.482], [s * 0.559, -0.06, 0.092], 0.011);
    }
    box(face, '#42374b', 0, -0.103, 0.557, 0.145, 0.023, 0.025);
  }
  if (tag === 'bow' || tag === 'heart') {
    for (const s of [-1, 1])
      ball(
        clip,
        tag === 'bow' ? accent : '#ff8390',
        s * 0.066,
        0,
        0.035,
        0.092,
        0.122,
        0.054,
        1,
        tag === 'bow' ? s * 0.72 : -s * 0.56
      );
    ball(clip, gold, 0, -0.02, 0.089, 0.045);
  }
  if (tag === 'diamond' || tag === 'crest' || tag === 'bolt') {
    if (tag === 'diamond') box(clip, gold, 0, 0, 0.077, 0.171, 0.171, 0.041, 0.785);
    else if (tag === 'crest')
      for (let j = -1; j <= 1; j++)
        box(clip, gold, j * 0.071, 0, 0.048, 0.041, 0.222 - 0.06 * Math.abs(j), 0.039, -0.27);
    else {
      box(clip, gold, -0.012, 0.065, 0.035, 0.095, 0.19, 0.03, -0.5);
      box(clip, cream, 0.03, -0.042, 0.039, 0.065, 0.159, 0.031, -0.53);
    }
  }
  if (tag === 'goggle') {
    const band = tube(face, accent, 0, 0.301, 0, 0.637, 0.657, 0.115, 18);
    const extra = config.hair === 26 ? 0.132 : config.hair >= 10 ? 0.099 : 0;
    band.scale.z += extra;
    band.scale.x += extra * 0.45;
    band.scale.z *= 0.96;
    for (const s of [-1, 1]) {
      disc(face, deep, s * 0.15, 0.328, 0.57 + extra, 0.126, 0.092);
      disc(face, '#8bcdd2', s * 0.15, 0.328, 0.628 + extra, 0.097, 0.025);
    }
  }
  if (tag === 'note') {
    ball(clip, gold, -0.039, -0.061, 0.068, 0.079, 0.06, 0.03, 1);
    box(clip, gold, 0.022, 0.042, 0.07, 0.037, 0.183, 0.038);
    box(clip, gold, 0.085, 0.132, 0.07, 0.157, 0.052, 0.044);
  }
  const suit = dressActor(torso, spec, gender, config.outfit, skin);
  fuse(face);
  fuse(eyes);
  fuse(torso);
  for (const s of [-1, 1]) {
    const arm = group(body, s * 0.278, 1.096, 0);
    arms.push(arm);
    arm.rotation.z = s * 0.228;
    suit.sleeve(arm, s);
    ball(arm, skin, 0, -0.484, 0.011, 0.087, 0.108, 0.095, 1);
    ball(arm, skin, -s * 0.052, -0.478, 0.072, 0.047, 0.055, 0.043);
    const leg = group(root, s * 0.139, 0.559, 0);
    legs.push(leg);
    suit.leg(leg, s);
    fuse(arm);
    if (s < 0 && customSuit) {
      prop = group(arm);
      handProp(prop, id);
      fuse(prop);
    }
    fuse(leg);
  }
  const phase = people.indexOf(spec) * 0.472;
  const lively = id.startsWith('E') ? 1 : 0.64;
  function react(t) {
    response = t + 1.397;
  }
  function animate(t, walk = 0, wave = 0, phaseStep = t * 6.2, onHorse = false) {
    body.rotation.set(0, 0, 0);
    body.position.z = 0;
    body.position.x = 0;
    if (prop) prop.visible = true;
    const p = nativePose(t,walk,wave,phaseStep,onHorse,response,lively,phase,tilt,
                         suit.spread,suit.stride,customSuit && id!=='INFP');
    lip.scale.y=p[0];lip.position.y=p[1];
    body.rotation.x=p[2];body.rotation.y=p[3];body.position.y=p[4];
    head.rotation.set(p[5],p[6],p[7]);
    eyes.scale.y=p[8];eyes.position.y=p[9];
    for(let i=0;i<2;i++){
      const j=10+5*i;
      arms[i].rotation.x=p[j];arms[i].rotation.z=p[j+1];
      legs[i].rotation.x=p[j+2];legs[i].rotation.z=p[j+3];legs[i].position.y=p[j+4];
    }
  }
  // 停在各自的活动点时，视线和手势与手上的专属道具配合。
  function activity(kind, t) {
    const beat = t * 2.48 + phase,
      s = Math.sin(beat);
    if (kind === 'read' || kind === 'write') {
      head.rotation.x += 0.32;
      head.rotation.y += s * 0.103;
      arms[0].rotation.x -= 0.69;
      arms[1].rotation.x -= 0.867 + (kind === 'write' ? Math.sin(beat * 3) * 0.21 : 0);
    } else if (kind === 'music') {
      body.position.y += 0.066 * (1 + s);
      head.rotation.z += s * 0.124;
      arms[0].rotation.x -= 0.85;
      arms[1].rotation.z += 0.65 + 0.42 * Math.cos(beat * 2);
    } else if (kind === 'tend' || kind === 'work') {
      head.rotation.x += 0.36 + s * 0.07;
      arms[1].rotation.x -= 0.88 + 0.42 * s;
      arms[0].rotation.x -= 0.584;
      body.position.y -= 0.076 * (1 - s);
    } else if (kind === 'skate') {
      arms[0].rotation.z -= 0.62;
      arms[1].rotation.z += 0.74;
      head.rotation.z += s * 0.16;
      body.position.y -= 0.055 * (1 + s);
    } else if (kind === 'wave') {
      arms[1].rotation.z += 1.82 + 0.25 * Math.sin(beat * 2.44);
    } else if (kind === 'look') {
      head.rotation.y += 0.44 * Math.sin(beat / 3);
      head.rotation.x -= 0.16;
      arms[1].rotation.x -= 1.79 + 0.13 * s;
    }
  }
  return { root, head, eyes, body, arms, legs, prop, lip, animate, react, tilt, mood, activity };
}
