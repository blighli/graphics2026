(()=>{
  function ok(test,msg){if(!test)throw Error('开场短片 '+msg);}
  let t=0;
  return [
    {name:'重播',run(){showFilm(false)},delay:1.7,check(){film.tick();ok(film.currentTime>0,'播放');t=film.currentTime;}},
    {name:'暂停',run(){el('filmPlay').click()},delay:.5,check(){ok(film.paused && film.currentTime===t,'暂停');}},
    {name:'留灯.png',run(){el('filmPlay').click()},delay:26,check(){film.tick();ok(film.currentTime>25,'恢复');}},
    {name:'片尾',run(){},delay:10,check(){film.tick();ok(!filmSession && mode==='title','自动返回');}},
    {name:'新角色开场',run(){el('begin').click();document.querySelector('.newSlot').click();el('movein').click()},delay:1.4,check(){film.tick();ok(film.currentTime>0,'再次播放');}},
    {name:'跳过',run(){el('filmLeave').click()},check(){ok(mode==='town' && !filmSession,'跳过后入镇');}}
  ]
})()
