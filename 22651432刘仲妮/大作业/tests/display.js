// Render with a high-density framebuffer and exercise the same controls as a user.
(() => {
  const steps=[];
  const add=(name,run=()=>{},check=()=>{},ticks=1,delay=.04)=>steps.push({name,run,check,ticks,delay});
  const ok=(value,label)=>{if(!value)throw Error(label);};
  const key=(code)=>document.body.dispatchEvent(new KeyboardEvent('keydown',{code,bubbles:true}));
  const retina=()=>{
    renderer.ratio=1.65;
    renderer.setSize(innerWidth,innerHeight);
  };
  const frameCheck=()=>{
    const {width,height,data}=renderer.buffer;
    ok(width>1600 && height>950,'high-density buffer');
    let opaque=0, distinct=new Set();
    for(let i=0;i<data.length;i+=4096){
      if(data[i+3]>0)opaque++;
      distinct.add(data[i]*65536 + data[i+1]*256 + data[i+2]);
    }
    ok(opaque>250 && distinct.size>80,'visible image');
  };
  add('title.png',retina,frameCheck,3);
  add('registration.png',()=>{
    el('begin').click();
    document.querySelector('.newSlot').click();
    el('nickname').value='小芽';
    retina();
  },frameCheck,3);
  add('Move in',()=>{
    el('movein').click();
    key('Escape');
    ok(mode==='town','skip welcome');
    document.querySelector('[data-act^="guide:skip:"]')?.click();
    retina();
  },frameCheck,4,3.4);
  let start;
  add('morning.png',()=>{start=performance.now();},()=>{
    frameCheck();
    nativeTrace('High-density scene, average ms per offscreen frame '+((performance.now()-start)/42).toFixed(2));
  },42,.01);
  add('sunset.png',()=>{skipTime(2);retina();},frameCheck,5);
  add('night.png',()=>{skipTime(3);retina();},frameCheck,5);
  add('stars.png',()=>{
    gameAction('travel','5');
    home.observe();
    retina();
  },frameCheck,7);
  add('Back from lookout',()=>{
    key('Escape');
    ok(mode==='town','leave lookout');
    key('KeyJ');
    ok(!el('overlay').hidden,'journal shortcut');
    key('Escape');
    ok(el('overlay').hidden,'close journal');
  });
  add('Click the observatory',()=>{
    const a=project(4,0,13.5);
    el('world').dispatchEvent(new MouseEvent('click',{bubbles:true,clientX:a.x,clientY:a.y}));
  },()=>ok(mode==='lookout','enter observatory by clicking'));
  add('Return to the path',()=>{
    key('Escape');
    play.teleport({x:-5.6,z:1.3});
  });
  add('Click on a nearby path',()=>{
    const a=project(-7.25,0,1.3);
    ok(Number.isFinite(a.x) && Number.isFinite(a.y),'ground projection');
    el('world').dispatchEvent(new MouseEvent('click',{bubbles:true,clientX:a.x,clientY:a.y}));
  },()=>ok(mode==='town' && state.x<-5.605,'town click moves avatar'),8);
  return steps;
})()
