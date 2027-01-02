// Integrated gameplay in the real app, with isolated save files and no windows.
(() => {
  const steps = [];
  const add = (name, run, check = () => {}, ticks = 1) => steps.push({name, run, check, ticks, delay: .025});
  const expect = (condition, why) => { if (!condition) throw Error(why); };
  const close = () => { if (!el('overlay').hidden) closeDialog(); };
  const place = i => { close(); gameAction('travel', String(i)); };
  const station = i => {
    const s = home.stations[i];
    home.player.position.set(s.x, home.player.position.y, s.z);
    home.approach(i);
  };
  const indoorTime = seconds => {
    for(let i = 0; i < seconds * 20; i++) home.update(time + i / 20, .05);
  };
  let startX, food, id;
  add('New game', () => {
    el('begin').click();
    document.querySelector('.newSlot').click();
    el('nickname').value = '小满';
    el('movein').click();
    finishFilm(true);
  }, () => expect(mode === 'town', '无法进入小镇'));
  add('Keyboard and picking', () => {
    startX = state.x;
    document.body.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyD',key:'d',bubbles:true}));
  }, () => {
    document.body.dispatchEvent(new KeyboardEvent('keyup',{code:'KeyD',key:'d',bubbles:true}));
    expect(!play.keys.has('KeyD'),'按键松开');
    expect(state.x > startX, '向右移动');
    const p = play.player.localToWorld(new T.Vector3(0, 1.4, 0)).project(camera);
    groundRay.setFromCamera(new T.Vector2(p.x, p.y), camera);
    expect(groundRay.intersectObject(play.player, true).length, '三维拾取');
    expect(play.nav.path(state, {x:4.93, z:5.1}, true).length, '走到广场');
  }, 5);
  add('01-neighbor.png', () => {
    const e = play.residents[0];
    id = e.info.id;
    talk(e);
    reply(id, 0);
    reply(id, 1);
    expect(state.bonds[id].visits === 1, '一天仅加一次好感');
  });
  add('02-plant.png', () => {
    place(1);
    food = state.items[0];
    for (let kind of [1, 2, 3]) applyPlot({i:0, kind, seed:0});
    expect(state.plots[0]?.water, '浇水');
    state.plots[0].water -= (crops[0].seconds + 2) * 1000;
    play.updatePlants();
  });
  add('Harvest and share', () => {
    applyPlot({i:0, kind:4, seed:0});
    expect(state.items[0] >= food + 2, '松土增产');
    give(id, 0);
    expect(state.bonds[id].gifts === 1, '赠送果蔬');
  });
  add('03-oven.png', () => {
    place(4);
    beginBake(0);
    mix('add');
    for (let i = 0; i < 6; i++) mix(mini.dir);
    expect(mini.game === 'oven', '搅拌');
  });
  add('04-food.png', () => {
    mini.heat = nativeOven(0, Math.acos(1 - 2 * mini.middle) / 1.86);
    takeOut();
    for(let i = 0; i < 3; i++) el('pastry').click();
    el('packFood').click();
    expect(state.cooked[0] === 1 && state.life.chef[0] === 3, '三星料理');
  });
  add('05-fishing.png', () => {
    place(10);
    beginAngling();
    anglerPress();
    mini.time += .6;
    tickAngler(mini,.02);
    anglerRelease();
    mini.time += .8;
    tickAngler(mini,.02);
    mini.time += 3;
    tickAngler(mini,.02);
    anglerPress();
    expect(mini.phase === 'reel', '提竿');
  });
  add('06-catch.png', () => {
    for (let i = 0; i < 200 && mini.phase === 'reel'; i++) {
      mini.down = mini.power < .48;
      mini.time += .04;
      tickAngler(mini, .04);
    }
    expect(mini.phase === 'win' && state.life.catches[mini.fish] === 1, '鱼获入册');
  });
  add('07-photo.png', () => {
    place(2);
    state.bonds[people[0].id].visits = 9;
    joinPal('0,photo');
    expect(companion()?.i === 0, '邀请同行');
    close();
    startCamera();
  }, () => expect(photoSession, '合影相机'), 3);
  add('08-proof.png', () => {
    shutter();
    expect(photoProof?.who === 0, '合影对象');
    document.querySelector('a[download]').click();
    expect(nativeExportMatches(photoProof.src),'导出文件和照片内容一致');
  });
  add('Save souvenir', () => {
    keepPhoto();
    expect(state.life.photos[0].src.startsWith('data:image/jpeg;'), '保存合影');
    close();
    partWays();
  });
  add('09-book.png', () => {
    place(6);
    home.choose(1);
    station(1);
    for (let i = 1; i < shelfStories[1].length; i++) el('nextPage').click();
    expect(state.trips.read[1], '书签');
  });
  add('10-flower.png', () => {
    place(7);
    home.choose(1);
    station(1);
    indoorTime(3);
    station(2);
    expect(state.trips.bouquet === 1, '花束');
  });
  add('11-paint.png', () => {
    place(8);
    home.choose(2);
    station(1);
    const paper = el('artPaper'), box = paper.getBoundingClientRect();
    // Simulated pointers have no OS capture, but follow the same brush handlers.
    paper.setPointerCapture = () => {};
    const dot = (x,y) => ({pointerId:1, button:0, clientX:box.left+x*box.width, clientY:box.top+y*box.height});
    paper.onpointerdown(dot(.1,.3));
    paper.onpointerup(dot(.1,.3));
    el('undoMark').click();
    for(let x of [.3,.38,.46]) {
      paper.onpointerdown(dot(x,.22));
      paper.onpointermove(dot(x+.027,.24));
      paper.onpointermove(dot(x+.054,.22));
      paper.onpointerup(dot(x+.054,.22));
    }
  });
  add('Frame drawing', () => {
    el('keepArt').click();
    station(2);
    expect(state.trips.framed?.strokes.length === 3, '装裱');
  });
  add('12-wheel.png', () => {
    place(9);
    station(1);
    indoorTime(4);
    expect(home.riding(), '摩天轮');
  });
  add('Ride and dismount', () => {
    indoorTime(20);
    expect(!home.riding() && state.trips.rides === 1, '一圈');
    station(2);
    expect(home.riding(), '旋转木马');
    home.endRide();
    expect(!home.riding() && state.trips.rides === 1, '提前下车');
  });
  add('13-winter.png', () => {
    state.minutes = 15*1440+540;
    updateTime(0,true);
    place(2);
    expect(today().feast && today().weather === 3, '冬日雪景');
    feastGame();
    [2,1,0].forEach(feastPick);
    expect(state.life.festivals[3] === 16, '雪人节');
  });
  add('14-home.png', () => {
    place(0);
    save();
    const data = saves.list()[0].data;
    expect(data.trips.read[1] && data.trips.bouquet === 1 &&
      data.trips.framed.strokes.length === 3 && data.trips.rides === 1, '纪念品写入');
    expect(data.life.photos[0].src === state.life.photos[0].src, '照片读档');
  });
  return steps;
})()
