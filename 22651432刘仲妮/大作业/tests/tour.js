(()=>{
  const steps=[];
  const add=(name,run,check=()=>{},ticks=1,delay=.04)=>steps.push({name,run,check,ticks,delay});
  function expect(ok,what){if(!ok)throw Error(what);}
  function click(q){const o=document.querySelector(q);expect(o && !o.disabled,q);o.click();}
  const place=(n)=>{if(!el('overlay').hidden)closeDialog();gameAction('travel',String(n));};
  add('01-creator.png',()=>{click('#begin');click('.newSlot')},()=>expect(mode==='creator','新角色'));
  add('02-style.png',()=>handleCreator('catalog','hair'));
  add('03-movie.png',()=>{handleCreator('types');el('nickname').value='小芽';click('#movein');},
      ()=>{film.tick();nativeTrace('film ready='+film.readyState+', t='+film.currentTime+', error='+film.error?.message);expect(film.readyState===4 && film.currentTime>0,'播放');},1,1.2);
  add('04-town.png',()=>{expect(filmSession,'无开场');click('#filmLeave')},()=>{
    expect(mode==='town'&&play.residents.length===16,'入镇');
    nativeTrace('Town '+state.actor.name+' '+state.x+' '+state.z+' '+renderer.packet[0]+' objects');
  },3);
  add('05-map.png',()=>document.body.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyM',key:'m',bubbles:true})),()=>expect(!!document.querySelector('.atlas'),'地图'));
  for(let [i,name] of ['house','farm','square','pier','bakery','lookout','library','greenhouse','studio','park','bridge'].entries()){
    add(('0'+(i+6)).slice(-2)+'-'+name+'.png',()=>place(i),()=>{
      const goal=['room','town','town','town','bakery','lookout','venue','venue','venue','venue','town'][i];
      expect(mode===goal && (goal!=='venue'||home.index===i-6), name+' map destination');
      nativeTrace(name+' -> '+mode);
    },2);
  }
  add('17-dusk.png',()=>{place(2);skipTime(2);},()=>expect(daylight.hour===18,'黄昏'));
  add('18-night.png',()=>skipTime(3),()=>expect(daylight.hour===21,'星夜'));
  add('19-save.png',()=>{showTitle();click('#loadGame');},()=>expect(saves.list()[0].data.actor.name==='小芽','存档'));
  add('20-reload.png',()=>{beginGame(saves.list()[0],true);},()=>expect(mode==='town'&&daylight.hour===21,'读档'));
  return steps;
})()
