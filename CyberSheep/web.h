#pragma once
#include <WiFi.h>
#include <WebServer.h>

extern WebServer server;

// 网页控制台：手机连上 CyberSheep 热点后打开 http://192.168.4.1
// 三只黑皮白毛羊，先选羊再点部位或按钮互动
static const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>赛博羊圈 CyberSheep</title>
<style>
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body { margin:0; font-family: -apple-system, "PingFang SC", sans-serif;
         background:#10131a; color:#e8e8e8; text-align:center; }
  h1 { font-size:18px; margin:12px 0 2px; font-weight:500; }
  .sub { font-size:12px; color:#8a93a5; margin-bottom:10px; }
  .tabs { display:flex; gap:8px; justify-content:center; margin-bottom:10px; }
  .tab { background:#1a202b; color:#9aa4b8; border:1px solid #2c3545; border-radius:20px;
         padding:7px 14px; font-size:13px; }
  .tab.on { background:#2e6c4a; color:#fff; border-color:#3f9163; }
  #stage { width:300px; height:260px; margin:0 auto; background:#000;
           border-radius:16px; position:relative; overflow:hidden; touch-action:manipulation; }
  svg { width:100%; height:100%; }
  .hint { font-size:12px; color:#8a93a5; margin:10px 0; }
  .wlabel { font-size:12px; color:#8a93a5; margin:14px 0 6px; }
  .wbtns { display:flex; flex-wrap:wrap; gap:6px; justify-content:center; padding:0 12px; }
  .wbtn { background:#1a202b; color:#c8d0de; border:1px solid #2c3545; border-radius:16px;
          padding:6px 12px; font-size:12px; min-width:56px; }
  .wbtn.on { background:#2e6c4a; color:#fff; border-color:#3f9163; }
  .btns { display:flex; flex-wrap:wrap; gap:8px; justify-content:center; padding:0 12px 24px; }
  button { background:#222a38; color:#e8e8e8; border:1px solid #333d50; border-radius:10px;
           padding:11px 14px; font-size:14px; min-width:84px; }
  button:active { background:#2e6c4a; }
  #toast { position:fixed; bottom:18px; left:50%; transform:translateX(-50%);
           background:#2e6c4a; padding:8px 16px; border-radius:20px; font-size:13px;
           opacity:0; transition:opacity .2s; }
  .part { cursor:pointer; }
  .part:active { opacity:.6; }
</style>
</head>
<body>
  <h1>赛博羊圈 · 三只小黑羊</h1>
  <div class="sub" id="status">选一只羊，点部位互动 · 一年 = 4 天</div>
  <div class="tabs">
    <button class="tab on" data-i="0" onclick="pick(0)">① 小黑</button>
    <button class="tab"    data-i="1" onclick="pick(1)">② 二黑</button>
    <button class="tab"    data-i="2" onclick="pick(2)">③ 三黑</button>
  </div>
  <div id="stage">
    <svg viewBox="0 0 300 260" id="sheep">
      <!-- 青青草地 -->
      <rect x="0" y="175" width="300" height="85" fill="#48b258"/>
      <!-- 黑腿 -->
      <rect x="105" y="185" width="11" height="32" fill="#3a3a44"/>
      <rect x="130" y="185" width="11" height="32" fill="#1d1a1e"/>
      <rect x="185" y="185" width="11" height="32" fill="#3a3a44"/>
      <rect x="210" y="185" width="11" height="32" fill="#1d1a1e"/>
      <!-- 身体：黑皮 + 白毛 -->
      <g id="body" class="part" data-act="pet">
        <ellipse cx="160" cy="162" rx="66" ry="37" fill="#3a3a44"/>
        <ellipse cx="160" cy="162" rx="64" ry="35" fill="#1d1a1e"/>
        <circle cx="112" cy="138" r="24" fill="#c8c0a8"/>
        <circle cx="143" cy="128" r="27" fill="#c8c0a8"/>
        <circle cx="176" cy="130" r="26" fill="#c8c0a8"/>
        <circle cx="204" cy="140" r="22" fill="#c8c0a8"/>
        <circle cx="112" cy="134" r="22" fill="#fffdf5"/>
        <circle cx="143" cy="124" r="25" fill="#fffdf5"/>
        <circle cx="176" cy="126" r="24" fill="#fffdf5"/>
        <circle cx="204" cy="136" r="20" fill="#fffdf5"/>
      </g>
      <!-- 黑头 + 白额头毛 -->
      <g id="head" class="part" data-act="pet">
        <ellipse cx="232" cy="142" rx="28" ry="25" fill="#3a3a44"/>
        <ellipse cx="232" cy="142" rx="26" ry="23" fill="#1d1a1e"/>
        <circle cx="226" cy="119" r="10" fill="#fffdf5"/>
        <ellipse cx="212" cy="125" rx="8" ry="5" fill="#3a3a44"/>
        <circle cx="240" cy="137" r="4" fill="#fff"/>
        <circle cx="241" cy="137" r="2" fill="#000"/>
        <circle cx="256" cy="146" r="4" fill="#ff7aa8"/>
      </g>
      <!-- 黑屁股 + 白心臀斑 -->
      <g id="bum" class="part" data-act="spank">
        <circle cx="95" cy="153" r="25" fill="#fffdf5"/>
        <path d="M89 153 A7 7 0 0 1 103 153 A7 7 0 0 1 96 161 Z" fill="#fff"/>
      </g>
    </svg>
  </div>
  <div class="hint">点背/头=撸羊 · 点屁股=拍一下(Q弹) · 喂食三只一起</div>
  <div class="wlabel" id="wlabel">当季天气 · 点选即切换</div>
  <div class="wbtns" id="wbtns"></div>
  <div class="btns">
    <button onclick="act('feed')">喂食(全体)</button>
    <button onclick="act('pet')">撸羊</button>
    <button onclick="act('shear')">剪羊毛</button>
    <button onclick="act('spank')">拍屁股</button>
    <button onclick="act('clean')">清便便</button>
    <button onclick="act('weather')">换天气</button>
  </div>
  <div id="toast"></div>
<script>
  var selected = 0;
  function pick(i){
    selected = i;
    document.querySelectorAll('.tab').forEach(function(t){
      t.classList.toggle('on', Number(t.dataset.i) === i);
    });
  }
  function toast(msg){ var t=document.getElementById('toast'); t.textContent=msg;
    t.style.opacity=1; clearTimeout(t._t); t._t=setTimeout(function(){t.style.opacity=0},1000); }
  function act(a){
    var url = '/a?act=' + a + (a === 'feed' ? '' : '&i=' + selected);
    fetch(url).then(function(r){return r.text()}).then(function(msg){
      toast(msg||'ok');
      if (a === 'weather') status();
    });
  }
  document.querySelectorAll('.part').forEach(function(el){
    el.addEventListener('click', function(){ act(el.dataset.act); });
  });
  // 手机时间下发给鱼缸，用于补算离线成长与四季推进
  fetch('/t?e='+Math.floor(Date.now()/1000));

  // 只列出符合当前季节的天气，与固件 WEATHER_SEQ 严格一致
  var seasons = ['春','夏','秋','冬'];
  var weathers = ['晴','多云','小雨','雷雨','下雪','落叶'];
  var WBYQ = [
    [[0,'晴'],[1,'多云'],[2,'小雨']],
    [[0,'晴'],[1,'多云'],[2,'小雨'],[3,'雷雨']],
    [[0,'晴'],[1,'多云'],[5,'落叶']],
    [[0,'晴'],[1,'多云'],[4,'下雪']]
  ];
  var curQ = -1;
  function setWeather(code){
    fetch('/a?act=weather&w=' + code).then(function(r){return r.text()}).then(function(msg){
      toast(msg || '天气已切换');
      status();
    });
  }
  function renderWeather(q, w){
    var box = document.getElementById('wbtns');
    if (curQ !== q) {
      curQ = q;
      box.innerHTML = '';
      WBYQ[q].forEach(function(item){
        var b = document.createElement('button');
        b.className = 'wbtn';
        b.textContent = item[1];
        b.onclick = function(){ setWeather(item[0]); };
        box.appendChild(b);
      });
    }
    var kids = box.children;
    for (var i = 0; i < kids.length; i++) {
      kids[i].classList.toggle('on', Number(WBYQ[q][i][0]) === w);
    }
  }
  function status(){
    fetch('/s').then(function(r){return r.text()}).then(function(t){
      var p = t.split(',');
      if (p.length === 2) {
        var q = Number(p[0]), w = Number(p[1]);
        document.getElementById('status').textContent =
          seasons[q] + '季 · ' + weathers[w] +
          ' · 一年=4天，每天一季度';
        document.getElementById('wlabel').textContent =
          seasons[q] + '季可选天气 · 点选即切换';
        renderWeather(q, w);
      }
    }).catch(function(){});
  }
  status();
  setInterval(status, 2000);
</script>
</body>
</html>
)rawliteral";

// 互动动作返回给网页的提示文案
inline const char* actionToast(const String& act) {
  if (act == "feed")  return "丢下胡萝卜，吃完咩咩叫";
  if (act == "pet")   return "小黑羊开心得跑了一圈";
  if (act == "shear") return "咔嚓，毛没了";
  if (act == "spank") return "Q弹！羊回头看你";
  if (act == "clean")   return "打扫干净";
  if (act == "weather") return "天气变了";
  if (act == "tap")     return "互动成功";
  return "ok";
}
