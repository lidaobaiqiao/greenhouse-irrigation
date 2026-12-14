

'use strict';
const names={forward:'正转',reverse:'反转',pause:'暂停',resume:'继续',stop:'停止'};
const reasons={1:'不支持该操作',2:'命令格式错误',3:'电机正在运行，请先停止',4:'当前状态不允许此操作',5:'通信正在重新连接',6:'命令序号冲突'};
const buttons=[...document.querySelectorAll('[data-action]')];
const el=id=>document.getElementById(id);
let connected=false,canControl=false,busy=false,polling=false,waiting=false,actionGeneration=0,toastTimer,lastReceiptKey='';
function updateButtons(){buttons.forEach(b=>b.disabled=!connected||!canControl||busy||(waiting&&b.dataset.action!=='stop'));}
function setConnection(ok){connected=ok;el('connection').textContent=ok?'设备已连接':'连接已中断';el('connection').className='badge '+(ok?'good':'bad');el('device').textContent=ok?'在线':'未连接';if(!ok){el('stm32').textContent='待恢复连接';el('motor').textContent='未知';el('steps').textContent='—';canControl=false;}updateButtons();}
async function request(url,options={}){const abort=new AbortController();const timer=setTimeout(()=>abort.abort(),4000);try{const response=await fetch(url,{...options,cache:'no-store',signal:abort.signal});const data=await response.json();if(!response.ok)throw new Error(data.message||'设备拒绝请求');return data;}finally{clearTimeout(timer);}}
function showToast(text){clearTimeout(toastTimer);el('toast').textContent=text;el('toast').hidden=false;toastTimer=setTimeout(()=>el('toast').hidden=true,2500);}
function showCommand(data){
 if(!data.requestId||data.commandId!==data.requestId||!names[data.lastAction])return;
 waiting=data.commandState===1;
 const key=data.requestId+':'+data.commandState;
 if(key===lastReceiptKey){updateButtons();return;}lastReceiptKey=key;
 const name=names[data.lastAction];
 if(data.commandState===1){el('message').textContent=name+'：等待 STM32 应答';el('request').textContent='等待确认';el('detail').textContent='ESP32 已接收并排队发送，尚未确认执行。';}
 else if(data.commandState===2){el('message').textContent=name+'：STM32 已确认';el('request').textContent='已确认';el('detail').textContent='STM32 已调用电机控制函数。运行状态和步数见上方，实际转动以电机为准。';showToast('✓ '+name+'：STM32 已确认');buttons.forEach(b=>b.classList.toggle('confirmed',b.dataset.action===data.lastAction));}
 else if(data.commandState===3){el('message').textContent=name+'：STM32 拒绝';el('request').textContent='未执行';el('detail').textContent=reasons[data.commandResult]||'操作未获批准';showToast(el('detail').textContent);}
 else if(data.commandState===4){el('message').textContent=name+'：结果未确认';el('request').textContent='未确认';el('detail').textContent='未收到匹配应答或设备重新连接，不能判断是否执行；可检查电机或发送停止。';showToast('操作结果未确认');}
 updateButtons();
}
async function poll(){if(polling||busy)return;polling=true;const generation=actionGeneration;try{const data=await request('/api/status');canControl=data.canControl;setConnection(true);el('stm32').textContent=data.canControl?'在线 · 控制就绪':data.stm32Online?'正在握手':'未连接';el('motor').textContent=data.stm32Online?(['停止','运行','暂停'][data.motorState]||'未知'):'未知';el('steps').textContent=data.stm32Online?data.steps:'—';if(generation===actionGeneration&&!busy){if(data.requestId)showCommand(data);else if(lastReceiptKey){lastReceiptKey='';waiting=false;el('message').textContent='设备已重启，等待操作';el('request').textContent='等待操作';buttons.forEach(b=>b.classList.remove('confirmed'));}}updateButtons();}catch(error){setConnection(false);}finally{polling=false;}}
async function action(name){if(busy||!connected||!canControl)return;busy=true;actionGeneration++;buttons.forEach(b=>b.classList.remove('confirmed'));updateButtons();el('message').textContent='正在发送'+names[name]+'…';el('detail').textContent='等待 ESP32 接收并转发。';try{const data=await request('/api/action',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({action:name,controlVersion:'2'})});if(!data.received)throw new Error('接收未确认');waiting=true;lastReceiptKey='';el('message').textContent=names[name]+'：等待 STM32 应答';el('request').textContent='等待确认';el('detail').textContent='ESP32 已接收，等待下位机返回执行结果。';}catch(error){el('message').textContent='本次操作未确认';el('detail').textContent=error.message;el('request').textContent='未确认';}finally{busy=false;updateButtons();poll();}}
buttons.forEach(button=>button.addEventListener('click',()=>action(button.dataset.action)));
poll();setInterval(poll,700);document.addEventListener('visibilitychange',()=>{if(!document.hidden)poll();});
