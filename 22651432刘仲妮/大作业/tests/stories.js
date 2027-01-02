(() => {
  const steps=[];
  const add=(name,run,check=()=>{},ticks=1)=>steps.push({name,run,check,ticks,delay:.012});
  const ok=(value,msg)=>{if(!value)throw Error(msg);};
  const close=()=>{if(!el('overlay').hidden)closeDialog();};
  add('Create',()=>{el('begin').click(); document.querySelector('.newSlot').click();});
  for(const person of people)for(const gender of [0,1]){
    add(person.id+'-'+gender,()=>{
      Object.assign(draft,{id:person.id,gender,hair:wardrobe.hair.signature,outfit:wardrobe.outfit.signature});
      drawCreator();
    },()=>{
      const box=nativeBounds(preview.root);
      ok(!box.isEmpty() && box.max.y>1 && box.min.y<.7,'人物模型范围');
    });
  }
  add('01-creator.png',()=>{
    Object.assign(draft,{id:'ENFJ',gender:1});
    drawCreator();
    el('nickname').value='青山';
  });
  add('Enter',()=>{el('movein').click();finishFilm(true);},()=>ok(state.actor.id==='ENFJ','保存形象'));
  for(let i=0;i<moments.length;i++){
    add('Visit '+i,()=>{
      close();
      state.minutes=1440*i+540;
      updateTime(0,true);
      const q=momentAtIndex(i);
      ok(q,'可用的街角故事');
      play.teleport(q);
      playMoment(i);
      ok(momentView?.q.i===i,'触发对话 '+i);
    });
    add('Observe '+i,()=>{nextBeat(i,1);ok(momentView?.q.step===1,'观察物件');});
    add('Follow '+i,()=>{
      nextBeat(i,2);
      if(moments[i].via){
        close();
        play.teleport(momentAtIndex(i));
        playMoment(i);
      }
      ok(momentView?.q.step===2,'跟随居民');
    });
    if(i===0)add('02-craft.png',()=>{
      makeDaisy();
      const k=momentView.craft.k;
      [[1,1],[0,1],[1,2,0],[1,0,1]][k].forEach(craftBeat);
    });
    add('story-'+i+'.png',()=>{
      if(i===0)signDaisy(); else finishMoment(i,i%2);
      ok(state.life.moments[i]?.day===i+1,'完成故事 '+i);
    },()=>{},2);
    add('Postcard '+i,()=>{
      momentPhoto();
      ok(photoProof?.caption.includes(moments[i].title),'明信片标题');
      keepPhoto();
      ok(state.life.photos.length===i+1,'明信片入册');
    });
  }
  add('03-album.png',()=>{
    close();
    state.minutes=1440*moments.length+540;
    updateTime(0,true);
    ok(unreadMoments().length===moments.length,'后续来信');
    lifeActions.album();
  });
  add('Revisit',()=>{
    close();
    const q=momentAtIndex(0);
    ok(q?.again,'重游街角');
    play.teleport(q);
    playMoment(0);
    ok(momentView?.q.again,'重游对白');
  });
  return steps;
})()
