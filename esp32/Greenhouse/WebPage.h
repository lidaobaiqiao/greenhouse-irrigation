#ifndef GREENHOUSE_WEB_PAGE_H
#define GREENHOUSE_WEB_PAGE_H

#include <Arduino.h>

// 页面全部资源随固件提供，手机无需访问互联网。
static const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#176849">
<title>大棚控制</title>
<style>
:root{color-scheme:light;font-family:system-ui,-apple-system,"Microsoft YaHei",sans-serif;color:#19392c;background:#f0f5ef}
*{box-sizing:border-box}body{margin:0}main{max-width:580px;margin:auto;padding:30px 20px 35px}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:26px}
.brand{font-size:12px;letter-spacing:2px;color:#61786a;margin:0 0 7px}h1{font-size:30px;letter-spacing:-1px;margin:0}
.badge{white-space:nowrap;padding:9px 12px;border-radius:24px;background:#dde7df;color:#53685c;font-size:12px;font-weight:600}
.badge.good{background:#d7eddf;color:#176849}.badge.bad{background:#f9ded8;color:#a43d2d}
.card{background:#fff;border:1px solid #dde6dc;border-radius:20px;padding:21px;margin-bottom:16px;box-shadow:0 4px 16px #223d2010}
h2{font-size:17px;margin:0 0 15px}.row{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:10px 0;font-size:14px}
.row+.row{border-top:1px solid #edf1ec}.label{color:#6a7e70}.value{font-weight:600;text-align:right}
.note{font-size:13px;line-height:1.7;color:#64766a;margin:0 0 18px}.controls{display:grid;grid-template-columns:1fr 1fr;gap:12px}
button{appearance:none;font:inherit;font-weight:600;border:1px solid #d4e1d5;border-radius:13px;min-height:60px;background:#f1f7f0;color:#205c3b;cursor:pointer;touch-action:manipulation}
button:active{transform:translateY(1px);background:#deeddf}button:focus-visible{outline:3px solid #82b89c;outline-offset:3px}
button:disabled{opacity:.5;cursor:wait}button.stop{grid-column:1/-1;background:#f9eeeb;border-color:#efd8d1;color:#a23f31;min-height:55px}
.symbol{display:block;font-size:21px;line-height:1;margin-bottom:6px}.receipt{display:flex;justify-content:space-between;gap:14px;align-items:start}
.eyebrow{font-size:12px;color:#6a7e70;margin:0 0 8px}.message{font-size:17px;font-weight:600;line-height:1.5;margin:0}
.detail{color:#708073;font-size:12px;margin:10px 0 0;line-height:1.6}.number{font-size:12px;color:#176849;white-space:nowrap;background:#e5f2e8;padding:5px 8px;border-radius:8px}.toast{position:fixed;top:18px;left:50%;transform:translateX(-50%);width:calc(100% - 32px);max-width:540px;padding:16px 20px;border-radius:14px;background:#176849;color:white;box-shadow:0 6px 25px #19392c40;z-index:10;font-weight:600;text-align:center;pointer-events:none}.toast[hidden]{display:none}button.confirmed{background:#d8ebdc;border-color:#38835b;box-shadow:0 0 0 2px #38835b30}
footer{text-align:center;color:#7b8b7e;font-size:12px;line-height:1.8;margin-top:22px}.dot{color:#2a9566}
@media(max-width:360px){main{padding:22px 14px}h1{font-size:26px}.card{padding:17px}}
</style>
</head>
<body><div id="toast" class="toast" role="status" hidden></div><main>
<header><div><p class="brand">GREENHOUSE · 设备直连</p><h1>大棚控制</h1></div><span id="connection" class="badge">正在连接</span></header>
<section class="card" aria-label="设备状态">
<h2>设备状态</h2>
<div class="row"><span class="label">ESP32</span><span id="device" class="value">等待响应</span></div>
<div class="row"><span class="label">STM32 通信</span><span id="stm32" class="value">—</span></div>
<div class="row"><span class="label">电机状态</span><span id="motor" class="value">—</span></div>
<div class="row"><span class="label">软件步数</span><span id="steps" class="value">—</span></div>
</section>
<section class="card">
<h2>操作面板</h2><p class="note">正转、反转各运行约半圈后停止。暂停保持位置，继续完成剩余行程。</p>
<div class="controls">
<button data-action="forward" disabled><span class="symbol" aria-hidden="true">↻</span>正转</button>
<button data-action="reverse" disabled><span class="symbol" aria-hidden="true">↺</span>反转</button>
<button data-action="pause" disabled>暂停</button><button data-action="resume" disabled>继续</button>
<button data-action="stop" class="stop" disabled>停止</button>
</div></section>
<section class="card" aria-live="polite" aria-atomic="true"><div class="receipt"><div><p class="eyebrow">执行反馈</p><p id="message" class="message">等待操作</p></div><span id="request" class="number">等待操作</span></div>
<p id="detail" class="detail">收到 STM32 应答后显示确认结果。</p></section>
<footer>连接 Wi-Fi：Greenhouse<br>设备地址：192.168.4.1 · 无需互联网</footer>
</main>
<script>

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
</script></body></html>)HTML";

#endif
