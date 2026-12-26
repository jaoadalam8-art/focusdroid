#pragma once
const char PAGE_HTML[] PROGMEM = R"solarweb(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><meta name="theme-color" content="#100e11"><title>FocusDroid 16.2</title><style>:root{color-scheme:dark;--panel:#333841;--sun:#ffdc42;--ink:#231820;--bg:#100e11;--card:#211c22;--line:#393139;--mut:#bdb1bc;--tx:#fffaf0;--ac:var(--sun);--bad:#ff9984;font:15px/1.45 Arial,sans-serif}
*{box-sizing:border-box}body{background:var(--bg);margin:0;color:var(--tx)}[hidden]{display:none!important}button,input,textarea,select{font:inherit;color:inherit;max-width:100%;min-width:0;accent-color:var(--sun)}button,select{cursor:pointer}button{border:none;background:none;font-weight:600}button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--sun);outline-offset:2px}button:hover{filter:brightness(1.14)}button:active{transform:scale(.98)}
aside{position:fixed;inset:0 auto 0 0;width:218px;border-right:1px solid var(--line);background:#181419;padding:29px 17px;display:flex;flex-direction:column;overflow:auto}
.brand,.row,.btns,.top,.nav,h2,.heroHead,.nyx,.now{display:flex;align-items:center;gap:10px}.brand{font-size:21px;font-weight:800;letter-spacing:-1px;margin:0 6px 44px}.brand b{color:var(--sun)}
.ico{--cut:#342531;flex:none;display:inline-grid;place-items:center;color:var(--sun);background:var(--cut);border-radius:10px;width:34px;height:34px}.ico svg{width:73%;height:73%}.lit,.nav.active .ico{--cut:var(--sun);color:var(--ink)}
.nav{width:100%;border-radius:14px;padding:9px 10px;color:var(--mut);margin:5px 0;font-size:14px;gap:13px}.nav:hover{background:#261f27}.nav.active{background:#382d29;color:var(--sun)}.foot{margin-top:auto;padding:40px 10px 0}.eyebrow,.foot,.tag{font-size:11px;font-weight:700;letter-spacing:1.6px;text-transform:uppercase;color:var(--mut)}.foot strong{display:block;margin-top:5px;color:var(--sun)}
main{margin-left:218px;padding:32px clamp(20px,4vw,68px) 64px;max-width:1530px}.top{justify-content:space-between;margin-bottom:26px}h1{font-size:clamp(30px,3.4vw,48px);line-height:1.1;margin:5px 0 0;letter-spacing:-.055em}.clockBox{text-align:right}#clock{font-size:21px;letter-spacing:-.5px;font-variant-numeric:tabular-nums}.dot{display:block;font-size:12px;color:var(--mut)}.dot:before{content:"";display:inline-block;background:var(--sun);width:7px;height:7px;border-radius:50%;margin-right:7px}.dot.off:before{background:#937f8e}
.grid{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(0,1fr);gap:18px;align-items:start}.card,.now{min-width:0;padding:24px;background:var(--card);border-radius:23px;border:1px solid #352d36}.wide{grid-column:1/-1}h2{font-size:18px;letter-spacing:-.5px;margin:0 0 18px}h2 .mut{font-size:13px;margin-left:auto;font-weight:400}.mut,.h3,small{color:var(--mut)}.r{margin-left:auto}
.hero{isolation:isolate;position:relative;overflow:hidden;background:var(--sun);color:var(--ink);border:none;align-self:stretch;display:flex;flex-direction:column;justify-content:space-between;min-height:320px}
.hero:after{content:"";position:absolute;z-index:-1;right:-136px;top:-157px;width:390px;height:390px;border-radius:50%;background:repeating-radial-gradient(circle,transparent 0 10px,#39220026 11px 12px)}.tag{background:var(--ink);color:var(--sun);padding:7px 12px;border-radius:50px;letter-spacing:1px}.heroHead{font-size:13px;font-weight:bold;flex-wrap:wrap}.cd{font-weight:750;font-size:clamp(62px,8.7vw,132px);letter-spacing:-.085em;line-height:1.15;margin:13px 0 15px;font-variant-numeric:tabular-nums}.cd.long{font-size:clamp(46px,6.8vw,100px)}
.meter{height:8px;background:#493c46;border-radius:8px;overflow:hidden}.meter i{display:block;width:0;height:100%;background:var(--sun);border-radius:8px;transition:width .3s}.hero .meter{background:#38230c29}.hero .meter i{background:var(--ink)}.btns{margin-top:24px}.btn{display:inline-block;background:#3a313b;border-radius:11px;font-weight:600;padding:10px 15px;min-height:42px;font-size:14px}.btn.p{background:var(--sun);color:var(--ink)}.hero .btn{background:#f1c637;color:var(--ink);flex:1}.hero .btn.p{background:var(--ink);color:var(--sun);flex:2}.btn.s{padding:6px 10px;min-height:32px;font-size:12px}.btn.d{color:var(--bad)}
.big{display:flex;align-items:baseline;gap:12px;font-weight:700;margin-bottom:12px}.big span{font-size:36px;letter-spacing:-1.4px}small{font-weight:400}.kv{display:grid;grid-template-columns:1fr auto;gap:9px 10px;color:var(--mut);margin-top:20px;font-size:14px}.kv span:nth-child(even){color:var(--tx);font-weight:bold;text-align:right}.goal{align-self:stretch}.nyx{border-top:1px solid var(--line);margin-top:16px;padding-top:12px;color:var(--sun);font-size:12px;font-weight:bold}.nyx .ico{width:28px;height:28px}.now{gap:14px;text-align:left;width:100%;padding:18px 22px}.now .ico{height:44px;width:44px;border-radius:13px}.now strong{font-size:18px;display:block}.now small{display:block}.now .r{color:var(--sun);font-size:13px;text-align:right}.row,.btns{flex-wrap:wrap}.row{margin-top:12px}
input:not([type=checkbox]),select,textarea{background:#140f15;border:1px solid #493d49;border-radius:10px;padding:10px 12px;font-size:14px}input[type=checkbox]{width:18px;height:18px;margin:0;flex:none}.row input{flex:1 1 140px}label{display:flex;justify-content:space-between;gap:12px;align-items:center;margin:12px 0;font-size:14px}label input:not([type=checkbox]),label select{max-width:54%}#sf input[type=number]{width:88px}#sf button{width:100%;margin-top:12px}
ul{list-style:none;padding:0;margin:0}li{display:flex;align-items:center;flex-wrap:wrap;gap:8px;border-bottom:1px solid var(--line);padding:11px 0;font-size:14px}li span{flex:1;min-width:80px;overflow-wrap:anywhere}ul:empty:before{display:block;content:"Nothing here yet";color:var(--mut);font-size:14px;padding:8px 0}#tl:empty:before{content:"Add your first task below."}#wl:empty:before{display:none}
.h3{font-size:13px;margin-top:25px}.chart{display:flex;gap:6px;height:128px;margin-top:14px}.bar{flex:1;min-width:0;text-align:center;font-size:11px;color:var(--mut)}.col{height:calc(100% - 21px);display:flex;align-items:end;background:#332a34;border-radius:6px;overflow:hidden}.col i{width:100%;min-height:2px;border-radius:6px;background:var(--sun)}canvas{max-width:100%;height:auto}#toast{position:fixed;bottom:24px;left:50%;transform:translateX(-50%);background:var(--sun);color:var(--ink);border-radius:18px;padding:12px 22px;opacity:0;pointer-events:none;z-index:4;font-weight:700}#toast.on{opacity:1}.slot{display:grid;grid-template-columns:110px minmax(0,1fr);align-items:center;gap:12px}.slot b{color:var(--sun);font-size:13px}.slot small{display:block}
@media(max-width:1060px){aside{width:184px;padding:24px 10px}.brand{font-size:18px}main{margin-left:184px;padding:25px 20px}.card{padding:18px}.grid{gap:14px}.btns{gap:6px}.hero .btn{padding:10px}.heroHead{font-size:12px}}
@media(max-width:890px){aside{position:static;width:100%;padding:14px 16px 7px;border:none}.brand{margin:0 0 9px}.foot{display:none}nav{display:flex;gap:6px;overflow:auto}.nav{width:auto;flex:none;padding:7px 10px;gap:7px}.nav .ico{width:27px;height:27px}main{margin:0;padding:20px 16px}.top{margin-bottom:18px}}
@media(max-width:670px){.grid{grid-template-columns:1fr}.hero{min-height:255px}.cd{font-size:clamp(68px,20vw,100px)}.cd.long{font-size:16vw}.clockBox #clock{font-size:16px}.btns{flex-wrap:nowrap}.slot{display:block}.slot b{display:block}.card{border-radius:18px}.now{padding:14px;gap:10px}.now strong{font-size:16px}.now .r{max-width:75px}.now .ico{width:34px;height:34px}.row input{max-width:100%}.chart{gap:3px}}
*{border-radius:0!important}
body,aside{background:var(--bg)}aside{border-right:1px solid var(--line)}.card,.now{background:var(--card);border:0;clip-path:polygon(14px 0,100% 0,100% calc(100% - 14px),calc(100% - 14px) 100%,0 100%,0 14px)}
.hero{background:var(--sun)}.hero:after{border-radius:0;background:none;border:0;transform:rotate(35deg);width:50px;height:500px;right:12%;top:-150px;background:#0d101014;box-shadow:72px 0 #0d101020}
.ico,.btn,.nav.active,.tag{clip-path:polygon(6px 0,100% 0,100% calc(100% - 6px),calc(100% - 6px) 100%,0 100%,0 6px)}
.ico{--cut:var(--panel)}.lit,.nav.active .ico{--cut:var(--sun)}.nav.active,.btn,.meter,.col{background:var(--panel)}.btn.p{background:var(--sun);color:#0e1014}.hero .btn{background:#09090a23;color:#111}.hero .btn.p{background:#111;color:var(--sun)}
.studio h2{font-size:27px;margin:6px 0 14px}.gallery{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:10px}.face{padding:3px;background:#0d1014;border:2px solid transparent;color:#eee}.face img{display:block;width:100%;height:auto}.face span{display:block;padding:9px 0;font-size:13px}.face[aria-pressed=true],.face:hover{border-color:var(--sun);color:var(--sun)}.studio p{margin:4px 0;font-size:13px}.gallery .face:focus-visible{outline-offset:1px}.studio .row label{margin:5px 0;white-space:nowrap}.studio input[type=checkbox]{flex:0 0 18px}.studio .row{margin-top:16px}
@media(max-width:760px){.gallery{grid-template-columns:repeat(3,minmax(0,1fr))}}
@media(max-width:510px){.gallery{grid-template-columns:repeat(2,minmax(0,1fr))}.studio .row .btn{margin-left:0}}
</style></head><body>
<aside><div class="brand"><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 3h17l-3 5H9v3h8l-3 5H9v5H4Z" fill="currentColor"/></svg></span><span>Focus<b>Droid</b></span></div><nav aria-label="Dashboard"><button class="nav" onclick="showView(0)"><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 2h9v9H2zM13 2h9v9h-9zM2 13h9v9H2zM13 13h9v9h-9z" fill="currentColor"/></svg></span>Today</button><button class="nav" onclick="showView(1)"><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 5h16v16H4zM8 3v4M16 3v4M4 10h16M9 15l2 2 4-4" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span>Routine</button><button class="nav" onclick="showView(2)"><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 13h4v8H3zM10 8h4v13h-4zM17 3h4v18h-4z" fill="currentColor"/></svg></span>Insights</button><button class="nav" onclick="showView(3)"><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 4q6-1 9 2v15q-3-3-9-2ZM22 4q-6-1-9 2v15q3-3 9-2Z" fill="currentColor"/></svg></span>Library</button><button class="nav" onclick="showView(4)"><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 11a10 9 0 1 1 5 8L2 22l1-7Z" fill="currentColor"/><path d="M8 10h.1M12 10h.1M16 10h.1" fill="none" stroke="var(--cut)" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span>Connect</button><button class="nav" onclick="showView(5)"><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M10 1h4l1 3 3 1 3-1 2 4-3 2v4l3 2-2 4-3-1-3 1-1 3h-4l-1-3-3-1-3 1-2-4 3-2v-4L1 8l2-4 3 1 3-1Z" fill="currentColor"/><path d="M12 8a4 4 0 1 0 .01 0" fill="var(--cut)"/></svg></span>Settings</button></nav><div class="foot">FocusDroid 16.2<strong>Signal edition</strong></div></aside>
<main><header class="top"><div><div class="eyebrow">Study dashboard</div><h1>Today</h1></div><div class="clockBox"><div id="clock">--:--:--</div><span class="dot off" id="conn">Connecting</span></div></header>
<div class="grid"><section class="card hero"><div class="heroHead"><span class="tag" id="phase">Focus</span><span id="stt">Ready</span><span class="r" id="ses"></span></div>
<div class="cd" id="cd">--:--</div><div><div class="meter"><i id="pb"></i></div>
<div class="btns"><button class="btn p" id="bt" onclick="act('toggle')">Start</button><button class="btn" onclick="conf('reset','Reset the current timer?')">Reset</button><button class="btn" onclick="conf('skip','Skip the current phase?')">Skip</button></div></div></section>
<section class="card goal"><h2><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M20 11a8 8 0 1 1-7-7M15 12a3 3 0 1 1-3-3M12 12l7-7" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M16 8V4l4-3v3h3l-3 4Z" fill="currentColor"/></svg></span>Daily goal</h2><div class="big"><span id="ps">–</span><small id="pp"></small></div><div class="meter"><i id="pbar"></i></div>
<div class="kv"><span>Sessions left</span><span id="pr"></span><span>Focus time</span><span id="pf"></span><span>Break time</span><span id="pk"></span></div>
<div class="nyx"><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 3l6 3q4-2 8 0l6-3-1 9q1 8-9 10Q2 20 3 12Z" fill="currentColor"/><path d="M5 10q6 0 6 5-5 1-6-5M19 10q-6 0-6 5 5 1 6-5M10 17h4l-2 2Z" fill="var(--cut)"/></svg></span>BAT <span id="pnx"></span></div></section>
<button class="now wide" onclick="showView(1)"><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 5h16v16H4zM8 3v4M16 3v4M4 10h16M9 15l2 2 4-4" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span><span><small id="when">Study plan</small><strong id="subject">Open routine</strong><small id="detail"></small></span><span class="r" id="exam">Routine →</span></button><section class="card"><h2><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 3H19Q21 3 21 5V19Q21 21 19 21H5Q3 21 3 19V5Q3 3 5 3" fill="currentColor"/><path d="M7 12l3 3 7-7" fill="none" stroke="var(--cut)" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span>Tasks<span class="mut" id="tc"></span></h2><ul id="tl"></ul>
<div class="row"><input type="text" id="tt" maxlength="40" placeholder="Add a task (max 40 characters)"><button class="btn p" onclick="addT()">Add</button></div></section><section class="card"><h2><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 1l3 8 8 3-8 3-3 8-3-8-8-3 8-3Z" fill="currentColor"/></svg></span>Motivation<span class="mut" id="qc"></span></h2><ul id="ql"></ul>
<div class="row"><input type="text" id="qt" maxlength="110" placeholder="Add a quote (max 110 characters)"><button class="btn p" onclick="addQ()">Add</button></div></section></div><div class="grid" hidden><section class="card wide"><h2><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 5h16v16H4zM8 3v4M16 3v4M4 10h16M9 15l2 2 4-4" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span>Weekly routine</h2>
<div class="row"><select id="rtDay" onchange="loadRoutineFull()"><option value="0">Saturday</option><option value="1">Sunday</option><option value="2">Monday</option><option value="3">Tuesday</option><option value="4">Wednesday</option><option value="5">Thursday</option><option value="6">Friday</option></select>
<button class="btn" onclick="loadRoutineFull()">Reload</button>
<button class="btn d r" onclick="resetAllRoutine()">Reset all to empty schedule</button></div>
<ul id="rtList" style="margin-top:10px"></ul>
<p class="mut" style="font-size:12px;margin:6px 0 0">Edit any daily slot live — changes appear immediately on Home, Routine, Ambient Clock, and RGB LED cues. Requires device PIN.</p></section><section class="card wide"><h2><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 5a8 8 0 1 0 .01 0M3 6l3-3M18 3l3 3M6 20l-1 1M18 20l1 1M12 9v4l3 2" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span>Alarms & reminders</h2><ul id="al"></ul>
<div class="row"><input type="time" id="at" value="07:00"><input type="text" id="al_l" maxlength="13" placeholder="Label"><button class="btn p" onclick="addAl()">Add alarm</button></div>
<div class="row mut" id="ad" style="font-size:13px">Repeat: <label><input type="checkbox" value="0">Mon</label><label><input type="checkbox" value="1">Tue</label><label><input type="checkbox" value="2">Wed</label><label><input type="checkbox" value="3">Thu</label><label><input type="checkbox" value="4">Fri</label><label><input type="checkbox" value="5">Sat</label><label><input type="checkbox" value="6">Sun</label> (none = once)</div>
<ul id="rl" style="margin-top:14px"></ul>
<div class="row"><input type="datetime-local" id="rt"><input type="text" id="rx" maxlength="41" placeholder="Reminder text"><button class="btn p" onclick="addRem()">Add reminder</button></div></section></div><div class="grid" hidden><section class="card wide"><h2><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 3v18h18M7 15l4-6 4 4 6-9" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span>Progress</h2><div class="kv"><span>Goal streak</span><span id="pst"></span><span>Week so far</span><span id="pwk"></span><span>Week focus</span><span id="pwf"></span></div></section><section class="card wide"><h2><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 13h4v8H3zM10 8h4v13h-4zM17 3h4v18h-4z" fill="currentColor"/></svg></span>Study history</h2>
<div class="kv"><span>Lifetime focus time</span><span id="xl">0m</span><span>Lifetime sessions</span><span id="xs">0</span><span>Best day (sessions)</span><span id="xb">0</span><span>Skipped phases</span><span id="xk">0</span><span>Interrupted sessions</span><span id="xi">0</span></div>
<div class="h3">Sessions per day (last 7 days)</div><div class="chart" id="cs"></div>
<div class="h3">Focus minutes per day</div><div class="chart" id="cm"></div>
<div class="h3">Focus-time by hour of day (lifetime, minutes)</div><div class="chart" id="ch"></div></section></div><div class="grid" hidden><section class="card wide"><h2><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M9 4l12-2v14a4 3.6 0 1 1-3-3.4V8L12 9v9a4 3.6 0 1 1-3-3.4Z" fill="currentColor"/></svg></span>Music</h2><ul id="ml"></ul><div class="row"><span id="mst" class="mut"></span></div>
<div class="row"><input type="file" id="mf" accept=".mp3,audio/mpeg"><button class="btn p" onclick="upMusic()">Upload MP3</button></div>
<p class="mut" style="font-size:13px;margin:10px 0 0">Needs the device PIN. Play songs from Apps &gt; Music.</p></section><section class="card wide"><h2><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 4q6-1 9 2v15q-3-3-9-2ZM22 4q-6-1-9 2v15q3-3 9-2Z" fill="currentColor"/></svg></span>Text books</h2><ul id="bl"></ul>
<p class="mut" style="margin:0 0 10px">Pick a .txt file (UTF-8). This page turns it into pages that look exactly like your phone shows the text, so Bangla letters join correctly on the device.</p>
<div class="row"><input type="file" id="bf" accept=".txt,text/plain"><input type="text" id="bn" maxlength="28" placeholder="Book name (English letters)" style="max-width:240px">
<select id="bs"><option value="15">Small</option><option value="17" selected>Medium</option><option value="20">Large</option></select>
<button class="btn p" onclick="mkBook()">Convert and upload</button></div>
<div class="row mut" style="margin-top:8px"><span id="bst"></span></div>
<canvas id="bpv" width="320" height="176" style="margin-top:10px"></canvas>
<p class="mut" style="font-size:13px;margin:10px 0 0">The picture above is page 1 as the device will show it. Needs the device PIN. Read it on the device: Apps &gt; Books.</p></section><section class="card wide"><h2><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 3h16v3H9l6 6-6 6h11v3H4v-3l7-6-7-6Z" fill="currentColor"/></svg></span>PDF books</h2>
<p class="mut" style="margin:0 0 10px">Choose a PDF. Your browser converts each page into a compact device book file. The ESP32 only displays page images; it does not parse PDF files. New uploads include FULL PAGE and high-magnification 4X reading tiles. Existing FDB2 PDFs still open in their original zoom mode; re-upload them to create the improved zoom version.</p>
<div class="row"><input type="file" id="pdfFile" accept=".pdf,application/pdf"><input type="text" id="pdfName" maxlength="28" placeholder="Book name (English letters)" style="max-width:240px"><button class="btn p" onclick="mkPdfBook()">Convert PDF and upload</button></div>
<div class="row mut" style="margin-top:8px"><span id="pdfStatus">PDF conversion uses Mozilla PDF.js loaded from a CDN; the computer needs internet access during conversion.</span></div>
<canvas id="pdfPreview" width="320" height="176" style="margin-top:10px"></canvas>
<p class="mut" style="font-size:13px;margin:10px 0 0">On the CYD: Apps &gt; Books &gt; open the PDF. Tap ZOOM 4X / FULL PAGE to switch. In zoom mode, Previous / Next move through the close-up tiles across the page; the counter shows your current tile and grid position.</p></section></div><div class="grid" hidden><section class="card"><h2><span class="ico lit"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2 11a10 9 0 1 1 5 8L2 22l1-7Z" fill="currentColor"/><path d="M8 10h.1M12 10h.1M16 10h.1" fill="none" stroke="var(--cut)" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg></span>Chat Now</h2><p class="mut">Use only on trusted Wi-Fi. The local dashboard uses HTTP. Configure Chat TLS verification before signing in.</p>
<div class="row"><span id="cst" class="mut">Checking...</span><span id="cun" class="tag r" style="display:none"></span></div>
<form id="clf" onsubmit="return chatLogin(event)" style="margin-top:10px;display:none">
<label>Username<input type="text" id="cu" autocomplete="username" maxlength="24" style="width:160px"></label>
<label>Password<input type="password" id="cp" autocomplete="current-password" maxlength="72" style="width:160px"></label>
<button class="btn p" type="submit">Log in</button></form>
<button class="btn d" id="clo" onclick="chatLogout()" style="display:none;margin-top:10px">Log out</button>
<p class="mut" style="font-size:13px;margin:10px 0 0">Password is used once and never stored. Needs the device PIN (device: Apps &gt; Settings &gt; About).</p></section><section class="card"><h2><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 6h18M3 12h18M3 18h18" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/><path d="M8 3a3 3 0 1 0 .01 0M16 9a3 3 0 1 0 .01 0M9 15a3 3 0 1 0 .01 0" fill="currentColor"/></svg></span>Wi-Fi networks</h2><div id="wcur" class="mut">Locked (needs the device PIN)</div><ul id="wl"></ul>
<button class="btn" onclick="loadWifi()">Show / refresh</button>
<p class="mut" style="font-size:13px;margin:10px 0 0">Save up to 3 networks. The device joins the strongest one in range.</p></section></div><div class="grid" hidden><section class="card wide studio"><div class="eyebrow">Signal edition &nbsp; / &nbsp; 15</div><h2>Watch faces</h2><div class="gallery"><button type="button" class="face" data-face="4" onclick="chooseDial(4)"><span>Night Signal</span></button><button type="button" class="face" data-face="5" onclick="chooseDial(5)"><span>Reactor</span></button><button type="button" class="face" data-face="6" onclick="chooseDial(6)"><span>Web Strike</span></button><button type="button" class="face" data-face="7" onclick="chooseDial(7)"><span>Crimson</span></button><button type="button" class="face" data-face="8" onclick="chooseDial(8)"><span>Victory</span></button></div>
<div class="row"><label><input id="pair" type="checkbox" checked> Use matching theme</label><button class="btn p r" type="button" onclick="applyDial()">Apply face</button></div>
<p class="mut" id="faceNote" aria-live="polite">Choose a preview to start. The clocks show sample data.</p>
</section><section class="card"><h2><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M10 1h4l1 3 3 1 3-1 2 4-3 2v4l3 2-2 4-3-1-3 1-1 3h-4l-1-3-3-1-3 1-2-4 3-2v-4L1 8l2-4 3 1 3-1Z" fill="currentColor"/><path d="M12 8a4 4 0 1 0 .01 0" fill="var(--cut)"/></svg></span>Device preferences</h2>
<form id="sf" onsubmit="return saveCfg(event)">
<label>Focus (min)<input type="number" id="s_fm" min="1" max="120"></label>
<label>Short break (min)<input type="number" id="s_sb" min="1" max="60"></label>
<label>Long break (min)<input type="number" id="s_lb" min="1" max="90"></label>
<label>Sessions before long break<input type="number" id="s_sl" min="2" max="12"></label>
<label>Daily goal (sessions)<input type="number" id="s_goal" min="1" max="24"></label>
<label>Display brightness<select id="s_bri"><option>1</option><option>2</option><option>3</option><option>4</option><option>5</option></select></label>
<label>Sound notifications<input type="checkbox" id="s_snd"></label>
<label>Auto-start next phase<input type="checkbox" id="s_auto"></label>
<label>Weekly goal (sessions)<input type="number" id="s_wg" min="1" max="150"></label>
<label>Dim screen after (s, 0 = never)<input type="number" id="s_dim" min="0" max="120"></label>
<label>Screen sleep after (min, 0 = never)<input type="number" id="s_slp" min="0" max="60"></label>
<label>Hide chat text on device<input type="checkbox" id="s_prv"></label>
<label>Focus shield<input type="checkbox" id="s_shd"></label>
<label>Interface theme<select id="s_thm"><option value="0">Solar yellow</option><option value="1">Neon Cyan</option><option value="2">Blade Runner</option><option value="3">Vaporwave</option><option value="4">Night City</option><option value="5">Signal gold</option><option value="6">Reactor</option><option value="7">Web Strike</option><option value="8">Crimson</option><option value="9">Victory</option><option value="9">Moonfall</option><option value="10">Red Knight</option><option value="11">Monarch</option><option value="12">Infinity</option><option value="13">Symbiote</option><option value="14">Omni</option></select></label>
<label>Invert display colors (CYD)<input type="checkbox" id="s_inv"></label>
<label>Swap red/blue (BGR)<input type="checkbox" id="s_bgr"></label>
<label>Watch face<select id="s_amb"><option value="0">Matrix Rain</option><option value="1">Flip Deck</option><option value="2">Synthwave</option><option value="3">Orbit</option><option value="4">Night Signal</option><option value="5">Reactor</option><option value="6">Web Strike</option><option value="7">Crimson</option><option value="8">Victory</option><option value="9">Moonfall</option><option value="10">Red Knight</option><option value="11">Monarch</option><option value="12">Infinity</option><option value="13">Symbiote</option><option value="14">Omni</option></select></label>
<label>Routine 5m pre-alert<input type="checkbox" id="s_rta"></label>
<label>Routine RGB LED cues<input type="checkbox" id="s_rtr"></label>
<button class="btn p" type="submit">Save settings</button></form>
<p class="mut" style="font-size:13px;margin:10px 0 0">New durations apply from the next phase if a timer is running or paused.</p></section><section class="card"><h2><span class="ico"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 23Q3 14 3 10a9 9 0 1 1 18 0Q21 14 12 23" fill="currentColor"/><path d="M12 6a4 4 0 1 0 .01 0" fill="var(--cut)"/></svg></span>Weather & maps</h2>
<p class="mut" style="margin:0 0 10px">Leave OpenWeather API key blank to use free zero-key <b>Open-Meteo</b> automatically! Default is Dhaka, BD (23.8103, 90.4125).</p>
<label>Location name<input type="text" id="appLocName" maxlength="32" placeholder="e.g. Dhaka, BD"></label>
<label>Latitude<input type="number" id="appLocLat" step="0.000001" min="-90" max="90" placeholder="e.g. 23.8103"></label>
<label>Longitude<input type="number" id="appLocLon" step="0.000001" min="-180" max="180" placeholder="e.g. 90.4125"></label>
<label>OpenWeather API key (optional)<input type="password" id="appLocKey" maxlength="64" placeholder="Leave blank for free Open-Meteo"></label>
<div class="row"><button class="btn p" onclick="saveAppLocation()">Save Weather + Map settings</button><span class="mut" id="appLocStatus">Zero-key Open-Meteo enabled by default.</span></div>
<p class="mut" style="font-size:12px;margin-top:10px">Map uses ArcGIS World Street Map JPEG tiles (with World Topo fallback) cached to /maps on the microSD card. Decodes via LovyanGFX (~4 KB RAM) and works offline without Wi-Fi.</p></section></div></main><div id="toast" role="status"></div><script>

const $=s=>document.querySelector(s),PH=['Focus','Short break','Long break'],ST=['Ready','Running','Paused'];
let cfgSig='',prevSess=null,prevOpen=null;
const mmss=s=>{s=Math.max(0,s|0);return String(Math.floor(s/60)).padStart(2,'0')+':'+String(s%60).padStart(2,'0')};
const dur=s=>{const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h?h+'h '+String(m).padStart(2,'0')+'m':m+'m'};
function toast(t){const e=$('#toast');e.textContent=t;e.classList.add('on');clearTimeout(toast.t);toast.t=setTimeout(()=>e.classList.remove('on'),2500)}
function conn(ok){$('#conn').className='dot'+(ok?'':' off');$('#conn').textContent=ok?'Connected':'Offline'}
let PIN='';
function pin(){if(!PIN)PIN=(prompt('Device PIN (shown on the device: Settings > About)')||'').trim();return PIN}
let uploading16=false;
async function api(url,obj,usePin){if(uploading16&&!obj)return null;try{const h={};if(usePin)h['X-FocusOS-Pin']=usePin;
const o=obj?{method:'POST',headers:Object.assign({'X-FocusOS':'1'},h),body:new URLSearchParams(obj)}:{cache:'no-store',headers:h};
const r=await fetch(url,o),j=await r.json();conn(true);if(!r.ok){toast(j.error||'Request failed');if(r.status==401)PIN='';return null}return j}catch(e){conn(false);return null}}
let selectedFace=null,livePalette=-1;
const colorSets=[
['#ffdc42','#100e11','#211c22','#3a313b'],['#12efff','#050812','#0a1629','#173555'],['#ff9e2c','#120c13','#211420','#42283a'],['#ff85da','#11091f','#1e113a','#42275e'],['#00ffff','#05051b','#0d1232','#1c3153'],
['#ffda46','#0a0b0d','#191c21','#333841'],['#ffbe35','#020912','#0e1c2e','#22354d'],['#55deff','#060b14','#111d2a','#432130'],['#ffd333','#170709','#320f14','#611827'],['#c4ee69','#05120d','#10281e','#294639']];
function palette(n){if(n===livePalette)return;livePalette=n;const v=colorSets[n]||colorSets[5];['--sun','--bg','--card','--panel'].forEach((k,i)=>document.documentElement.style.setProperty(k,v[i]))}
function showSelection(n){document.querySelectorAll('.face').forEach(b=>b.setAttribute('aria-pressed',String(Number(b.dataset.face)===n)))}
function chooseDial(n){selectedFace=n;showSelection(n);$('#faceNote').textContent=$('#s_amb').options[n].text+' selected. Apply to save on the device.'}
async function applyDial(){
 if(selectedFace===null){const current=Number($('#s_amb').value);if(current<4){toast('Choose a preview first');return}selectedFace=current}
 const p={amb:selectedFace};if($('#pair').checked)p.thm=selectedFace+1;
 const state=await api('/api/settings',p);if(!state){toast('Could not apply face');return}
 selectedFace=null;cfgSig='';render(state);$('#faceNote').textContent='Saved. Tap the clock on your device to view it.';toast('Watch face saved')
}
function fillCfg(c){palette(c.thm??5);if(selectedFace===null)showSelection(c.amb);const sig=JSON.stringify(c);if(sig===cfgSig)return;const a=document.activeElement;if(a&&a.closest&&a.closest('#sf'))return;cfgSig=sig;
for(const k of['fm','sb','lb','sl','goal','bri','wg','dim','slp'])$('#s_'+k).value=c[k];$('#s_thm').value=c.thm??0;$('#s_amb').value=c.amb??0;for(const k of['snd','auto','prv','shd','inv','bgr','rta','rtr'])$('#s_'+k).checked=!!c[k]}
function render(s){
$('#clock').textContent=s.timeOk?s.t:'--:--:--';
const p=$('#phase');p.textContent=PH[s.phase];p.className='tag'+(s.phase?' b':'');
$('#stt').textContent=ST[s.state]+(s.restored?' (restored after reboot)':'');
$('#ses').textContent='Session '+(s.phase==0?s.sessions+1:Math.max(1,s.sessions));
$('#cd').classList.toggle('long',s.rem>=6000);$('#cd').textContent=mmss(s.rem);$('#pb').style.width=(s.total?Math.round((1-s.rem/s.total)*100):0)+'%';
$('#bt').textContent=s.state==1?'Pause':s.state==2?'Resume':'Start';document.title=mmss(s.rem)+' \u00b7 FocusDroid';
const pct=Math.round(s.sessions*100/s.goal);
$('#ps').textContent=s.sessions+' / '+s.goal;$('#pp').textContent=pct+'% completed';$('#pbar').style.width=Math.min(100,pct)+'%';
$('#pr').textContent=Math.max(0,s.goal-s.sessions);$('#pf').textContent=dur(s.focusSec);$('#pk').textContent=dur(s.breakSec);
$('#pst').textContent=s.streak+(s.streak==1?' day':' days')+' (best '+s.bestStreak+')';$('#pwk').textContent=s.weekSessions+' / '+s.weekGoal+' sessions';$('#pwf').textContent=dur(s.weekFocus);if($('#pnx'))$('#pnx').textContent='LV.'+(s.plv||1)+' '+(s.pstg||'SPARK')+' ('+(s.pxp||0)+'/'+(s.pnx||100)+')';
if(prevOpen!==null&&prevOpen!==s.todoOpen)loadTodos();prevOpen=s.todoOpen;
$('#xl').textContent=dur(s.life);$('#xs').textContent=s.lifeSessions;$('#xb').textContent=s.best;$('#xk').textContent=s.skipped;$('#xi').textContent=s.interrupted;
fillCfg(s.cfg);if(prevSess!==null&&prevSess!==s.sessions)loadStats();prevSess=s.sessions}
async function act(a){const j=await api('/api/timer',{action:a});if(j)render(j)}
function conf(a,m){if(confirm(m))act(a)}
async function saveCfg(e){e.preventDefault();selectedFace=null;
const j=await api('/api/settings',{fm:$('#s_fm').value,sb:$('#s_sb').value,lb:$('#s_lb').value,sl:$('#s_sl').value,goal:$('#s_goal').value,bri:$('#s_bri').value,snd:$('#s_snd').checked?1:0,auto:$('#s_auto').checked?1:0,wg:$('#s_wg').value,dim:$('#s_dim').value,slp:$('#s_slp').value,prv:$('#s_prv').checked?1:0,shd:$('#s_shd').checked?1:0,thm:$('#s_thm').value,inv:$('#s_inv').checked?1:0,bgr:$('#s_bgr').checked?1:0,amb:$('#s_amb').value,rta:$('#s_rta').checked?1:0,rtr:$('#s_rtr').checked?1:0});
if(j){cfgSig='';document.activeElement.blur();render(j);toast('Saved')}return false}
function bars(el,vals,labels,max,unit){el.replaceChildren(...vals.map((v,i)=>{const b=document.createElement('div');b.className='bar';b.title=v+' '+unit;
const c=document.createElement('div');c.className='col';const f=document.createElement('i');f.style.height=Math.round(v/max*100)+'%';c.append(f);
const l=document.createElement('span');l.textContent=labels[i];b.append(c,l);return b}))}
async function loadStats(){const j=await api('/api/stats');if(!j)return;
const d=j.hist.slice(0,6).reverse().concat([j.today]),lb=d.map(x=>x.d?String(x.d%100):'');
bars($('#cs'),d.map(x=>x.s),lb,Math.max(1,...d.map(x=>x.s)),'sessions');
bars($('#cm'),d.map(x=>x.m),lb,Math.max(1,...d.map(x=>x.m)),'min');
bars($('#ch'),j.hours,j.hours.map((_,i)=>i%6==0?i:''),Math.max(1,...j.hours),'min')}
function btn(t,f,c){const b=document.createElement('button');b.className='btn s '+(c||'');b.textContent=t;b.onclick=f;return b}
function renderQ(j){const ul=$('#ql');ul.replaceChildren();
j.q.forEach((t,i)=>{const li=document.createElement('li'),s=document.createElement('span');s.textContent=t;
li.append(s,btn('Edit',()=>editQ(i,t)),btn('Delete',()=>delQ(i),'d'));ul.append(li)});$('#qc').textContent=j.q.length+'/'+j.max}
async function loadQuotes(){const j=await api('/api/quotes');if(j)renderQ(j)}
async function addQ(){const t=$('#qt').value.trim();if(!t)return;const j=await api('/api/quotes',{op:'add',text:t});if(j){$('#qt').value='';renderQ(j)}}
async function editQ(i,t){const n=prompt('Edit quote (max 110 characters)',t);if(n===null)return;const j=await api('/api/quotes',{op:'edit',i:i,text:n});if(j)renderQ(j)}
async function delQ(i){if(!confirm('Delete this quote?'))return;const j=await api('/api/quotes',{op:'delete',i:i});if(j)renderQ(j)}
async function tick(){const j=await api('/api/state');if(j)render(j)}
const CS=['Not logged in','Connecting...','Connected','Problem'];
async function loadTodos(){const j=await api('/api/todos');if(j)renderT(j)}
function renderT(j){const ul=$('#tl');ul.replaceChildren();
j.t.forEach((x,i)=>{const li=document.createElement('li'),c=document.createElement('input');c.type='checkbox';c.checked=!!x.d;c.onchange=()=>tod('toggle',i);
const s=document.createElement('span');s.textContent=x.x;if(x.d)s.style.textDecoration='line-through';
li.append(c,s,btn('Delete',()=>tod('delete',i),'d'));ul.append(li)});$('#tc').textContent=j.t.length+'/8'}
async function tod(op,i){const j=await api('/api/todos',{op:op,i:i});if(j)renderT(j)}
async function addT(){const t=$('#tt').value.trim();if(!t)return;const j=await api('/api/todos',{op:'add',text:t});if(j){$('#tt').value='';renderT(j)}}
async function loadChat(){const j=await api('/api/chat');if(!j)return;
$('#cst').textContent=CS[j.status]+(j.user?' as @'+j.user:'')+(j.err?' - '+j.err:'');
const u=$('#cun');u.style.display=(j.status==2&&j.unread)?'inline-block':'none';u.textContent=j.unread+' unread';
$('#clf').style.display=j.user?'none':'block';$('#clo').style.display=j.user?'inline-block':'none'}
async function chatLogin(e){e.preventDefault();if(!pin())return false;
const j=await api('/api/chat/login',{user:$('#cu').value,pass:$('#cp').value},PIN);$('#cp').value='';
if(j){toast('Logging in...');setTimeout(loadChat,1500);setTimeout(loadChat,5000)}return false}
async function chatLogout(){if(!pin())return;const j=await api('/api/chat/logout',{},PIN);if(j){toast('Logged out');loadChat()}}
async function loadWifi(){if(!pin())return;const j=await api('/api/wifi',null,PIN);if(!j)return;
$('#wcur').textContent=j.on?(j.cur?'Connected to '+j.cur:'Not connected'):'Wi-Fi is switched off';
const ul=$('#wl');ul.replaceChildren();
j.slots.forEach((n,i)=>{const li=document.createElement('li'),s=document.createElement('span');s.textContent=(i+1)+'. '+(n||'(empty)');
li.append(s,btn(n?'Replace':'Add',()=>setW(i)));if(n)li.append(btn('Delete',()=>delW(i),'d'));ul.append(li)})}
async function setW(i){const n=prompt('Network name (SSID)');if(!n)return;const p=prompt('Password (empty = open network)')||'';
const j=await api('/api/wifi',{op:'set',slot:i,ssid:n,pass:p},PIN);if(j){toast('Saved');loadWifi()}}
async function delW(i){if(!confirm('Delete this network?'))return;const j=await api('/api/wifi',{op:'delete',slot:i},PIN);if(j)loadWifi()}
tick();loadStats();loadQuotes();loadTodos();loadChat();setInterval(tick,1000);setInterval(loadStats,30000);setInterval(loadTodos,15000);setInterval(loadChat,10000);
const DN=['Mon','Tue','Wed','Thu','Fri','Sat','Sun'];
function row(txt,btns){const li=document.createElement('li');const s=document.createElement('span');s.textContent=txt;li.append(s);for(const[b,f]of btns){const x=document.createElement('button');x.className='btn s';x.textContent=b;x.onclick=f;li.append(x)}return li}
const p2=n=>String(n).padStart(2,'0');
async function loadDev(){const j=await api('/api/dev');if(!j)return;
$('#al').replaceChildren(...j.alarms.map(a=>row(p2(a.h)+':'+p2(a.m)+'  '+(a.on?'ON':'off')+'  '+(a.d?DN.filter((_,k)=>a.d>>k&1).join(','):'once')+'  '+a.l,[[a.on?'Turn off':'Turn on',()=>setAl(a,{on:a.on?0:1})],['Delete',()=>setAl(a,{del:1})]])));
$('#rl').replaceChildren(...j.rems.map(r=>row(new Date(r.w*1000).toLocaleString()+'  '+r.t+(r.done?' (done)':''),[['Delete',()=>api('/api/rem',{i:r.i,del:1}).then(loadDev)]])));
$('#bl').replaceChildren(...(j.books||[]).map(n=>row(n,[['Delete',()=>delBook(n)]])));
$('#ml').replaceChildren(...j.music.map(n=>row(n,[['Delete',()=>delMusic(n)]])));
$('#mst').textContent=!j.musicOn?'Music is switched off in this firmware build':!j.sd?'No microSD card detected on the device':j.music.length+' song(s)'}
async function setAl(a,o){const j=await api('/api/alarm',Object.assign({i:a.i,h:a.h,m:a.m,d:a.d,on:a.on,tone:a.tone,l:a.l},o));if(j)loadDev()}
async function addAl(){const t=$('#at').value;if(!t)return;const[h,m]=t.split(':');let d=0;document.querySelectorAll('#ad input:checked').forEach(c=>d|=1<<c.value);
const j=await api('/api/alarm',{i:-1,h:+h,m:+m,d,on:1,tone:0,l:$('#al_l').value});if(j){loadDev();toast('Alarm added')}}
async function addRem(){const v=$('#rt').value,t=$('#rx').value;if(!v||!t)return;const w=Math.floor(new Date(v).getTime()/1000);
const j=await api('/api/rem',{i:-1,w,t});if(j){loadDev();toast('Reminder added')}}
async function delMusic(n){if(!confirm('Delete '+n+'?')||!pin())return;const j=await api('/api/music/del',{f:n},PIN);if(j)loadDev()}
async function delBook(n){if(!confirm('Delete '+n+'?')||!pin())return;const j=await api('/api/book/del',{f:n},PIN);if(j)loadDev()}
async function sendFile(url,file){
 if(uploading16){toast('Wait for the current upload');return false}
 uploading16=true;
 const status=document.createElement('div');
 status.style.cssText='position:fixed;bottom:20px;left:5%;background:#ffda42;color:black;padding:12px;z-index:99999';
 document.body.appendChild(status);
 const post=async(path,body)=>{
  const r=await fetch('/api/transfer/'+path,{method:'POST',headers:{'X-FocusOS':'1','X-FocusOS-Pin':PIN},body});
  const j=await r.json();if(!r.ok){if(r.status===401)PIN='';throw Error(j.error||'Upload rejected')}return j
 };
 try{
  status.textContent='Preparing microSD…';
  const {id}=await post('start',new URLSearchParams({kind:url.includes('/book/')?'book':'music',name:file.name,size:file.size}));
  for(let at=0;at<file.size;){
   const bytes=new Uint8Array(await file.slice(at,at+3072).arrayBuffer());
   const reply=await post('write?id='+id+'&at='+at,btoa(String.fromCharCode(...bytes)));
   if(reply.id!==id||reply.offset!==at+bytes.length)throw Error('Upload offset mismatch');
   at=reply.offset;status.textContent='Uploading '+Math.floor(at*100/file.size)+'%';
  }
  return true
 }catch(e){toast(e.message||'Upload interrupted');return false}
 finally{status.remove();uploading16=false}
}
async function upMusic(){const f=$('#mf').files[0];if(!f||!pin())return;toast('Uploading '+f.name+'...');if(await sendFile('/api/music/up',f)){toast('Uploaded');loadDev()}}
async function mkBook(){
const f=$('#bf').files[0];if(!f){toast('Choose a .txt file first');return}if(!pin())return;
let name=($('#bn').value||f.name.replace(/\.[^.]+$/,'')).replace(/[^A-Za-z0-9_-]+/g,'_').replace(/^_+|_+$/g,'').slice(0,28)||'book';
const size=+$('#bs').value,W=320,H=176,LH=Math.round(size*1.4),PAD=6,LINES=Math.floor((H-6)/LH),st=$('#bst');
const font=size+'px "Noto Sans Bengali","Kalpurush","SolaimanLipi","Siyam Rupali","Nirmala UI","Vrinda","Bangla Sangam MN","Shonar Bangla",system-ui,sans-serif';
try{await document.fonts.load(font,'\u0995')}catch(e){}
const text=(await f.text()).replace(/\r/g,'').replace(/\ufeff/g,'');
const cv=$('#bpv'),x=cv.getContext('2d',{willReadFrequently:true});x.font=font;x.textBaseline='top';
const paras=text.split(/\n\s*\n/).map(p=>p.replace(/\s*\n\s*/g,' ').trim()).filter(Boolean),lines=[];
for(const p of paras){let cur='';for(const w of p.split(/\s+/)){const t=cur?cur+' '+w:w;if(x.measureText(t).width<=W-2*PAD)cur=t;else{if(cur)lines.push(cur);cur=w}}if(cur)lines.push(cur);lines.push('')}
const pages=[];for(let i=0;i<lines.length;i+=LINES){const pg=lines.slice(i,i+LINES);while(pg.length&&pg[0]==='')pg.shift();if(pg.length)pages.push(pg)}
if(!pages.length){toast('The file is empty');return}if(pages.length>60000){toast('Book too long');return}
const PS=W*H/4,buf=new Uint8Array(8+pages.length*PS);buf.set([70,68,66,49,pages.length&255,pages.length>>8,0,0]);
for(let n=0;n<pages.length;n++){x.fillStyle='#fff';x.fillRect(0,0,W,H);x.fillStyle='#000';
pages[n].forEach((l,i)=>x.fillText(l,PAD,3+i*LH));
const d=x.getImageData(0,0,W,H).data;let o=8+n*PS;
for(let p=0;p<W*H;p+=4){buf[o++]=((255-d[p*4]>>6)<<6)|((255-d[p*4+4]>>6)<<4)|((255-d[p*4+8]>>6)<<2)|(255-d[p*4+12]>>6)}
if(n==0){const pv=x.getImageData(0,0,W,H);}
if(n%10==0){st.textContent='Rendering page '+(n+1)+' / '+pages.length;await new Promise(r=>setTimeout(r))}}
x.fillStyle='#fff';x.fillRect(0,0,W,H);x.fillStyle='#000';pages[0].forEach((l,i)=>x.fillText(l,PAD,3+i*LH));
st.textContent=pages.length+' pages, '+(buf.length/1048576).toFixed(1)+' MB. Uploading...';
const ok=await sendFile('/api/book/up',new File([buf],name+'.bkp'));
st.textContent=ok?'Done! Open Apps > Books on the device.':'Upload failed';if(ok){toast('Book uploaded');loadDev()}}

// PDF -> FocusDroid FDB3 pack. Conversion runs in the browser/PC, not on the ESP32.
// FDB3 header: magic[4], pageCount u16, zoomFactor u8 (=4), flags u8 (=3), indexBytes u32.
// Then pageCount absolute u32 record offsets. Each record: cols, rows, zoomFactor, reserved,
// one full-page 2-bpp image, followed by cols*rows 320x176 close-up 2-bpp images.
// New zoom tiles are rendered at 4x the fitted full-page scale for comfortable reading.
let pdfJsPromise=null;
async function getPdfJs(){
  if(!pdfJsPromise){
    pdfJsPromise=import('https://cdn.jsdelivr.net/npm/pdfjs-dist@6.5.438/build/pdf.mjs').then(lib=>{
      lib.GlobalWorkerOptions.workerSrc='https://cdn.jsdelivr.net/npm/pdfjs-dist@6.5.438/build/pdf.worker.mjs';
      return lib;
    }).catch(err=>{pdfJsPromise=null;throw new Error('Could not load the PDF converter. Check that this computer has internet access, then retry. '+err.message)});
  }
  return pdfJsPromise;
}
function pdfPack2bpp(canvas,out,offset){
  const ctx=canvas.getContext('2d',{willReadFrequently:true});
  const rgba=ctx.getImageData(0,0,320,176).data;
  let o=offset;
  for(let p=0;p<320*176;p+=4){
    let packed=0;
    for(let k=0;k<4;k++){
      const i=(p+k)*4;
      const gray=Math.round(0.299*rgba[i]+0.587*rgba[i+1]+0.114*rgba[i+2]);
      const q=Math.max(0,Math.min(3,Math.round((255-gray)*3/255)));
      packed|=q<<(6-k*2);
    }
    out[o++]=packed;
  }
}
function whiteCanvas(w,h){const c=document.createElement('canvas');c.width=w;c.height=h;const x=c.getContext('2d');x.fillStyle='#fff';x.fillRect(0,0,w,h);return c}
function pdfFitScale(base){return Math.min(320/base.width,176/base.height)}
function pdfZoomSpec(base){
  let scale=pdfFitScale(base)*4.0;
  let vp=base; let cols=1,rows=1;
  for(let attempt=0;attempt<30;attempt++){
    vp={width:base.width*scale,height:base.height*scale};
    cols=Math.max(1,Math.ceil(vp.width/320));
    rows=Math.max(1,Math.ceil(vp.height/176));
    if(cols<=6&&rows<=8)break;
    const factor=Math.min(6/cols,8/rows)*0.98;
    scale*=Math.max(0.5,Math.min(0.95,factor));
  }
  return {scale,cols:Math.min(6,cols),rows:Math.min(8,rows)};
}
async function renderPdfFull(page,baseViewport){
  const scale=pdfFitScale(baseViewport);
  const vp=page.getViewport({scale});
  const src=whiteCanvas(Math.max(1,Math.ceil(vp.width)),Math.max(1,Math.ceil(vp.height)));
  await page.render({canvasContext:src.getContext('2d'),viewport:vp}).promise;
  const dst=whiteCanvas(320,176),dx=dst.getContext('2d');
  dx.drawImage(src,(320-vp.width)/2,(176-vp.height)/2);
  src.width=src.height=1;
  return dst;
}
async function renderPdfZoomCanvas(page,baseViewport,spec){
  const vp=page.getViewport({scale:spec.scale});
  const w=Math.max(1,Math.ceil(vp.width)),h=Math.max(1,Math.ceil(vp.height));
  const canvas=whiteCanvas(w,h);
  await page.render({canvasContext:canvas.getContext('2d'),viewport:vp}).promise;
  return canvas;
}
async function mkPdfBook(){
  const file=$('#pdfFile').files[0],status=$('#pdfStatus');
  if(!file){toast('Choose a PDF file first');return}
  if(!/\.pdf$/i.test(file.name)){toast('Please choose a .pdf file');return}
  if(!pin())return;
  const name=($('#pdfName').value||file.name.replace(/\.pdf$/i,'')).replace(/[^A-Za-z0-9_-]+/g,'_').replace(/^_+|_+$/g,'').slice(0,28)||'pdf_book';
  const PS=320*176/4,HEADER=12,ZOOM=4,MAX_TILES=48;
  let pdf=null;
  try{
    status.textContent='Loading PDF renderer...';
    const pdfjs=await getPdfJs();
    status.textContent='Opening '+file.name+'...';
    const data=new Uint8Array(await file.arrayBuffer());
    pdf=await pdfjs.getDocument({data,useSystemFonts:true,isEvalSupported:false}).promise;
    if(!pdf.numPages||pdf.numPages>60000)throw new Error('This PDF has an unsupported page count.');

    // First pass reads dimensions only, so the variable-size record index can be allocated exactly.
    const specs=[];let totalBytes=HEADER+pdf.numPages*4;
    for(let n=1;n<=pdf.numPages;n++){
      const page=await pdf.getPage(n),base=page.getViewport({scale:1});
      const spec=pdfZoomSpec(base),tiles=spec.cols*spec.rows;
      if(tiles<1||tiles>MAX_TILES)throw new Error('A PDF page needs too many zoom tiles. Try exporting that page separately.');
      specs.push({spec,base:{width:base.width,height:base.height},tiles});
      totalBytes+=4+(1+tiles)*PS;
      page.cleanup();
      if(totalBytes>45*1024*1024)throw new Error('The converted book would exceed 45 MB. Split the PDF into smaller files.');
      if(n%20===0)await new Promise(resolve=>setTimeout(resolve,0));
    }

    const out=new Uint8Array(totalBytes),view=new DataView(out.buffer);
    out.set([70,68,66,51,pdf.numPages&255,(pdf.numPages>>8)&255,ZOOM,3]);
    view.setUint32(8,pdf.numPages*4,true);
    let record=HEADER+pdf.numPages*4;
    const preview=$('#pdfPreview');

    for(let n=1;n<=pdf.numPages;n++){
      const info=specs[n-1],page=await pdf.getPage(n);
      view.setUint32(HEADER+(n-1)*4,record,true);
      out[record]=info.spec.cols;out[record+1]=info.spec.rows;out[record+2]=ZOOM;out[record+3]=0;

      const full=await renderPdfFull(page,info.base);
      pdfPack2bpp(full,out,record+4);
      if(n===1){const ctx=preview.getContext('2d');ctx.clearRect(0,0,320,176);ctx.drawImage(full,0,0)}
      full.width=full.height=1;

      const zoomCanvas=await renderPdfZoomCanvas(page,info.base,info.spec);
      for(let t=0;t<info.tiles;t++){
        const col=t%info.spec.cols,row=Math.floor(t/info.spec.cols);
        const tile=whiteCanvas(320,176),ctx=tile.getContext('2d');
        const sx=col*320,sy=row*176,sw=Math.max(0,Math.min(320,zoomCanvas.width-sx)),sh=Math.max(0,Math.min(176,zoomCanvas.height-sy));
        if(sw>0&&sh>0)ctx.drawImage(zoomCanvas,sx,sy,sw,sh,0,0,sw,sh);
        pdfPack2bpp(tile,out,record+4+(1+t)*PS);
        tile.width=tile.height=1;
      }
      zoomCanvas.width=zoomCanvas.height=1;
      page.cleanup();
      record+=4+(1+info.tiles)*PS;
      status.textContent='Rendering page '+n+' / '+pdf.numPages+' · '+(totalBytes/1048576).toFixed(1)+' MB · 4x zoom';
      await new Promise(resolve=>setTimeout(resolve,0));
    }
    status.textContent='Uploading '+pdf.numPages+' pages ('+(out.length/1048576).toFixed(1)+' MB)...';
    const ok=await sendFile('/api/book/up',new File([out],name+'.bkp',{type:'application/octet-stream'}));
    status.textContent=ok?'PDF converted with 4x zoom and uploaded. Open Apps > Books on the CYD.':'Upload failed; check the device PIN, microSD card and Wi-Fi.';
    if(ok){toast('PDF uploaded with 4x zoom');loadDev()}
  }catch(err){status.textContent='PDF conversion failed: '+(err&&err.message?err.message:String(err));toast('PDF conversion failed')}
  finally{if(pdf){try{await pdf.destroy()}catch(e){}}}
}
async function saveAppLocation(){
  const name=$('#appLocName').value.trim(),lat=$('#appLocLat').value,lon=$('#appLocLon').value,key=$('#appLocKey').value.trim();
  if(!name||lat===''||lon===''){toast('Enter location name and coordinates');return}
  if(!pin())return;
  $('#appLocStatus').textContent='Saving...';
  const body=new URLSearchParams({name,lat,lon,key});
  try{const r=await fetch('/api/location',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','X-FocusOS':'1','X-FocusOS-Pin':PIN},body});const j=await r.json();
    if(!r.ok){$('#appLocStatus').textContent=j.error||'Save failed';toast(j.error||'Save failed');if(r.status===401)PIN='';return}
    $('#appLocKey').value='';$('#appLocStatus').textContent='Saved. Open Apps > Weather or Map on the CYD.';toast('Weather + Map settings saved');
  }catch(e){$('#appLocStatus').textContent='Connection failed';toast('Could not save settings')}
}
const RTW=['06:00-08:00', '08:00-10:00', '10:00-12:00', '12:00-14:00', '14:00-16:00', '16:00-18:00', '18:00-20:00', '20:00-22:00'],RTK=['Core','Tuition','BGS','Lang','Rest','Test'];
async function loadRoutineFull(){const j=await api('/api/routine?full=1');if(!j||!j.days)return;const d=+$('#rtDay').value||0,ul=$('#rtList');ul.replaceChildren();
(j.days[d]||[]).forEach((x,s)=>{const li=document.createElement('li'),t=document.createElement('span');t.className='slot';const tm=document.createElement('b'),topic=document.createElement('span'),desc=document.createElement('small');tm.textContent=RTW[s];topic.textContent=x.s;desc.textContent=RTK[x.k]+' · '+x.d;topic.append(desc);t.append(tm,topic);
li.append(t,btn('Edit',()=>editRt(d,s,x)),btn('Reset',()=>resetRt(d,s),'d'));ul.append(li)})}
async function editRt(d,s,x){if(!pin())return;const subj=prompt('Subject (max 22 chars)',x.s);if(subj===null)return;const det=prompt('Detail / topic (max 34 chars)',x.d);if(det===null)return;const k=prompt('Category: 0=Core, 1=Tuition, 2=BGS, 3=Lang, 4=Rest, 5=Test',String(x.k));if(k===null)return;
const j=await api('/api/routine',{op:'set',d,s,subj,det,k},PIN);if(j){loadNow();toast('Slot saved');loadRoutineFull()}}
async function resetRt(d,s){if(!pin())return;const j=await api('/api/routine',{op:'reset',d,s},PIN);if(j){loadNow();toast('Slot reset');loadRoutineFull()}}
async function resetAllRoutine(){if(!confirm('Reset all custom routine edits?')||!pin())return;const j=await api('/api/routine',{op:'resetall'},PIN);if(j){loadNow();toast('All slots reset');loadRoutineFull()}}
function showView(i){
 const nav=document.querySelectorAll('.nav'); nav.forEach((n,k)=>{n.classList.toggle('active',k===i);n.setAttribute('aria-pressed',String(i===k))});
 document.querySelectorAll('.grid').forEach((v,k)=>v.hidden=k!==i);$('h1').textContent=nav[i].textContent;
 if(i===1)loadRoutineFull();if(i===2)loadStats();if(i===0)loadNow();window.scrollTo(0,0)
}
async function loadNow(){const j=await api('/api/routine');if(!j)return;
 $('#when').textContent=(j.active?'Now':'Next')+'  ·  '+j.day+'  ·  '+j.slot;
 $('#subject').textContent=j.subject;$('#detail').textContent=j.detail;
 $('#exam').textContent=j.daysLeft>=0?'SSC D−'+j.daysLeft+'  →':'Routine →';
}
$('#rtDay').value=String((new Date().getDay()+1)%7);
showView(0);loadDev();setInterval(loadDev,20000);setInterval(loadNow,60000);

</script></body></html>)solarweb";
