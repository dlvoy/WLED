#pragma once

/*
 * Calibration wizard page for the ClapControl usermod, served at GET /clap
 * (see clap_control.cpp setup()). Self-contained: no external requests, no
 * build-pipeline involvement — this string is compiled straight into the
 * usermod and served with request->send_P(). Talks to the device only via
 * GET /clap/d (telemetry poll, ~5 Hz) and GET /clap/c (commands).
 *
 * Kept as plain, uncompressed, human-editable text rather than being run
 * through WLED's cdata.js gzip pipeline — editable without a JS toolchain,
 * and the usermod stays self-contained (see readme.md).
 */

const char CLAP_PAGE[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Clap Control &mdash; Calibration</title>
<style>
  :root {
    --bg:#111; --panel:#1b1b1b; --edge:#333; --fg:#eee; --dim:#999;
    --accent:#2b8fd6; --good:#3ac569; --bad:#e0553f; --warn:#e0a83f;
  }
  * { box-sizing:border-box; }
  body {
    margin:0; padding:20px 14px 60px; background:var(--bg); color:var(--fg);
    font:15px/1.4 -apple-system,Segoe UI,Roboto,Helvetica,Arial,sans-serif;
  }
  .wrap { max-width:640px; margin:0 auto; }
  h1 { font-size:1.3em; margin:0 0 4px; }
  h1 a { color:var(--dim); font-size:0.6em; float:right; }
  p.sub { color:var(--dim); margin:0 0 20px; }
  .banner {
    background:#402525; border:1px solid var(--bad); color:#fbb;
    padding:10px 12px; border-radius:6px; margin-bottom:16px;
  }
  .banner a { color:#fff; }
  .hidden { display:none !important; }

  .rail { display:flex; align-items:center; margin:0 0 22px; }
  .rail .dot {
    display:flex; flex-direction:column; align-items:center; gap:4px; flex:0 0 auto;
  }
  .rail .dot span {
    width:28px; height:28px; border-radius:50%; background:#222; border:2px solid var(--edge);
    display:flex; align-items:center; justify-content:center; font-size:0.85em; color:var(--dim);
  }
  .rail .dot label { font-size:0.7em; color:var(--dim); }
  .rail .dot.active span { border-color:var(--accent); color:#fff; background:#173a52; }
  .rail .dot.active label { color:var(--fg); }
  .rail .dot.done span { border-color:var(--good); background:#154023; color:#fff; }
  .rail .ln { flex:1 1 auto; height:2px; background:var(--edge); margin:0 2px 18px; }
  .rail .ln.done { background:var(--good); }

  .panel {
    background:var(--panel); border:1px solid var(--edge); border-radius:8px;
    padding:18px; margin-bottom:14px;
  }
  .panel h2 { margin:0 0 6px; font-size:1.05em; }
  .panel p.instr { color:var(--dim); margin:0 0 14px; }

  .row { display:flex; gap:8px; align-items:center; flex-wrap:wrap; margin:10px 0; }
  button {
    background:#252525; color:var(--fg); border:1px solid var(--edge); border-radius:5px;
    padding:8px 16px; font-size:0.95em; cursor:pointer;
  }
  button:hover:not(:disabled) { border-color:var(--accent); }
  button:disabled { opacity:0.4; cursor:default; }
  button.primary { background:var(--accent); border-color:var(--accent); color:#fff; }
  button.primary:hover:not(:disabled) { filter:brightness(1.1); }
  button.danger { background:var(--bad); border-color:var(--bad); color:#fff; }

  .meter { background:#0c0c0c; border:1px solid var(--edge); border-radius:4px; height:22px; position:relative; overflow:hidden; margin:10px 0; }
  .meter .bar { position:absolute; left:0; top:0; bottom:0; background:var(--accent); width:0%; transition:width 60ms linear; }
  .meter .mark { position:absolute; top:0; bottom:0; width:2px; background:var(--warn); }
  .meter .mark.floor { background:var(--dim); }
  .meter .lbl { position:absolute; right:6px; top:2px; font-size:0.75em; color:#fff; text-shadow:0 0 3px #000; }

  .hist { display:flex; align-items:flex-end; gap:2px; height:60px; margin:10px 0; }
  .hist div { flex:1 1 auto; background:var(--accent); opacity:0.7; min-height:1px; border-radius:2px 2px 0 0; }

  .dot2 {
    display:inline-block; width:16px; height:16px; border-radius:50%; vertical-align:middle;
    background:#444; border:2px solid var(--edge); transition:background 80ms, border-color 80ms, box-shadow 80ms;
  }
  .dot2.hot { background:var(--bad); border-color:var(--bad); box-shadow:0 0 8px var(--bad); }

  .livegraph {
    position:relative; display:flex; align-items:flex-end; gap:1px; height:80px;
    background:#0c0c0c; border:1px solid var(--edge); border-radius:4px; margin:10px 0; overflow:hidden;
  }
  .livegraph .bar { flex:0 0 4px; background:var(--accent); min-height:1px; }
  .livegraph .thr { position:absolute; left:0; right:0; height:0; border-top:1px dashed var(--warn); }
  .livegraph .thr span { position:absolute; left:2px; top:-14px; font-size:0.65em; color:var(--warn); white-space:nowrap; }

  .countdown { font-size:2.6em; text-align:center; color:var(--accent); margin:16px 0; font-weight:600; }

  .hands { display:flex; gap:10px; margin:10px 0; font-size:1.8em; }
  .hands .h { opacity:0.25; transition:opacity 150ms; }
  .hands .h.on { opacity:1; }
  .hands .extra { font-size:0.5em; align-self:center; color:var(--dim); }

  .bursts { font-size:0.85em; color:var(--dim); margin-top:6px; }
  .bursts .bline { margin:2px 0; }
  .bursts .bline b { color:var(--fg); }

  table.res { width:100%; border-collapse:collapse; font-size:0.9em; margin:10px 0; }
  table.res th, table.res td { padding:6px 8px; border-bottom:1px solid var(--edge); text-align:left; }
  table.res th { color:var(--dim); font-weight:normal; font-size:0.85em; }
  table.res td.cur { color:var(--dim); }
  table.res input[type=text] { width:70px; background:#0c0c0c; color:var(--fg); border:1px solid var(--edge); border-radius:4px; padding:4px 6px; }
  table.res input[type=checkbox] { transform:scale(1.2); }

  .note { font-size:0.85em; color:var(--dim); margin:6px 0; }
  .warn { color:var(--warn); }
  .bad { color:var(--bad); }
  .good { color:var(--good); }

  .gapbar { position:relative; height:34px; background:#0c0c0c; border:1px solid var(--edge); border-radius:4px; margin:10px 0; }
  .gapbar .win { position:absolute; top:0; bottom:0; background:#173a2a; border-left:1px solid var(--good); border-right:1px solid var(--good); }
  .gapbar .gap { position:absolute; top:6px; width:3px; height:22px; border-radius:2px; }
  .gapbar .gap.hit { background:var(--good); }
  .gapbar .gap.miss { background:var(--bad); }
  .gapbar .scale { position:absolute; bottom:-16px; font-size:0.7em; color:var(--dim); }

  a.back { color:var(--dim); text-decoration:none; }
  a.back:hover { color:var(--fg); }
</style>
</head>
<body>
<div class="wrap">
  <h1>Clap Control<a href="/settings/um">&lsaquo; Usermod Settings</a></h1>
  <p class="sub">Guided calibration &mdash; measures your room and your claps instead of asking you to guess.</p>

  <div id="enBanner" class="banner hidden">
    ClapControl is disabled. Enable it on <a href="/settings/um">Usermod Settings</a>, save, then reload this page.
  </div>
  <div id="aokBanner" class="banner hidden">
    No audio data from AudioReactive. Make sure the AudioReactive usermod is enabled and the microphone is working.
  </div>

  <div class="rail" id="rail">
    <div class="dot" data-n="1"><span>1</span><label>Noise</label></div>
    <div class="ln" data-n="1"></div>
    <div class="dot" data-n="2"><span>2</span><label>Clap</label></div>
    <div class="ln" data-n="2"></div>
    <div class="dot" data-n="3"><span>3</span><label>Slow</label></div>
    <div class="ln" data-n="3"></div>
    <div class="dot" data-n="4"><span>4</span><label>Fast</label></div>
    <div class="ln" data-n="4"></div>
    <div class="dot" data-n="5"><span>&#10003;</span><label>Finish</label></div>
  </div>

  <!-- Step 1: background noise -->
  <section class="panel" id="p1">
    <h2>1. Background noise</h2>
    <p class="instr">Stay quiet (or let the room be as it normally is &mdash; fan, TV, typing) and press Start for at least 5 seconds.</p>
    <div class="row">
      <button id="p1start" class="primary">Start</button>
      <button id="p1stop" disabled>Stop</button>
      <span class="note" id="p1elapsed"></span>
    </div>
    <div class="meter"><div class="bar" id="p1bar"></div><div class="lbl" id="p1lbl">&mdash;</div></div>
    <div class="hist" id="p1hist"></div>
    <p class="note" id="p1stats">avg &mdash; &nbsp; min &mdash; &nbsp; max &mdash;</p>
    <p class="note bad hidden" id="p1warn">Measure at least 5 seconds before continuing.</p>
    <div class="row"><span></span><button class="primary" id="p1next" disabled>Next</button></div>
  </section>

  <!-- Step 2: clap level -->
  <section class="panel hidden" id="p2">
    <h2>2. Clap level</h2>
    <p class="instr" id="p2instr">Press Start, then clap normally about 5&ndash;8 times with a pause between each, the way you'd clap in real use. The dot lights up red when the level gets close to your loudest clap so far; a clap has duration, so watch the dot rather than trying to count flashes.</p>
    <div class="row">
      <button id="p2start" class="primary">Start</button>
      <button id="p2stop" disabled>Stop</button>
      <span class="dot2" id="p2dot"></span>
      <span class="note" id="p2stats"></span>
    </div>
    <div class="livegraph" id="p2graph"></div>
    <div class="meter hidden" id="p2meterWrap"><div class="bar" id="p2bar"></div><div class="mark" id="p2mark"></div><div class="lbl" id="p2lbl">&mdash;</div></div>
    <p class="note bad hidden" id="p2warn">Not enough separation between your claps and the background &mdash; try clapping louder or closer to the mic.</p>
    <div class="row"><a class="back" id="p2back">&lsaquo; Back</a><button class="primary" id="p2next" disabled>Next</button></div>
  </section>

  <!-- Step 3: slow claps -->
  <section class="panel hidden" id="p3">
    <h2>3. Slow claps</h2>
    <p class="instr">Press Start, then clap 3 times as <b>slowly</b> as you'd ever want counted as one burst. Repeat the 3-clap burst about 3 times, pausing well over a second between repeats. There's a 3-second countdown after Start before measurement begins &mdash; get your hands ready.</p>
    <div class="row">
      <button id="p3start" class="primary">Start</button>
      <button id="p3stop" disabled>Stop</button>
    </div>
    <div class="countdown hidden" id="p3cd"></div>
    <div class="hands" id="p3hands"></div>
    <div class="bursts" id="p3bursts"></div>
    <p class="note bad hidden" id="p3warn">Need at least 2 completed bursts (2+ claps each) to continue.</p>
    <div class="row"><a class="back" id="p3back">&lsaquo; Back</a><button class="primary" id="p3next" disabled>Next</button></div>
  </section>

  <!-- Step 4: fast claps -->
  <section class="panel hidden" id="p4">
    <h2>4. Fast claps</h2>
    <p class="instr">Press Start, then clap 3 times as <b>fast</b> as you can. Repeat about 3 times, pausing well over a second between repeats. There's a 3-second countdown after Start before measurement begins.</p>
    <div class="row">
      <button id="p4start" class="primary">Start</button>
      <button id="p4stop" disabled>Stop</button>
    </div>
    <div class="countdown hidden" id="p4cd"></div>
    <div class="hands" id="p4hands"></div>
    <div class="bursts" id="p4bursts"></div>
    <p class="note bad hidden" id="p4warn">Need at least 2 completed bursts (2+ claps each) to continue.</p>
    <div class="row"><a class="back" id="p4back">&lsaquo; Back</a><button class="primary" id="p4next" disabled>Next</button></div>
  </section>

  <!-- Step 5: results + live test -->
  <section class="panel hidden" id="p5">
    <h2>Results</h2>
    <p class="instr">Derived from your measurements. Edit any value before saving if you want &mdash; nothing changes on the device until you press Save.</p>
    <table class="res" id="resTable">
      <thead><tr><th>Setting</th><th>Current</th><th>Suggested</th></tr></thead>
      <tbody></tbody>
    </table>
    <div id="resWarnings"></div>
    <div class="row">
      <a class="back" id="p5back">&lsaquo; Back</a>
      <button class="primary" id="p5save">Save to device</button>
      <span class="note good hidden" id="p5saved">Saved.</span>
    </div>
    <p class="note">Action mapping (what N claps does) is unchanged &mdash; set it on <a href="/settings/um">Usermod Settings</a>.</p>
  </section>

  <section class="panel hidden" id="p6">
    <h2>Live test</h2>
    <p class="instr">Clap normally. Uses whatever is currently saved on the device (press Save above first if you just edited values).</p>
    <div class="row">
      <button id="testStart" class="primary">Start test</button>
      <button id="testStop" disabled>Stop test</button>
      <label class="note"><input type="checkbox" id="testAct"> actually perform the action</label>
    </div>
    <div class="meter"><div class="bar" id="tbar"></div><div class="mark floor" id="tfloor"></div><div class="mark" id="tthr"></div><div class="lbl" id="tlbl">&mdash;</div></div>
    <div class="hands" id="thands"></div>
    <p class="note" id="twould">&nbsp;</p>
    <div class="gapbar" id="tgapbar"></div>
    <p class="note">Green = accepted gap between claps. Red = burst ended here (too slow) or a new burst started. Claps closer together than the refractory (left edge) may be silently merged into one and won't show as a separate event.</p>
  </section>
</div>

<script>
(function(){
  "use strict";
  var seq = 0, poll = null, lastData = null;
  var step = 1;
  var measuring = false, measureStart = 0;
  var noise = null;                    // {avg,min,max,hi,hist,p95} snapshot from step 1
  var p2phase = 'idle';                // step 2: 'idle' | 'recording' | 'testing'
  var p2results = null;                // step 2: {maxNoise,avgSilence,threshold} once Stopped
  var slowEvents = [], fastEvents = []; // steps 3/4: flat list of {t,l,h}, t = ms since step start
  var results = null;                  // computed suggestion object
  var testEvents = [];
  var testActive = false;

  function $(id) { return document.getElementById(id); }
  function clamp(v,a,b) { return Math.max(a, Math.min(b, v)); }

  function api(path, params) {
    var qs = '';
    if (params) {
      var parts = [];
      for (var k in params) parts.push(k+'='+encodeURIComponent(params[k]));
      qs = '?' + parts.join('&');
    }
    return fetch(path+qs).then(function(r){ return r.json(); });
  }

  // ---- polling ----
  function startPoll() { stopPoll(); poll = setInterval(tick, 200); tick(); }
  function stopPoll() { if (poll) { clearInterval(poll); poll = null; } }
  document.addEventListener('visibilitychange', function() {
    if (document.hidden) stopPoll(); else if (measuring || testActive || (step === 2 && p2phase !== 'idle')) startPoll();
  });

  function tick() {
    api('/clap/d', {since:seq}).then(function(d){
      seq = d.seq;
      lastData = d;
      onData(d);
    })['catch'](function(){});
  }

  function onData(d) {
    $('enBanner').classList.toggle('hidden', !!d.en);
    $('aokBanner').classList.toggle('hidden', !d.en || !!d.aok);

    if (step === 1 && measuring) renderStep1(d);
    else if (step === 2 && p2phase !== 'idle') renderStep2(d);
    else if (step === 3 && measuring) renderBurstStep(d, 3, 2000);
    else if (step === 4 && measuring) renderBurstStep(d, 4, 1500);
    else if (testActive) renderTest(d);
  }

  // ---- mode helpers ----
  // extra: optional object of additional /clap/c params (e.g. {thr:87} for
  // steps 3/4, which need the fixed calibration threshold sent down too).
  function enterMode(m, extra) {
    var params = {m:m};
    if (extra) for (var k in extra) params[k] = extra[k];
    return api('/clap/c', params);
  }

  // ---- step 1: noise ----
  function renderMeter(barId, lblId, raw) {
    var pct = clamp(raw/255*100, 0, 100);
    $(barId).style.width = pct+'%';
    $(lblId).textContent = raw;
  }
  function renderHist(containerId, hist) {
    var max = Math.max.apply(null, hist.concat([1]));
    var el = $(containerId);
    el.innerHTML = '';
    hist.forEach(function(c){
      var d = document.createElement('div');
      d.style.height = (c/max*100)+'%';
      el.appendChild(d);
    });
  }
  function histPercentile(hist, p) {
    var total = hist.reduce(function(a,b){return a+b;},0);
    if (!total) return 0;
    var target = total*p, run = 0;
    for (var i=0;i<hist.length;i++) {
      run += hist[i];
      if (run >= target) return i*16+8;
    }
    return hist.length*16-8;
  }

  function renderStep1(d) {
    renderMeter('p1bar','p1lbl', d.raw);
    renderHist('p1hist', d.hist);
    $('p1stats').textContent = 'avg '+d.stat.avg+'  min '+d.stat.min+'  max '+d.stat.max+'  ('+d.stat.n+' samples)';
    var el = clamp((Date.now()-measureStart)/1000, 0, 999);
    $('p1elapsed').textContent = el.toFixed(1)+'s';
  }

  $('p1start').onclick = function() {
    $('p1warn').classList.add('hidden');
    measuring = true; measureStart = Date.now();
    $('p1start').disabled = true; $('p1stop').disabled = false; $('p1next').disabled = true;
    enterMode(1).then(startPoll);
  };
  $('p1stop').onclick = function() {
    measuring = false;
    $('p1start').disabled = false; $('p1stop').disabled = true;
    enterMode(0).then(function(){
      stopPoll();
      var elapsed = Date.now()-measureStart;
      if (elapsed >= 5000 && lastData && lastData.stat.n > 0) {
        noise = {
          avg: lastData.stat.avg, min: lastData.stat.min, max: lastData.stat.max,
          hi: lastData.stat.hi, p95: histPercentile(lastData.hist, 0.95)
        };
        $('p1warn').classList.add('hidden');
        $('p1next').disabled = false;
      } else {
        $('p1warn').classList.remove('hidden');
        $('p1next').disabled = true;
      }
    });
  };
  $('p1next').onclick = function(){ goStep(2); };

  // ---- step 2: clap level ----
  // Redesigned around a hard lesson from the first version: a clap has
  // *duration* (its audible decay, plus room reverb, easily lasts longer
  // than a debounce timer), so trying to detect and count discrete claps
  // here — even with the edge-trigger fix used for real detection — means
  // guessing a threshold before one exists, which is exactly backwards for
  // a step whose job is to MEASURE the threshold. Instead this step just
  // watches the raw level continuously and tracks two numbers: the loudest
  // *sustained* level seen (maxNoise, a proxy for clap peak) and the typical
  // level the rest of the time (avgSilence, the median of the whole session
  // — claps are a small minority of total samples, so the median stays
  // anchored to the quiet gaps between them). No onset detection, no event
  // ring.
  //
  // Both numbers come from a histogram percentile rather than a running
  // min/max: a running max is pinned for the rest of the session by a
  // single stray sample (mic/ADC glitch, a single loud outlier unrelated to
  // clapping) — one bad sample among thousands and the whole measurement is
  // junk. The 97th percentile needs many samples above it to move, which a
  // real clap supplies (it lasts many sample periods) and a one-off glitch
  // does not.
  var GRAPH_LEN = 40;
  function initGraph(containerId) {
    var el = $(containerId);
    el.innerHTML = '';
    for (var i=0;i<GRAPH_LEN;i++) {
      var b = document.createElement('div'); b.className = 'bar'; b.style.height = '1%';
      el.appendChild(b);
    }
  }
  // Reuses a fixed pool of bar elements (create once, shift heights each
  // tick) instead of appending/removing a DOM node every poll — cheaper to
  // paint, and avoids a flex-layout recalculation on every single sample.
  function pushGraphBar(containerId, raw) {
    var bars = $(containerId).querySelectorAll('.bar');
    if (!bars.length) { initGraph(containerId); bars = $(containerId).querySelectorAll('.bar'); }
    for (var i=0;i<bars.length-1;i++) bars[i].style.height = bars[i+1].style.height;
    bars[bars.length-1].style.height = clamp(raw/255*100, 1, 100)+'%';
  }
  function setGraphThreshold(containerId, pct) {
    var el = $(containerId);
    var line = el.querySelector('.thr');
    if (!line) {
      line = document.createElement('div'); line.className = 'thr';
      var lbl = document.createElement('span'); lbl.textContent = 'trigger'; line.appendChild(lbl);
      el.appendChild(line);
    }
    line.style.bottom = clamp(pct,0,100)+'%';
  }
  function clearGraphThreshold(containerId) {
    var el = $(containerId), line = el.querySelector('.thr');
    if (line) el.removeChild(line);
  }
  function setDot(id, hot) { $(id).classList.toggle('hot', !!hot); }

  function renderStep2(d) {
    // peakHold (d.pk), not the bare instantaneous d.raw: a clap's peak lasts
    // tens of ms, so at a 5 Hz poll the instant value has a real chance of
    // landing in the gap *between* claps — that's what made the dot feel
    // laggy/unreliable rather than merely low-resolution.
    pushGraphBar('p2graph', d.pk);
    if (p2phase === 'recording') {
      var runMax = (d.hist && d.stat && d.stat.n > 20) ? histPercentile(d.hist, 0.97) : 0;
      setDot('p2dot', runMax > 0 && d.pk > runMax*0.6);
      $('p2stats').textContent = runMax > 0 ? ('loudest so far: ~'+runMax) : '';
    } else if (p2phase === 'testing' && p2results) {
      setDot('p2dot', d.pk > p2results.threshold);
      renderMeter('p2bar','p2lbl', d.pk);
    }
  }

  $('p2start').onclick = function() {
    p2phase = 'recording';
    p2results = null;
    initGraph('p2graph'); clearGraphThreshold('p2graph');
    $('p2meterWrap').classList.add('hidden');
    $('p2warn').classList.add('hidden');
    setDot('p2dot', false);
    $('p2stats').textContent = '';
    $('p2start').disabled = true; $('p2stop').disabled = false; $('p2next').disabled = true;
    enterMode(2).then(startPoll); // calReset() server-side — always, even on redo (see handleCommand)
  };
  $('p2stop').onclick = function() {
    $('p2start').disabled = false; $('p2stop').disabled = true;
    // Deliberately do NOT send m=0 here, and don't stop polling — clapping
    // should keep lighting the dot after Stop, using the threshold just
    // derived below, so the wizard can be sanity-checked right here before
    // moving on. calMode stays CAL_CLAP; dispatch stays suppressed.
    if (!lastData || !lastData.stat || !lastData.stat.n) {
      $('p2warn').textContent = 'No samples captured — try again.';
      $('p2warn').classList.remove('hidden');
      return;
    }
    var maxNoise = histPercentile(lastData.hist, 0.97);
    var avgSilence = histPercentile(lastData.hist, 0.5);
    if (maxNoise - avgSilence < 20) {
      $('p2warn').textContent = 'Not enough separation between your claps and the background — try clapping louder or closer to the mic.';
      $('p2warn').classList.remove('hidden');
      $('p2next').disabled = true;
      return;
    }
    $('p2warn').classList.add('hidden');
    var threshold = avgSilence + (maxNoise - avgSilence) * 0.35;
    p2results = {maxNoise:maxNoise, avgSilence:avgSilence, threshold:threshold};
    p2phase = 'testing';
    $('p2meterWrap').classList.remove('hidden');
    $('p2mark').style.left = clamp(threshold/255*100,0,100)+'%';
    setGraphThreshold('p2graph', threshold/255*100);
    $('p2stats').textContent = 'clap peak ~'+maxNoise+', background ~'+Math.round(avgSilence)+', trigger ~'+Math.round(threshold);
    $('p2next').disabled = false;
  };
  $('p2back').onclick = function(){ goStep(1); };
  $('p2next').onclick = function(){ goStep(3); };

  // ---- steps 3/4: burst gap measurement ----
  // Bursts are split client-side purely from onset-event timestamps, using a
  // generous split threshold — NOT from the device's live burst counter,
  // which is driven by the *current, not-yet-recalibrated* maxGap and would
  // cut a genuinely slow burst in half before we've measured what maxGap
  // should be.
  function burstsFromEvents(events, splitMs) {
    var bursts = [], cur = [], lastT = null;
    events.forEach(function(e){
      if (lastT !== null && (e.t - lastT) > splitMs) { if (cur.length) bursts.push(cur); cur = []; }
      cur.push(e); lastT = e.t;
    });
    if (cur.length) bursts.push(cur);
    return bursts;
  }
  function gapsIn(burst) {
    var g = [];
    for (var i=1;i<burst.length;i++) g.push(burst[i].t - burst[i-1].t);
    return g;
  }
  function renderHands(containerId, count) {
    var el = $(containerId);
    el.innerHTML = '';
    for (var i=0;i<3;i++) {
      var h = document.createElement('span');
      h.className = 'h' + (i < count ? ' on' : '');
      h.textContent = '👏';
      el.appendChild(h);
    }
    if (count > 3) { var extra = document.createElement('span'); extra.className='extra'; extra.textContent='+'+(count-3); el.appendChild(extra); }
  }
  function renderBurstsList(containerId, bursts) {
    var el = $(containerId);
    el.innerHTML = '';
    bursts.forEach(function(b, i){
      var g = gapsIn(b);
      var line = document.createElement('div');
      line.className = 'bline';
      line.innerHTML = 'Burst '+(i+1)+': <b>'+b.length+'</b> claps' + (g.length ? ', gaps ' + g.map(function(x){return x+'ms';}).join(', ') : '');
      el.appendChild(line);
    });
  }

  function renderBurstStep(d, n, splitMs) {
    var buf = (n===3) ? slowEvents : fastEvents;
    if (d.ev && d.ev.length) d.ev.forEach(function(e){ buf.push({t:e.t, l:e.l, h:e.h}); });
    var bursts = burstsFromEvents(buf, splitMs);
    var curCount = bursts.length ? bursts[bursts.length-1].length : 0;
    // If it's been a while since the last event, the "current" burst has
    // already settled — don't keep showing it as in-progress.
    var lastT = buf.length ? buf[buf.length-1].t : 0;
    var since = (Date.now() - measureStart) - lastT;
    if (buf.length && since > splitMs) curCount = 0;
    renderHands('p'+n+'hands', curCount);
    renderBurstsList('p'+n+'bursts', bursts);
  }

  // Steps 3/4 use a fixed onset threshold derived from step 1's already-
  // settled noise measurement (not a live, freshly-reset EMA — a few
  // seconds isn't enough for that to converge) — same spirit as the old
  // per-step "loose" threshold, but computed once from real data instead of
  // guessed, and sent to the device so it doesn't have to guess either.
  function thresholdFromStep1() {
    return Math.max(noise.p95*1.8 + 8, 12);
  }

  function startBurstStep(n, mode) {
    var buf; if (n===3) slowEvents = [] , buf = slowEvents; else fastEvents = [], buf = fastEvents;
    $('p'+n+'bursts').innerHTML = '';
    renderHands('p'+n+'hands', 0);
    $('p'+n+'warn').classList.add('hidden');
    measuring = true; measureStart = Date.now();
    $('p'+n+'start').disabled = true; $('p'+n+'stop').disabled = false; $('p'+n+'next').disabled = true;
    enterMode(mode, {thr: Math.round(thresholdFromStep1())}).then(startPoll); // calReset() server-side — always, even on redo
  }
  function stopBurstStep(n, splitMs) {
    measuring = false;
    $('p'+n+'start').disabled = false; $('p'+n+'stop').disabled = true;
    enterMode(0).then(function(){
      stopPoll();
      var buf = (n===3) ? slowEvents : fastEvents;
      var bursts = burstsFromEvents(buf, splitMs).filter(function(b){ return b.length >= 2; });
      renderBurstsList('p'+n+'bursts', bursts);
      if (bursts.length >= 2) { $('p'+n+'warn').classList.add('hidden'); $('p'+n+'next').disabled = false; }
      else { $('p'+n+'warn').classList.remove('hidden'); $('p'+n+'next').disabled = true; }
    });
  }

  // 3-second countdown before measurement actually starts: gives time to
  // get your hands ready without the click of pressing Start (or fumbling
  // afterward) getting captured as a spurious first "clap". Mic input is
  // inherently ignored during the countdown, since the device isn't told to
  // enter the calibration mode (and start recording) until it ends.
  function startBurstStepWithCountdown(n, mode) {
    $('p'+n+'start').disabled = true; $('p'+n+'stop').disabled = true; $('p'+n+'next').disabled = true;
    var cd = $('p'+n+'cd');
    var count = 3;
    cd.textContent = count;
    cd.classList.remove('hidden');
    var timer = setInterval(function(){
      count--;
      if (count > 0) { cd.textContent = count; }
      else {
        clearInterval(timer);
        cd.classList.add('hidden');
        startBurstStep(n, mode);
      }
    }, 1000);
  }

  $('p3start').onclick = function(){ startBurstStepWithCountdown(3, 3); };
  $('p3stop').onclick  = function(){ stopBurstStep(3, 2000); };
  $('p3back').onclick  = function(){ goStep(2); };
  $('p3next').onclick  = function(){ goStep(4); };

  $('p4start').onclick = function(){ startBurstStepWithCountdown(4, 4); };
  $('p4stop').onclick  = function(){ stopBurstStep(4, 1500); };
  $('p4back').onclick  = function(){ goStep(3); };
  $('p4next').onclick  = function(){ goStep(5); };

  // ---- results / derivation ----
  function computeResults() {
    var slowBursts = burstsFromEvents(slowEvents, 2000).filter(function(b){return b.length>=2;});
    var fastBursts = burstsFromEvents(fastEvents, 1500).filter(function(b){return b.length>=2;});
    var slowGaps = [].concat.apply([], slowBursts.map(gapsIn));
    var fastGaps = [].concat.apply([], fastBursts.map(gapsIn));
    var gapSlowMax = Math.max.apply(null, slowGaps);
    var gapFastMin = Math.min.apply(null, fastGaps);

    var warnings = [];

    var noiseP95 = noise.p95, noiseAvg = noise.avg;
    var maxNoise = p2results.maxNoise, avgSilence = p2results.avgSilence;
    // T2 is step 2's own trigger point (partway from its silence baseline up
    // to its loudest clap); clamp it against step 1's independently-measured
    // ambient ceiling and step 2's own peak so a noisy moment in either step
    // can't push the threshold somewhere unsafe.
    var tLow = noiseP95*2, tHigh = maxNoise*0.85;
    var T;
    if (tLow >= tHigh) {
      warnings.push({level:'bad', msg:'Claps are not clearly separable from the background noise (loudest ambient sample is close to your loudest clap). Try increasing SR_GAIN, moving the mic closer, or clapping harder.'});
      T = (tLow+tHigh)/2;
    } else {
      T = clamp(p2results.threshold, tLow, tHigh);
    }

    var thrFactor = 2.5;
    var thrOffset = Math.round(T - noiseAvg*thrFactor);
    if (thrOffset < 0) {
      thrFactor = clamp(T/Math.max(noiseAvg,1), 1.5, 12);
      thrOffset = 4;
    }

    var refractory = clamp(Math.round(gapFastMin*0.6), 40, 250);
    var maxGap = clamp(Math.round(gapSlowMax*1.35), 250, 2000);
    var windowMax = clamp(Math.round(gapSlowMax*3.2)+400, 1000, 5000);
    var cooldown = clamp(maxGap*2, 800, 3000);

    if (refractory >= maxGap) { maxGap = refractory + 150; warnings.push({level:'warn', msg:'Fast and slow clap timing overlapped — widened the settle gap so fast claps still register as separate claps.'}); }

    return {
      thrFactor: thrFactor, thrOffset: thrOffset, refractory: refractory,
      maxGap: maxGap, windowMax: windowMax, cooldown: cooldown,
      warnings: warnings,
      basis: {noiseAvg:noiseAvg, noiseP95:noiseP95, maxNoise:maxNoise, avgSilence:avgSilence, gapSlowMax:gapSlowMax, gapFastMin:gapFastMin}
    };
  }

  function fmt(v, dp) { return (typeof dp==='number') ? Number(v).toFixed(dp) : v; }

  function renderResults() {
    results = computeResults();
    var cfg = (lastData && lastData.cfg) || {};
    var rows = [
      ['thrFactor','Threshold factor (&times; noise floor)', cfg.tf, fmt(results.thrFactor,2), 2],
      ['thrOffset','Threshold offset', cfg.to, results.thrOffset, 0],
      ['refractory','Refractory (ms)', cfg.rf, results.refractory, 0],
      ['maxGap','Settle gap (ms)', cfg.xg, results.maxGap, 0],
      ['windowMax','Max burst length (ms)', cfg.wm, results.windowMax, 0],
      ['cooldown','Cooldown after action (ms)', cfg.cd, results.cooldown, 0]
    ];
    var tbody = document.querySelector('#resTable tbody');
    tbody.innerHTML = '';
    rows.forEach(function(r){
      var tr = document.createElement('tr');
      tr.innerHTML = '<td>'+r[1]+'</td><td class="cur">'+r[2]+'</td>'+
        '<td><input type="text" id="in_'+r[0]+'" value="'+r[3]+'"></td>';
      tbody.appendChild(tr);
    });
    // The spectral gate needs a per-clap high-band reading to tune, which
    // step 2 no longer collects (see its redesign above) — carried over
    // unchanged rather than guessed; still hand-editable here if wanted.
    var trBp = document.createElement('tr');
    trBp.innerHTML = '<td>High-band % for spectral gate</td><td class="cur">'+cfg.bp+'</td>'+
      '<td><input type="text" id="in_brightPct" value="'+cfg.bp+'"></td>';
    tbody.appendChild(trBp);
    var trs = document.createElement('tr');
    trs.innerHTML = '<td>Use spectral gate</td><td class="cur">'+(cfg.sp?'on':'off')+'</td>'+
      '<td><input type="checkbox" id="in_useSpectral" '+(cfg.sp?'checked':'')+'></td>';
    tbody.appendChild(trs);

    var w = $('resWarnings');
    w.innerHTML = '';
    results.warnings.forEach(function(x){
      var p = document.createElement('p'); p.className = 'note '+x.level; p.textContent = x.msg; w.appendChild(p);
    });
    var basisP = document.createElement('p');
    basisP.className = 'note';
    basisP.textContent = 'From measurement: noise avg '+fmt(results.basis.noiseAvg)+' / p95 '+fmt(results.basis.noiseP95)+
      ', clap peak '+fmt(results.basis.maxNoise)+' / background-while-clapping '+fmt(results.basis.avgSilence)+
      ', slowest accepted gap '+fmt(results.basis.gapSlowMax)+'ms, fastest gap '+fmt(results.basis.gapFastMin)+'ms.';
    w.appendChild(basisP);
  }

  $('p5back').onclick = function(){ goStep(4); };
  $('p5save').onclick = function() {
    var params = {
      save: 1,
      tf: $('in_thrFactor').value, to: $('in_thrOffset').value, rf: $('in_refractory').value,
      xg: $('in_maxGap').value, wm: $('in_windowMax').value, cd: $('in_cooldown').value,
      bp: $('in_brightPct').value, sp: $('in_useSpectral').checked ? 1 : 0
    };
    api('/clap/c', params).then(function(){
      $('p5saved').classList.remove('hidden');
      $('p6').classList.remove('hidden');
      api('/clap/d', {since:0}).then(function(d){ lastData = d; }); // refresh cfg shown as "current"
    });
  };

  // ---- live test ----
  function renderTest(d) {
    renderMeter('tbar','tlbl', d.pk); // peakHold — see step 2's renderStep2 for why
    var pct;
    pct = clamp(d.floor/255*100,0,100); $('tfloor').style.left = pct+'%';
    pct = clamp(d.thr/255*100,0,100); $('tthr').style.left = pct+'%';

    if (d.ev && d.ev.length) d.ev.forEach(function(e){ testEvents.push(e); });
    renderHands('thands', d.cnt);

    if (d.wc) {
      var names = {0:'none',1:'toggle power',2:'apply preset',3:'turn on',4:'turn off'};
      $('twould').textContent = 'Last burst: '+d.wc+' claps → '+names[d.wa];
    }

    // Hit/miss bar for the most recent burst
    var cfg = d.cfg || {};
    var splitMs = Math.max(cfg.xg*2, 500);
    var bursts = burstsFromEvents(testEvents, splitMs);
    var burst = bursts.length ? bursts[bursts.length-1] : [];
    var gaps = gapsIn(burst);
    var bar = $('tgapbar');
    bar.innerHTML = '';
    var span = Math.max(cfg.xg*1.3, 200, gaps.length ? Math.max.apply(null,gaps)*1.15 : 0);
    if (span > 0) {
      var win = document.createElement('div');
      win.className = 'win';
      win.style.left = (cfg.rf/span*100)+'%';
      win.style.width = ((cfg.xg-cfg.rf)/span*100)+'%';
      bar.appendChild(win);
      gaps.forEach(function(g){
        var m = document.createElement('div');
        m.className = 'gap ' + (g <= cfg.xg ? 'hit' : 'miss');
        m.style.left = clamp(g/span*100,0,99)+'%';
        m.title = g+'ms';
        bar.appendChild(m);
      });
    }
  }

  $('testStart').onclick = function() {
    testEvents = [];
    testActive = true;
    $('testStart').disabled = true; $('testStop').disabled = false;
    enterMode(5).then(function(){
      api('/clap/c', {act: $('testAct').checked ? 1 : 0});
      startPoll();
    });
  };
  $('testStop').onclick = function() {
    testActive = false;
    $('testStart').disabled = false; $('testStop').disabled = true;
    enterMode(0).then(stopPoll);
  };
  $('testAct').onchange = function() {
    if (testActive) api('/clap/c', {act: $('testAct').checked ? 1 : 0});
  };

  // ---- step navigation / progress rail ----
  function goStep(n) {
    stopPoll(); // e.g. step 2's post-stop live-dot test keeps polling until you navigate away
    for (var i=1;i<=6;i++) { var el = $('p'+i); if (el) el.classList.add('hidden'); }
    step = n;
    if (n === 5) { renderResults(); $('p5').classList.remove('hidden'); }
    else $('p'+n).classList.remove('hidden');
    updateRail(n);
  }
  function updateRail(n) {
    var railN = Math.min(n,5);
    document.querySelectorAll('#rail .dot').forEach(function(d){
      var i = parseInt(d.getAttribute('data-n'),10);
      d.classList.toggle('active', i===railN);
      d.classList.toggle('done', i<railN);
    });
    document.querySelectorAll('#rail .ln').forEach(function(l){
      var i = parseInt(l.getAttribute('data-n'),10);
      l.classList.toggle('done', i<railN);
    });
  }

  // initial telemetry fetch, just to populate banners / current cfg
  api('/clap/d', {since:0}).then(function(d){ lastData = d; onData(d); });
  updateRail(1);
})();
</script>
</body>
</html>
)=====";
