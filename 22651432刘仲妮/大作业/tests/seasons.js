// Use a fresh slot for each run. The in-game clock can be advanced without
// changing the system clock or waiting through a full sixteen-day year.
(() => {
  const steps = [];
  const add = (name,run,check=()=>{},ticks=2) => steps.push({name,run,check,ticks,delay:.03});
  const ok = (value,label) => {if(!value)throw Error(label);};
  const close = () => {if(!el('overlay').hidden)closeDialog();};
  const travel = i => {close();gameAction('travel',String(i));};
  const clock = (day,hour) => {
    close();
    state.minutes = (day-1)*1440+hour*60;
    updateTime(0,true);
  };
  function newSlot(name) {
    el('begin').click();
    document.querySelector('.newSlot').click();
    el('nickname').value = name;
    el('movein').click();
    finishFilm(true);
  }
  let first;
  add('Start a new year',()=>{
    changePreference('set','speed','3.1');
    changePreference('set','dayMinutes','12');
    newSlot('星雨');
    first=activeSlot.id;
    ok(settings.speed===3.1 && settings.dayMinutes===12,'偏好设置');
  });
  add('01-rain.png',()=>{
    travel(1);
    applyPlot({i:0,kind:2,seed:0});
    ok(!state.plots[0].water,'晴天播种');
    clock(2,9);
  },()=>ok(today().wet && state.plots[0].water,'雨天浇水'),6);
  add('02-pet.png',()=>{
    clock(3,9);
    travel(2);
    pickPet(0);
    el('petName').value='年糕';
    lifeActions.adopt(0);
    [0,1,2,0].forEach(lifeActions.care);
    ok(state.life.pet.love===3,'宠物照顾去重');
  });
  add('03-room.png',()=>{
    travel(0);
    gameAction('furnish','1');
    gameAction('variant','1');
    ok(state.decorated,'布置屋子');
    state.bonds[people[0].id]={visits:9, gifts:0, first:0};
    state.life.food[0]=1;
    teaVisit(0);
    ok(getVisitor()===0,'邀请朋友来家里');
    replyGuest(0);
    serveFriend(0);
    ok(visitor.served && state.life.food[0]===0,'点心招待');
  });
  add('04-guest.png',()=>{
    travel(2);
    play.teleport(play.houses[0]);
    enterRoom('guest',0);
    ok(mode==='guest','拜访朋友');
  });
  add('05-commons.png',()=>{
    travel(2);
    const p=projects[0];
    state.life.leaves=20;
    play.teleport(p.place);
    raiseProject(0);
    ok(state.life.commons[0]===3,'建设花廊');
  });
  add('06-lookout.png',()=>{
    travel(5);
    home.observe();
    ok(state.stars===1 && today().hour===21,'流星');
  },()=>{},8);
  for(let s=0;s<4;s++){
    const day=(s+1)*4;
    add('season-'+s+'.png',()=>{
      clock(day, s===1 ? 20 : 10);
      travel(2);
      ok(today().season===s && today().feast,'节日');
      ok(state.life.pet?.name==='年糕' && play.petModel,'宠物跟随');
    });
    add('festival-'+s+'.png',()=>{
      feastGame();
      const m=mini;
      ok(m.s===s,'庆典面板');
      if(s===0){
        for(let id=0;id<3;id++)m.ids.forEach((v,j)=>{if(v===id)feastPick(j);});
      }else if(s===1){
        for(let round=0;round<3;round++){
          m.time=8;
          feastTick(m);
          m.seq.slice().forEach(feastPick);
        }
      }else if(s===2){
        for(let mask=1;mask<32;mask++){
          const indices=[0,1,2,3,4].filter(k=>mask&(1<<k));
          if(indices.reduce((sum,k)=>sum+m.weights[k],0)===m.target){
            indices.forEach(feastPick);
            break;
          }
        }
      }else [2,1,0].forEach(feastPick);
      ok(state.life.festivals[s]===day,'获取节日印章');
    });
  }
  add('Second slot',()=>{
    close();
    save();
    showTitle();
    newSlot('晚霞');
    ok(activeSlot.id!==first && !state.life.pet,'多存档隔离');
    save();
  });
  add('07-resume.png',()=>{
    showTitle();
    const slot=saves.list().find(s=>s.id===first);
    beginGame(slot,true);
    ok(state.actor.name==='星雨' && state.life.pet?.love===3,'原角色存档');
    ok(state.life.festivals.join(',')==='4,8,12,16','四季印章存档');
    ok(state.life.commons[0]===3 && state.stars===1 && state.decorated,'居民、家装和观星');
    ok(JSON.parse(nativeRead(SETTINGS_KEY)).dayMinutes===12,'设置存档');
  });
  return steps;
})()
