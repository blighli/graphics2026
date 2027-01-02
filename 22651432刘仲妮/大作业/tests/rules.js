// Original regression cases executed with the native functions in a fresh
// lexical scope. testFiles is only injected when the app runs with --verify.
(()=>{
 const read=name=>testFiles[name];
 const vm={runInNewContext(code,vars){
   const names=Object.keys(vars);
   return new Function(...names,'code','return eval(code)')(...Object.values(vars),code);
 }};
 let count=0;
 const assert={
   ok(value,msg){count++;if(!value) throw Error(msg||'assertion failed');},
   equal(a,b,msg){this.ok(a===b,msg||String(a)+' != '+String(b));},
   notEqual(a,b,msg){this.ok(a!==b,msg||String(a)+' === '+String(b));},
   match(a,re){this.ok(re.test(a),String(a));},
   deepEqual(a,b,msg){this.equal(JSON.stringify(a),JSON.stringify(b),msg);}
 };
 const console={log:txt=>nativeTrace(txt)};
 return [{name:'生活和社交规则',run(){
const scripts = [
  'data',
  'paths',
  'routines',
  'corners',
  'journal',
  'social',
  'companions',
  'hobbies',
  'moments',
  'events',
  'camera',
  'neighbors',
  'commons',
];
const rows = scripts.map((name) => read(name+'.js'));
const ignore = () => {};
const view = { addEventListener: ignore };
const life = vm.runInNewContext(
  rows.join('\n') +
    `
const state=newTown(),mode='town';
({state,restoreTown,newTown,lifeRecord,readGuide,learn,guiding,prepareGuides,guideComplete,townDate,waterInRain,petEligible,activeCompanion,friendship,people,
  crops,gardens,fishNames,dishNames,catchPool,cropYield,petTypes,friendNotes,dailyInvite,sharedMoment,
  bringIn,dayPlan,projects,requestFor,projectPlan,handiwork,bondName,markGift,favorite,socialLines,taskInfo,outingTypes,availableTask,moments,canStroll,suggestedMoment,nearbyMoment,momentAtIndex,unreadMoments,momentSite,nextBeat,finishMoment,feastNames,photoWhere,goods})`,
  {
    icons: {},
    document: view,
    window: view,
    el: () => view,
    answer: ignore,
    blossom: '',
    icon: ignore,
    showMoment: ignore,
    closeDialog: ignore,
    play: { travel: ignore },
    save: ignore,
    toast: ignore,
    distance: (a, b) => Math.hypot(a.x - b.x, a.z - b.z),
  }
);
const { state, lifeRecord, townDate, activeCompanion, restoreTown, people } = life;
// 三种作物的旧存档可接着玩。图片只能是限长的本地 JPEG。
const legacy = life.newTown();
delete legacy.life;
legacy.items = [2, 0, 1];
legacy.cooked = [1, 1, 1];
const up = restoreTown(legacy);
assert.deepEqual([...up.items], [2, 0, 1, 0, 0, 0]);
assert.equal(up.cooked.length, 9);
assert.equal(up.life.leaves, 8);
// 旧档无强制指引。各档可以独立收起和接续，重复操作、错误的存档字段不能刷进度。
assert.equal(up.life.guide, null);
{
  const a = life.newTown(),
    b = life.newTown();
  const g = (a.life.guide = life.readGuide({}));
  assert.equal(b.life.guide, null);
  assert.equal(life.learn(g, 'chat'), true);
  assert.equal(life.learn(g, 'chat'), false);
  assert.equal(life.learn(g, 'walk'), true);
  assert.equal(life.learn(g, 'plant', 23), true);
  g.collapsed.push('garden');
  g.skipped.push('decor');
  const loaded = restoreTown(JSON.parse(JSON.stringify(a))).life.guide;
  assert.deepEqual([...loaded.done], ['walk', 'chat', 'plant']);
  assert.equal(loaded.plot, 23);
  assert.deepEqual([...loaded.collapsed], ['garden']);
  assert.equal(life.guiding(loaded, 'decor'), false);
  assert.equal(life.guiding(loaded, 'cook'), true);
  assert.equal(life.learn(loaded, 'water', 23), true);
  assert.equal(g.done.length, 3);
  const malformed = life.readGuide({
    done: ['farm', 'farm', 'bad'],
    plot: 24,
    collapsed: 1,
    skipped: ['bogus', 'chat', 'chat'],
  });
  assert.deepEqual([...malformed.done], ['farm']);
  assert.equal(malformed.plot, -1);
  assert.deepEqual([...malformed.collapsed], []);
  assert.deepEqual([...malformed.skipped], ['chat']);
  const existing = life.newTown();
  existing.decorated = true;
  existing.life.catches[0] = 2;
  existing.life.outings[1] = 1;
  life.prepareGuides(existing);
  assert.equal(life.guiding(existing.life.guide, 'chat'), false);
  for (const section of ['fish', 'decor', 'invite'])
    assert.ok(life.guideComplete(existing.life.guide, section));
  assert.ok(life.guiding(existing.life.guide, 'cook'));
  const declined = life.newTown();
  declined.life.inviteDay = 1;
  life.prepareGuides(declined);
  assert.ok(life.guiding(declined.life.guide, 'invite'));
  const active = life.newTown();
  active.life.guide = life.readGuide({ version: 2 });
  active.life.chef[0] = 1;
  life.prepareGuides(active);
  assert.ok(life.guiding(active.life.guide, 'cook'));
  life.learn(active.life.guide, 'cook');
  assert.equal(life.guiding(restoreTown(active).life.guide, 'cook'), false);
  assert.ok(life.guiding(active.life.guide, 'fish'));
  assert.equal(life.learn(null, 'walk'), false);
  assert.equal(life.learn(g, 'bad'), false);
}
assert.equal(up.life.photoGoals.length, 4);
assert.equal(lifeRecord({ buddy: { i: 17, task: 'farm', day: 1 }, pet: { kind: 20 } }).buddy, null);
assert.equal(lifeRecord({ pet: { kind: 20 } }).pet, null);
assert.equal(
  lifeRecord({
    photos: [
      { src: 'file:x' },
      { src: 'http://example.invalid/' },
      { src: 'data:image/jpeg;base64,' + 'A'.repeat(140000) },
    ],
  }).photos.length,
  0
);
const jpg = { src: 'data:image/jpeg;base64,AA==', caption: '第 1 天' };
const album = lifeRecord({ photos: Array(14).fill(jpg), frame: 3 });
assert.equal(album.photos.length, 10);
assert.equal(album.frame, 3);
assert.equal(lifeRecord().photos.length, 0);
assert.equal(life.petEligible(2879.99), false);
assert.equal(life.petEligible(2880), true);
assert.equal(life.petTypes.length, 3);
assert.equal(life.dishNames.length, 9);
for (const [names, stock, prices] of life.goods()) {
  assert.equal(names.length, stock.length);
  assert.equal(names.length, prices.length);
}
const festivals = [],
  fish = new Set(),
  weather = new Set();
for (let day = 1; day <= 16; day++) {
  const date = townDate((day - 1) * 1440 + 540);
  if (date.feast) festivals.push([day, date.season]);
  assert.equal(date.next, Math.ceil(day / 4) * 4);
  for (let hour = 0; hour < 24; hour += 6) {
    const d = townDate((day - 1) * 1440 + hour * 60);
    weather.add(d.weather);
    for (const place of [0, 1]) for (const id of life.catchPool(place, d)) fish.add(id);
  }
}
assert.deepEqual(festivals, [
  [4, 0],
  [8, 1],
  [12, 2],
  [16, 3],
]);
assert.equal(townDate(16 * 1440).season, 0);
assert.equal(weather.size, 4);
assert.equal(fish.size, 8);
assert.ok(!life.catchPool(0, townDate(540)).includes(2));
assert.ok(life.catchPool(0, townDate(1440 + 540)).includes(2));
const plots = [{ crop: 0, water: 11 }, { crop: 1, water: 0 }, null];
assert.equal(life.cropYield(plots, 0), 1);
assert.equal(life.waterInRain(plots, 93), 1);
assert.equal(plots[0].water, 11);
assert.equal(plots[1].water, 93);
assert.equal(life.cropYield(plots, 0), 2);
// 每位居民有自己的一段日常，两个选择都要有当场回应、模型名称和来信。
assert.equal(life.moments.length, 8);
assert.deepEqual(
  [...life.moments.flatMap((s) => s.pair)].sort((a, b) => a - b),
  Array.from(people, (_, i) => i)
);
for (const [i, m] of life.moments.entries()) {
  assert.equal(m.ends.length, 2);
  assert.equal(new Set(m.later).size, 2);
  for (const end of m.ends) assert.ok(end.length === 4 && end.every(Boolean));
  assert.notEqual(m.ends[0][2], m.ends[1][2]);
  const start = life.momentSite(i),
    dest = life.momentSite(i, 2);
  assert.ok([start, dest].every((p) => Number.isFinite(p.x) && Number.isFinite(p.z)));
  assert.equal(dest.key, m.via || m.place);
}
const earlier = lifeRecord({ buddy: { i: 0, task: 'case', day: 1 }, cases: [15, 0, 0], leaves: 52 });
assert.equal(earlier.leaves, 52);
assert.equal(earlier.buddy.task, 'stroll');
assert.ok(earlier.moments.every((r) => r === null));
// 读入含有旧约定的 01 号档，验证好感、相册、叶币和农田不受日常内容替换影响。
const savedBefore = life.newTown();
savedBefore.bonds.INTJ = { visits: 3, gifts: 3, shared: 1 };
savedBefore.plots[0] = { crop: 2, water: 120 };
savedBefore.life = {
  buddy: { i: 0, task: 'case', day: 1 },
  cases: [15, 0, 0],
  leaves: 62,
  photos: [jpg],
  diary: ['第 1 天 · 和知远完成了「侦探搭档」'],
};
const migrated = restoreTown(savedBefore);
assert.equal(activeCompanion(migrated).task, 'stroll');
assert.equal(migrated.life.leaves, 62);
assert.equal(migrated.life.photos[0].src, jpg.src);
assert.equal(migrated.plots[0].water, 120);
assert.equal(life.friendship(migrated.bonds.INTJ).score, 10);
assert.ok(migrated.life.diary[0].includes('街角漫步'));
assert.ok(!('cases' in migrated.life));
assert.ok(life.canStroll());
assert.equal(life.nearbyMoment().i, 0);
assert.equal(life.suggestedMoment().i, 0);
assert.equal(lifeRecord({ walk: { i: -1, step: 2 } }).walk, null);
assert.equal(lifeRecord({ walk: { i: 5, step: 0 } }).walk, null);
assert.equal(lifeRecord({ moments: [{ day: 1, choice: 4 }] }).moments[0], null);
state.life.walk = { i: 1, step: 2 };
assert.equal(life.suggestedMoment().key, 'ramp');
assert.equal(life.nearbyMoment(), null);
assert.equal(restoreTown(state).life.walk.step, 2);
state.life.moments[1] = { day: 1, choice: 1, read: false };
assert.equal(restoreTown(state).life.walk, null);
state.life.walk = null;
state.life.walkDay = 1;
assert.equal(life.availableTask('stroll'), false);
assert.equal(life.unreadMoments().length, 0);
state.minutes = 1440 + 350;
assert.equal(life.suggestedMoment(), null);
assert.deepEqual([...life.unreadMoments()], [1]);
state.minutes = 1440 + 540;
assert.ok(life.availableTask('stroll'));
assert.equal(life.suggestedMoment().i, 6);
assert.equal(life.momentAtIndex(1), null);
state.life.moments[1].read = true;
assert.equal(life.unreadMoments().length, 0);
state.life.moments.fill({ day: 1, choice: 0, read: true });
assert.ok(life.momentAtIndex(1).again);
state.minutes = 1440 + 21 * 60;
assert.equal(life.canStroll(), false);
// 两条分支分别走完整个流程，覆盖中途存档、跨地点重定向、重复点击和次日收信。
for (const [i, m] of life.moments.entries()) {
  for (const choice of [0, 1]) {
    Object.assign(state, life.newTown());
    const a = life.momentSite(i),
      b = life.momentSite(i, 2);
    state.x = a.x;
    state.z = a.z;
    assert.equal(life.nearbyMoment().i, i);
    life.finishMoment(i, choice);
    assert.equal(state.life.moments[i], null);
    life.nextBeat(i, 1);
    Object.assign(state, restoreTown(state));
    assert.equal(state.life.walk.step, 1);
    life.nextBeat(i, 2);
    assert.equal(state.life.walk.step, 2);
    if (m.via) {
      life.finishMoment(i, choice);
      assert.equal(state.life.moments[i], null);
      state.x = b.x;
      state.z = b.z;
    }
    life.finishMoment(i, choice);
    life.finishMoment(i, 1 - choice);
    const restored = restoreTown(state);
    assert.equal(restored.life.moments[i].choice, choice);
    assert.equal(restored.life.walk, null);
    assert.equal(restored.life.diary.length, 1);
    assert.equal(life.unreadMoments().length, 0);
    for (const j of m.pair) assert.equal(life.friendship(restored.bonds[people[j].id]).score, 1);
    state.minutes += 1440;
    assert.deepEqual([...life.unreadMoments()], [i]);
  }
}
Object.assign(state, life.newTown());
assert.equal(life.outingTypes.length, 12);
assert.equal(new Set(life.friendNotes).size, 16);
assert.equal(life.dailyInvite(), null);
for (const [i, p] of people.entries()) {
  const task = life.socialLines[i][0];
  assert.ok(life.outingTypes.includes(task) && life.taskInfo[task]);
  state.bonds[p.id] = { visits: 2, gifts: 3 };
  state.minutes = i * 1440 + 540;
  state.life.buddy = { i, task, day: i + 1, done: false };
  assert.equal(activeCompanion(state), null);
  state.bonds[p.id].visits++;
  assert.equal(activeCompanion(restoreTown(state)).i, i);
  const start = state.life.leaves;
  assert.ok(life.sharedMoment(task));
  assert.equal(life.sharedMoment(task), '');
  assert.equal(state.life.leaves, start + 3);
  assert.equal(state.life.outings[i], 1);
  assert.equal(life.friendship(state.bonds[p.id]).score, 12);
  state.minutes = i * 1440 + 21 * 60;
  assert.equal(activeCompanion(state), null);
  state.minutes += 12 * 60;
  assert.equal(activeCompanion(state), null);
  assert.ok(life.dailyInvite());
}
assert.equal(up.life.outings.some(Boolean), false);
assert.equal(life.availableTask('festival'), false);
state.minutes = 1440 * 3 + 1080;
assert.ok(life.availableTask('festival'));
state.life.festivals[0] = 4;
assert.equal(life.availableTask('festival'), false);

console.log(
  '生活规则通过 · 16 位好友、邀约时段与结算、老存档扩展、农场增产、8 种鱼、9 道料理、四季与天气、节日奖励、8 段日常的 16 个结局与次日来信、宠物和相册'
);

// 户外新增规则。所有效果结算使用程序自身函数，切换存档时几何体和界面由浏览器另外验证。
Object.assign(state, life.newTown());
assert.equal(up.life.tilled.length, 24);
assert.ok(!up.life.commons.some(Boolean));
state.plots[0] = { crop: 0, water: 1 };
state.life.tilled[0] = 1;
assert.equal(life.bringIn(0), 2);
assert.equal(life.bringIn(0), 0);
assert.equal(state.items[0], 2);
assert.equal(state.life.tilled[0], 0);
assert.deepEqual([0, 1, 3, 6, 9, 15, 25].map(life.bondName), [
  '初见',
  '点头之交',
  '熟面孔',
  '好邻居',
  '朋友',
  '知心好友',
  '挚友',
]);
for (const p of people) {
  const name = life.favorite(p),
    g = life.goods().findIndex(([names]) => names.includes(name));
  assert.ok(g >= 0, p.id);
  state.bonds[p.id] = { visits: 0, gifts: 0 };
  assert.equal(life.markGift(p.id, g, life.goods()[g][0].indexOf(name)), 1);
  assert.equal(life.friendship(state.bonds[p.id]).score, 3);
  assert.equal(restoreTown(state).bonds[p.id].lastGift, name);
}
for (const [i, w] of life.handiwork.entries()) {
  const r = lifeRecord({ moments: [{ day: 1, choice: w[5], talent: i, buds: [2, 1] }] }).moments[0];
  assert.equal(r.talent, i);
  assert.equal(r.choice, i % 2);
}
assert.equal(lifeRecord({ moments: [{ day: 1, choice: 0, talent: 45 }] }).moments[0].talent, undefined);
assert.equal(life.projects.length, 6);
assert.ok(life.requestFor(life.projects[0]).enough);
assert.ok(!life.requestFor(life.projects[1]).enough);
for (const p of life.projects) {
  state.life.commons[p.i] = 1;
  for (const parity of [0, 1]) {
    const base = life.dayPlan(p.host, parity);
    assert.equal(life.projectPlan(base, p.host, 540), base);
    const after = life.projectPlan(base, p.host, 1960);
    assert.ok(after.some((v) => v.activity === p.task && v.key === p.key));
    assert.ok(!base.some((v) => v.activity === p.task));
    assert.equal(after.at(-1).inside, 'home');
  }
}
assert.ok(restoreTown(state).life.commons.every(Boolean));
console.log('户外规则通过 · 田地结算、16 种偏好、友情阶段、4 种雏菊手作、6 处共建与次日日程');

 }},{name:'造型、行走、地图、日程、时间和存档',run(){
const api = vm.runInNewContext(
  read('data.js') +
    read('paths.js') +
    read('routines.js') +
    read('corners.js') +
    read('stories.js') +
    '\n' +
    read('settings.js') +
    '\n' +
    read('saves.js') +
    '\n' +
    read('movement.js') +
    '\n' +
    read('atlas.js') +
    '\n({townPaths,eachSegment,townLimits,townUnit,nearbyFooting,atlasWidth,atlasHeight,lakePathX,atlasSites,friendship,dayPlan,makeRoutines,townStops,streetCorners,atlasPosition,addresses,districts,destinations,mapResidents,createSaveStore,SAVE_KEY,readSettings,settings,travelSpeed,walkingCycle,paceChoices,dayChoices,wardrobe, styleKeys, switchGender, styleLabel, outfitFor, looksFor, people, stories, newTown, restoreTown, door, farmCenter, gardens, crops, plotState, furniture, hairs, outfits, makeNavigation})',
  { T, TAU: 2 * Math.PI, clamp: (x, a, b) => Math.max(a, Math.min(x, b)) }
);
const { people, stories, newTown, crops, plotState, furniture, hairs, outfits, makeNavigation } = api;

assert.equal(people.length, 16);
assert.equal(new Set(people.map((p) => p.id)).size, 16);
assert.equal(new Set(people.map((p) => p.detail)).size, 16);
for (const p of people) {
  assert.match(p.id, /^[IE][NS][FT][PJ]$/);
  const scene = stories[p.id];
  assert.ok(scene.receive);
  for (const branch of [scene.first, scene.later, scene.night]) {
    assert.equal(branch.choices.length, 2);
    for (const [answer, line] of branch.choices) assert.ok(answer && line && branch.line);
  }
  assert.equal(scene.later.line.length, 2);
  assert.equal(scene.gifts.length, 3);
  assert.ok(hairs[p.hair] && outfits[p.outfit]);
}
// 发型和服装独立搭配。跨组换装时保留所有通用款，仅重置当前人格无权使用的款式。
const { styleKeys, wardrobe, switchGender, styleLabel, outfitFor, looksFor } = api;
const signatureNames = { hair: new Set(), outfit: new Set() };
for (const p of people) {
  for (const gender of [0, 1]) {
    const preset = outfitFor({ id: p.id, name: '一朵云', gender });
    assert.equal(preset.name, '一朵云');
    assert.equal(preset.gender, gender);
    let total = 1;
    for (const part of styleKeys) {
      const opt = looksFor(p.id, part, gender);
      const other = looksFor(p.id, part, 1 - gender);
      const names = opt.map((x) => styleLabel(p.id, part, x, gender).name);
      assert.equal(opt.length, 16);
      assert.equal(new Set(names).size, opt.length);
      signatureNames[part].add(names[0]);
      total *= opt.length;
      assert.equal(new Set(opt).size, opt.length);
      assert.equal(preset[part], p[part]);
      assert.equal(opt[0], p[part]);
      assert.equal(styleLabel(p.id, part, opt[0], gender).scope, '专属');
      for (const [slot, x] of opt.entries()) {
        const actor = { ...preset, [part]: x };
        const switched = switchGender(actor, 1 - gender);
        assert.equal(switched[part], other[slot]);
        assert.equal(switched.name, actor.name);
        assert.deepEqual(switchGender(switched, gender), outfitFor(actor));
        assert.equal(
          styleLabel(p.id, part, switched[part], switched.gender).name === names[slot],
          wardrobe[part].common.includes(x)
        );
        assert.equal(api.restoreTown({ ...newTown(), actor }).actor[part], x);
        if (wardrobe[part].slots[gender].includes(x))
          assert.equal(outfitFor({ ...actor, [part]: other[slot] })[part], opt[0]);
        assert.ok(styleLabel(p.id, part, x, gender).name);
        for (const target of people) {
          const next = outfitFor({ ...preset, [part]: x }, target.id);
          assert.equal(next.name, preset.name);
          assert.equal(next.gender, gender);
          assert.equal(next[part], x === opt[1] && target.group !== p.group ? wardrobe[part].signature : x);
        }
      }
      for (const invalid of [NaN, -1, null, undefined, '0', 34]) {
        assert.equal(outfitFor({ ...preset, [part]: invalid })[part], opt[0]);
      }
    }
    assert.equal(total, 256);
    // 同时切换两类造型，校验 16 × 16 种搭配可以往返并保持存档编号。
    for (const hair of looksFor(p.id, 'hair', gender))
      for (const outfit of looksFor(p.id, 'outfit', gender)) {
        const look = outfitFor({ ...preset, hair, outfit });
        assert.equal(look.hair, hair);
        assert.equal(look.outfit, outfit);
        assert.deepEqual(switchGender(switchGender(look, 1 - gender), gender), look);
        assert.deepEqual(api.restoreTown({ ...newTown(), actor: look }).actor, look);
      }
  }
}
for (const part of styleKeys) assert.equal(signatureNames[part].size, 32);
const previous = api.restoreTown({
  ...newTown(),
  v: 1,
  actor: { id: 'INTJ', name: '小月', gender: 0, hair: 3, outfit: 2 },
  plots: Array(6).fill(null),
});
assert.ok(!Object.hasOwn(previous.actor, 'mood'));
assert.ok(!Object.hasOwn(wardrobe, 'mood'));
assert.ok(!Object.hasOwn(outfitFor({ ...previous.actor, mood: 4 }), 'mood'));
assert.equal(previous.actor.hair, 3);
assert.equal(previous.actor.outfit, 2);
// 键盘、点击和长途导航共用室外步速。三个旧档位在室外提速 8%，店内维持原速。
const { settings, readSettings, travelSpeed, walkingCycle } = api;
assert.equal(settings.speed, 2.4);
assert.equal(settings.dayMinutes, 24);
assert.deepEqual(readSettings({ speed: -1, dayMinutes: 0, sound: 'yes' }), readSettings(null));
assert.equal(readSettings({ speed: 1.8, dayMinutes: 48, sound: true }).sound, true);
for (const [speed] of api.paceChoices) {
  settings.speed = readSettings({ speed }).speed;
  assert.equal(travelSpeed(new Set()), speed * 1.08);
  assert.equal(travelSpeed(new Set(), true), speed * 0.85);
  for (const shift of ['ShiftLeft', 'ShiftRight']) {
    assert.equal(travelSpeed(new Set([shift])), speed * 1.08 * 1.55);
    assert.equal(travelSpeed(new Set([shift]), true), speed * 0.85 * 1.55);
  }
  const slow = walkingCycle(),
    fast = walkingCycle();
  assert.ok(slow(speed, 0.02).phase < fast(speed * 1.55, 0.02).phase);
  assert.ok(slow(0, 1).amount < 0.001);
}
settings.speed = 2.4;
// 只运行逻辑层。无需创建 WebGL 上下文即可检查时间、夜间故事及回访分支。
const state = newTown();
const clock = vm.runInNewContext(
  read('clock.js') +
    '\n' +
    read('chat.js') +
    '\n({climate, clockText, wholeHour, townMinutes, townTimes, nextTime, currentStory, daylight})',
  { T, settings, state, stories, document: {}, clamp: (x, a, b) => Math.max(a, Math.min(x, b)) }
);
assert.equal(clock.clockText(1440), '00:00');
assert.equal(clock.clockText(540 + clock.townMinutes(59.99)), '09:00');
assert.equal(clock.clockText(540 + clock.townMinutes(60)), '10:00');
for (const duration of api.dayChoices) {
  const perHour = (duration * 60) / 24;
  for (let hour = 0; hour < 48; hour++) {
    const t = clock.townMinutes(hour * perHour, duration);
    const text = String(hour % 24).padStart(2, '0') + ':00';
    assert.equal(clock.clockText(t), text);
    assert.equal(clock.clockText(t + 59.999), text);
    assert.equal(clock.climate(t).day, 1 + Math.floor(hour / 24));
  }
}
assert.ok(clock.townTimes.every(([, minutes]) => minutes % 60 === 0));
assert.ok(clock.climate(1095).night > clock.climate(1080).night);
assert.equal(clock.climate(1440).day, 2);
assert.equal(clock.climate(720).light, 1);
assert.equal(clock.climate(1260).night, 1);
assert.ok(clock.climate(1080).orange > 0.9);
assert.equal(clock.nextTime(1260, 0), 1440 + 360);
assert.equal(clock.nextTime(360, 0), 1440 + 360);
for (const { id } of people) {
  clock.daylight.night = 1;
  assert.equal(clock.currentStory(id), stories[id].first);
  state.bonds[id] = { visits: 1, first: 1 };
  assert.equal(clock.currentStory(id).line, stories[id].later.line[1]);
  state.bonds[id].visits++;
  assert.equal(clock.currentStory(id), stories[id].night);
  clock.daylight.night = 0;
  assert.equal(clock.currentStory(id).line, stories[id].later.line[1]);
}
assert.equal(api.streetCorners.length, 12);
assert.equal(new Set(api.streetCorners.map((c) => c.key)).size, 12);
assert.equal(newTown().plots.length, 24);
assert.equal(new Set(api.gardens.map((p) => p.x + ',' + p.z)).size, 24);
assert.equal(api.farmCenter.x, api.door.x);
assert.ok(api.gardens.every((p) => p.z < api.door.z - 5));
const oldFarmSave = api.restoreTown({ ...newTown(), layout: undefined, x: 30.7, z: 1.86 });
assert.equal(api.restoreTown({ ...newTown(), x: 30.7, z: 1.86 }).x, 30.7);
assert.equal(api.destinations.length, 11);
// 由横向旧街迁移到对应门牌。新档再次读取时不应再搬家。
assert.equal(newTown().layout, 4);
for (const [i, oldX] of [-83, -42, 42, 83].entries()) {
  const d = api.districts[i];
  assert.equal(api.destinations[i + 6][2], d.x);
  assert.equal(api.destinations[i + 6][3], d.z);
  const doors = api.addresses.slice(i * 4, i * 4 + 4);
  assert.ok(new Set(doors.map((p) => p.z)).size >= 3);
  assert.ok(new Set(doors.map((p) => p.yaw)).size >= 3);
  assert.ok(doors.every((p) => p.x * d.x > 0 && p.z < -23 === d.z < -23));
  for (const [k, dx] of [-16, -8, 0, 8, 16].entries()) {
    const a = k === 2 ? d : doors[k < 2 ? k : k - 1];
    const migrated = api.restoreTown({ ...newTown(), layout: 3, x: oldX + dx, z: 1.9 });
    assert.equal(migrated.x, a.x);
    assert.ok(migrated.z > a.z && migrated.z - a.z < 2);
    const reloaded = api.restoreTown(migrated);
    assert.equal(reloaded.x, migrated.x);
    assert.equal(reloaded.z, migrated.z);
    const [u, v] = api.atlasPosition(a.x, a.z);
    assert.ok(u > 0 && u < api.atlasWidth && v > 0 && v < api.atlasHeight);
    assert.equal(u < api.atlasWidth / 2, a.x < 0);
  }
}
const layoutWalls = api.addresses.map((a) => ({
  x: a.centerX,
  z: a.centerZ,
  w: 5.721 / 2,
  d: 4.83 / 2,
  cos: Math.cos(a.yaw),
  sin: Math.sin(a.yaw),
}));
for (const d of api.districts) layoutWalls.push({ x: d.x, z: d.z - 3.162, w: 6.87 / 2, d: 4.657 / 2 });
for (const c of api.streetCorners) layoutWalls.push({ x: c.x, z: c.cz, w: c.width / 2, d: c.depth / 2 });
// 街道和头像共用整张图。沿道路走一格不会跨街区跳位，农场与家门前后对齐。
const { x1, x2, z1, z2 } = api.townLimits;
assert.ok((x2 - x1) * api.townUnit > 112 && (x2 - x1) * api.townUnit < 114);
assert.equal(api.atlasSites[0][0], api.atlasSites[1][0]);
assert.ok(api.atlasSites[0][1] > api.atlasSites[1][1]);
for (const z of [z1, -45, api.farmCenter.z, 0, z2]) {
  let last = 0;
  for (let x = x1; x <= x2; x += 0.25) {
    const [u, v] = api.atlasPosition(x, z);
    assert.ok(u > last && u < api.atlasWidth && v > 0 && v < api.atlasHeight);
    if (x > x1) assert.ok(u - last < 4.2);
    last = u;
  }
}
const outside = makeNavigation(layoutWalls, api.townLimits, api.townPaths, 0.32 / api.townUnit);
// 调用真实的点击分发函数，验证地图地标无需走路，日记发起的目的地仍能步行前往。
{
  const noop = () => {};
  const view = { addEventListener: noop, replaceChildren: noop };
  const events = [];
  const play = {
    entities: ['house'],
    bakery: 'bakery',
    lookout: 'lookout',
    venues: api.districts.map((d) => d.name),
    resize: noop,
    teleport: (pos, entity) => events.push(['instant', pos.x, pos.z, entity]),
    travel: (pos, entity) => events.push(['walk', pos.x, pos.z, entity]),
  };
  const click = vm.runInNewContext(read('game.js') + '\ngameAction', {
    document: { ...view, documentElement: view },
    window: view,
    el: () => view,
    mode: 'town',
    endLifeOverlay: noop,
    toast: noop,
    play,
    destinations: api.destinations,
  });
  const entries = ['house', undefined, undefined, undefined, 'bakery', 'lookout', ...play.venues, undefined];
  for (const [i, [title, , x, z]] of api.destinations.entries()) {
    assert.ok(outside.clear(x, z), title + ' 的传送落点应可站立');
    click('travel', String(i));
    assert.deepEqual(events.shift(), ['instant', x, z, entries[i]], title);
    click('walkTo', String(i));
    assert.deepEqual(events.shift(), ['walk', x, z, entries[i]], title);
  }
  assert.equal(events.length, 0);
}
const edgeNav = makeNavigation([{ x: 0, z: 0, w: 2, d: 2 }], api.townLimits, [], 0.32 / api.townUnit);
const recovered = api.nearbyFooting({ x: 0, z: 2.33 }, edgeNav);
assert.ok(recovered.z < 2.44 && edgeNav.clear(recovered.x, recovered.z));
assert.equal(api.nearbyFooting({ x: 0, z: 0 }, edgeNav), null);
const junction = { x: api.lakePathX, z: api.farmCenter.z };
assert.ok(outside.straight(api.farmCenter, junction));
assert.ok(outside.straight(junction, { ...junction, z: -35 }));
assert.equal(api.townPaths.filter((p) => p.kind === 'trail').length, 3);
for (const road of api.townPaths)
  api.eachSegment(road, (x, z, u, v) => {
    if (road.kind === 'entry') z += 0.97; // 从可落脚的门前起算，略去伸至台阶下的路面。
    assert.ok(outside.straight({ x, z }, { x: u, z: v }), '道路中心线与建筑相交 ' + [x, z, u, v]);
  });
for (const d of [...api.addresses, ...api.districts, ...api.streetCorners]) {
  assert.ok(outside.clear(d.x, d.z));
  const path = outside.path(newTown(), d, true);
  assert.ok(path.length > 0);
  assert.ok(path.every((p, j) => outside.straight(path[j - 1] || newTown(), p)));
  assert.equal(path.at(-1).x, d.x);
  assert.equal(path.at(-1).z, d.z);
}
const lakeRoute = outside.path(api.districts[0], api.districts[3], true);
assert.ok(lakeRoute.every((p) => p.z < -30));
assert.ok(lakeRoute.some((p) => Math.abs(p.x) < 3 && p.z > -38));
const a0 = api.addresses[0];
assert.ok(!outside.clear(a0.centerX, a0.centerZ));
assert.ok(!outside.straight({ x: a0.centerX - 6, z: a0.centerZ }, { x: a0.centerX + 6, z: a0.centerZ }));
assert.equal(new Set(api.addresses.map((a) => [a.x, a.z].join())).size, 16);
assert.equal(new Set(api.addresses.map((a) => a.greeting)).size, 16);
for (const d of api.districts) assert.equal(api.addresses.filter((a) => d.street === a.street).length, 4);
for (const [visits, gifts, score, friend] of [
  [0, 0, 0, false],
  [1, 0, 1, false],
  [2, 0, 2, false],
  [3, 0, 3, false],
  [1, 1, 3, false],
  [3, 2, 7, false],
  [2, 3, 8, false],
  [8, 0, 8, false],
  [9, 0, 9, true],
  [3, 3, 9, true],
  [2, 4, 10, true],
]) {
  const b = api.friendship({ visits, gifts });
  assert.equal(b.score, score);
  assert.equal(b.friend, friend);
  assert.equal(b.left, Math.max(0, 9 - score));
}
assert.equal(api.friendship().friend, false);
assert.equal(api.friendship({ visits: NaN, gifts: -1 }).friend, false);
const playerOne = newTown(),
  playerTwo = newTown();
playerOne.bonds.INFP = { visits: 3, gifts: 3, first: 1 };
playerOne.excursions[1] = 2;
assert.equal(api.friendship(api.restoreTown(playerOne).bonds.INFP).friend, true);
assert.equal(api.friendship(api.restoreTown(playerTwo).bonds.INFP).friend, false);
assert.equal(api.restoreTown(playerOne).excursions[1], 2);
assert.equal(api.restoreTown(playerTwo).excursions[1], -1);
// 新公共场景按存档独立保留记录。旧版角色的选书和花色不受缺失字段影响。
const unrecorded = { ...playerOne };
delete unrecorded.trips;
const upgraded = api.restoreTown(unrecorded);
assert.deepEqual(upgraded.trips, newTown().trips);
assert.equal(upgraded.excursions[1], 2);
const doodle = [3, 13, 0, 600, 900, 0];
playerOne.trips = {
  read: [true, false, true],
  blossom: true,
  bouquet: 1,
  strokes: [doodle],
  framed: { sky: 2, strokes: [doodle] },
  rides: 4,
};
const out = api.createSaveStore(null);
assert.ok(out.write(out.empty(), playerOne));
assert.ok(out.write(out.empty(), playerTwo));
const reload = out.list().find((item) => item.id === 1).data;
assert.equal(JSON.stringify(reload.trips), JSON.stringify(playerOne.trips));
assert.deepEqual(out.list().find((item) => item.id === 2).data.trips, newTown().trips);
reload.trips.strokes[0][3] = 31;
assert.equal(reload.trips.framed.strokes[0][3], 600);
const invalidTrip = api.restoreTown({
  ...newTown(),
  trips: {
    read: ['bad', 0, null],
    rides: -5,
    bouquet: 3,
    framed: { sky: 4 },
    blossom: 'yes',
    strokes: [[5, 13, 121, 701], [8, 28, 11, 15], [0, 42, 3, 3], [0, 5, 3], [0, 5, 2000, 100], null],
  },
});
assert.equal(JSON.stringify(invalidTrip.trips), JSON.stringify(newTown().trips));
assert.equal(
  api.restoreTown({ ...newTown(), trips: { strokes: Array(120).fill(doodle) } }).trips.strokes.length,
  100
);
assert.equal(oldFarmSave.z, api.farmCenter.z);
assert.equal(oldFarmSave.x, api.farmCenter.x);
for (const idx of [0, 1, 2, 3, 4]) assert.equal(new Set(people.map((p) => p.style[idx])).size, 16);
const legacy = {
  ...newTown(),
  v: 1,
  plots: [null, { crop: 2, water: 187 }, null, null, null, { crop: 0, water: 0 }],
};
legacy.bonds.ENFP = { visits: 2, first: 1, gifts: 3 };
const migrated = api.restoreTown(legacy);
assert.equal(migrated.v, 2);
assert.equal(migrated.plots.length, 24);
assert.equal(migrated.plots[1].water, 187);
assert.equal(migrated.plots[5].crop, 0);
assert.equal(migrated.bonds.ENFP.first, 1);
assert.equal(api.friendship(migrated.bonds.ENFP).score, 8);
assert.equal(api.friendship(migrated.bonds.ENFP).friend, false);
assert.equal(api.friendship(migrated.bonds.ENFP).left, 1);
assert.ok(migrated.plots.slice(6).every((p) => p === null));
// 从旧单档开始，不写入就退出、创建第二档、覆盖第一档、旧标签页尝试回写。
const rows = new Map([
  [api.SAVE_KEY, JSON.stringify(legacy)],
  ['sixteen-town-settings-v1', '{}'],
]);
const database = {
  get length() {
    return rows.size;
  },
  key(i) {
    return Array.from(rows.keys())[i];
  },
  getItem(key) {
    return rows.get(key) ?? null;
  },
  setItem(key, value) {
    rows.set(key, value);
  },
};
const files = api.createSaveStore(database);
const original = files.list()[0];
assert.equal(original.id, 1);
assert.equal(original.data.plots.length, 24);
assert.equal(original.data.bonds.ENFP.gifts, 3);
assert.equal(files.empty().id, 2);
assert.equal(files.list().length, 1);
const second = files.empty();
const secondTown = newTown();
secondTown.actor.name = '夏栀';
assert.ok(files.write(second, secondTown));
assert.equal(rows.get(api.SAVE_KEY), JSON.stringify(legacy));
assert.equal(files.list()[0].id, 2);
const otherTab = files.list().find((slot) => slot.id === 1);
const firstTown = newTown();
firstTown.actor.name = '晚风';
assert.ok(files.write(original, firstTown));
assert.equal(files.write(otherTab, legacy), false);
const reloaded = api.createSaveStore(database);
assert.equal(reloaded.list().find((slot) => slot.id === 1).data.actor.name, '晚风');
assert.equal(reloaded.list().find((slot) => slot.id === 2).raw, second.raw);
assert.equal(reloaded.empty().id, 3);
assert.equal(rows.get('sixteen-town-settings-v1'), '{}');
const broken = api.SAVE_KEY + ':slot:3';
rows.set(broken, '{');
assert.equal(files.list().find((slot) => slot.id === 3).data, null);
assert.equal(files.empty().id, 4);
const session = api.createSaveStore(null);
assert.ok(session.write(session.empty(), firstTown));
assert.equal(session.list()[0].data.actor.name, '晚风');
// 旧存档丢弃轮换名单，手账按槽位保存，换档不会共享已收集项。
const oldSlot = { ...newTown(), roster: [1, 2, 6, 7], stamps: undefined };
const withStamps = api.restoreTown(oldSlot);
assert.ok(!('roster' in withStamps));
assert.equal(withStamps.stamps.length, 12);
assert.equal(withStamps.stamps.some(Boolean), false);
withStamps.stamps[2] = true;
assert.equal(api.restoreTown(withStamps).stamps[2], true);
assert.equal(newTown().stamps[2], false);
// 两个轮替日逐分钟检查。路径由分段距离插值，地图与街上坐标应该完全一致。
const itinerary = api.makeRoutines(outside);
const allStops = new Set();
for (let day = 0; day < 2; day++) {
  const visits = people.map(() => new Set()),
    travelled = new Set();
  let prev = null;
  for (let m = 0; m < 1440; m++) {
    const minutes = day * 1440 + m;
    const samples = people.map((_, i) => itinerary.sample(i, minutes));
    const pins = api.mapResidents(samples.map((visit) => ({ visit, x: visit.x, z: visit.z })));
    assert.equal(pins.length, 16);
    assert.equal(new Set(pins.map((p) => p.index)).size, 16);
    for (const p of pins) {
      const i = p.index,
        v = samples[i],
        msg = people[i].id + ' / ' + minutes + ' / ' + v.key;
      assert.equal(v.moving, p.moving, msg);
      assert.equal(p.area, v.place, msg);
      assert.ok(outside.clear(v.x, v.z), msg);
      if (prev) assert.ok(Math.hypot(v.x - prev[i].x, v.z - prev[i].z) < 3.1, msg);
      if (m < 360 || m >= 1260) assert.ok(p.home, msg);
      if (p.home) {
        assert.equal(v.x, api.addresses[i].x, msg);
        assert.equal(v.z, api.addresses[i].z, msg);
      }
      const [u, w] = v.inside === 'bakery' ? api.atlasSites[4] : api.atlasPosition(v.x, v.z);
      assert.equal(p.x, u, msg);
      assert.equal(p.y, w, msg);
      assert.ok(p.x > 0 && p.x < api.atlasWidth && p.y > 0 && p.y < api.atlasHeight, msg);
      if (v.moving) travelled.add(i);
      else if (!p.home) {
        visits[i].add(v.key);
        allStops.add(v.key);
      }
      if (m % 97 === 0) assert.deepEqual(v, itinerary.sample(i, minutes + 2880));
    }
    prev = samples;
  }
  assert.equal(travelled.size, 16);
  visits.forEach((set, i) => assert.ok(set.size >= 3, people[i].id));
}
assert.ok(api.streetCorners.every((c) => allStops.has(c.key)));
assert.equal(itinerary.sample(9, 540).inside, 'bakery');
assert.equal(itinerary.sample(9, 630).inside, undefined);
assert.equal(furniture.length, 5);
for (const options of furniture) assert.equal(options.length, 5);

assert.equal(plotState(null).stage, 0);
assert.equal(plotState({ crop: 0, water: 0 }).stage, 1);
for (const [i, crop] of crops.entries()) {
  const plot = { crop: i, water: 10000 };
  const end = plot.water + crop.seconds * 1000;
  assert.equal(plotState(plot, plot.water).stage, 2);
  assert.equal(plotState(plot, end - 1).stage, 3);
  assert.equal(plotState(plot, end).stage, 4);
  assert.equal(plotState(plot, end + 60000).stage, 4);
}

const nav = makeNavigation(
  [
    { x: 0, z: 0, w: 1, d: 2 },
    { x: 2, z: 1, r: 0.75 },
  ],
  { x1: -6, x2: 6, z1: -6, z2: 6 }
);
assert.ok(!nav.clear(0, 0) && !nav.clear(2, 1) && !nav.clear(7, 0));
const from = { x: -4, z: 0 },
  to = { x: 4, z: 0 };
const route = nav.path(from, to);
assert.ok(route.length > 1);
let last = from;
for (const next of route) {
  assert.ok(nav.straight(last, next));
  last = next;
}
assert.ok(Math.hypot(last.x - to.x, last.z - to.z) < 0.01);
console.log(
  '检查通过 · 32 款专属发型与 32 套专属服装、8192 种搭配、跨组换装、人格与对白、4 个街区、斜置住宅碰撞、整镇地图坐标、农场近路、环湖步道、11 个地标的即时传送与步行分流、旧门牌迁移、书签与花束、画迹与装裱副本、游玩记录、16 栋住宅与 9 点好友门槛、16 人两天逐分钟的日程与地图、12 个街角及手账存档、三档步速与三档日长、整点读数与昼夜、屋后 24 块农田、多存档隔离与覆盖冲突、旧存档迁移、成熟时间、装饰选项与碰撞寻路'
);

 nativeTrace(count+' assertions passed.');
 }}];
})()
