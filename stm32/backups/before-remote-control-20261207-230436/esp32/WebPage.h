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
</section>
<section class="card">
<h2>操作面板</h2><p class="note">当前验证手机与 ESP32 的连接。按钮只确认接收，暂不驱动电机。</p>
<div class="controls">
<button data-action="forward" disabled><span class="symbol" aria-hidden="true">↻</span>正转</button>
<button data-action="reverse" disabled><span class="symbol" aria-hidden="true">↺</span>反转</button>
<button data-action="pause" disabled>暂停</button><button data-action="resume" disabled>继续</button>
<button data-action="stop" class="stop" disabled>停止</button>
</div></section>
<section class="card" aria-live="polite" aria-atomic="true"><div class="receipt"><div><p class="eyebrow">操作接收结果</p><p id="message" class="message">尚未发送操作</p></div><span id="request" class="number">等待操作</span></div>
<p id="detail" class="detail">连接成功后，点击按钮查看接收结果。</p></section>
<footer>连接 Wi-Fi：Greenhouse<br>设备地址：192.168.4.1 · 无需互联网</footer>
</main>
<script>
'use strict';
const names={forward:'正转',reverse:'反转',pause:'暂停',resume:'继续',stop:'停止'};
const buttons=[...document.querySelectorAll('[data-action]')];
const el=id=>document.getElementById(id);
let connected=false,busy=false,polling=false,lastReceiptId=null,actionGeneration=0,toastTimer;
function setConnection(ok){connected=ok;el('connection').textContent=ok?'设备已连接':'连接已中断';el('connection').className='badge '+(ok?'good':'bad');el('device').textContent=ok?'在线':'未连接';if(!ok){el('stm32').textContent='待恢复连接';el('motor').textContent='未知';}buttons.forEach(b=>b.disabled=!ok||busy);}
async function request(url,options={}){const abort=new AbortController();const timer=setTimeout(()=>abort.abort(),4000);try{const response=await fetch(url,{...options,cache:'no-store',signal:abort.signal});if(!response.ok)throw new Error('设备拒绝请求');return await response.json();}finally{clearTimeout(timer);}}
function showReceipt(action,id,notify=false){
 if(!names[action])return;
 if(!notify&&lastReceiptId===id)return;
 lastReceiptId=id;
 el('message').textContent=names[action]+'：ESP32 已收到';
 el('request').textContent='已确认接收';
 el('detail').textContent='此操作已到达 ESP32。当前仅验证接收，电机不会动作。';
 if(notify){
  clearTimeout(toastTimer);el('toast').textContent='✓ '+names[action]+'：ESP32 已收到';el('toast').hidden=false;
  buttons.forEach(b=>b.classList.toggle('confirmed',b.dataset.action===action));
  toastTimer=setTimeout(()=>{el('toast').hidden=true;buttons.forEach(b=>b.classList.remove('confirmed'));},2500);
 }
}
async function poll(){if(polling||busy)return;polling=true;const generation=actionGeneration;try{const data=await request('/api/status');setConnection(true);el('stm32').textContent=data.stm32Online?'在线':'未连接';el('motor').textContent=data.stm32Online?(['停止','运行','暂停'][data.motorState]||'未知'):'未知';if(generation===actionGeneration&&!busy){if(data.requestId)showReceipt(data.lastAction,data.requestId);else if(lastReceiptId!==null){lastReceiptId=null;el("message").textContent="设备已重启，等待操作";el("request").textContent="等待操作";}}}catch(error){setConnection(false);}finally{polling=false;}}
async function action(name){if(busy||!connected)return;busy=true;actionGeneration++;buttons.forEach(b=>b.disabled=true);el('message').textContent='正在发送'+names[name]+'…';el('detail').textContent='等待 ESP32 确认接收。';try{const data=await request('/api/action',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({action:name})});if(!data.received)throw new Error('接收未确认');setConnection(true);showReceipt(data.action,data.requestId,true);}catch(error){setConnection(false);el('message').textContent='本次操作未确认';el('detail').textContent='请保持连接 Greenhouse 热点，恢复后可重新发送。';}finally{busy=false;buttons.forEach(b=>b.disabled=!connected);}}
buttons.forEach(button=>button.addEventListener('click',()=>action(button.dataset.action)));
poll();setInterval(poll,1500);document.addEventListener('visibilitychange',()=>{if(!document.hidden)poll();});
</script></body></html>)HTML";

#endif
