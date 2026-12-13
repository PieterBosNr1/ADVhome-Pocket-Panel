#include "RoomsPortal.h"
#include <ArduinoJson.h>
#include <memory>
#include <ESPmDNS.h>

static const char kEditorHtml[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Cardputer rooms</title>
<style>
*{box-sizing:border-box}body{font-family:-apple-system,system-ui,sans-serif;background:#121212;color:#eee;margin:0;padding:16px}
main{max-width:760px;margin:0 auto}h1{font-size:20px;color:#4CAF50;margin:0 0 4px}p.sub{color:#888;margin:0 0 16px;font-size:13px}
.room{background:#1e1e1e;border-radius:10px;padding:12px;margin-bottom:12px}
.rh{display:flex;gap:6px;align-items:center;margin-bottom:8px}.rh input{flex:1;font-weight:600;font-size:15px}
.item{display:grid;grid-template-columns:44px 1fr 1fr 32px;gap:6px;margin-bottom:6px;align-items:center}
input,select{background:#2d2d2d;color:#fff;border:1px solid #3a3a3a;border-radius:6px;padding:8px;font-size:14px;width:100%}
input.key{text-align:center;text-transform:uppercase;font-weight:700}
input.bad{border-color:#e53935}
button{background:#333;color:#ddd;border:0;border-radius:6px;padding:8px 10px;cursor:pointer;font-size:13px}
button:hover{background:#444}button.primary{background:#4CAF50;color:#fff;font-weight:600}button.del{background:transparent;color:#e57373}
.bar{display:flex;gap:8px;position:sticky;bottom:0;background:#121212;padding:12px 0}
#msg{padding:8px 0;font-size:14px}.ok{color:#81c784}.err{color:#e57373}.hdr{color:#777;font-size:11px}
small{color:#888}
</style></head><body><main>
<h1>Cardputer rooms</h1>
<p class="sub">Each room is one page on the Cardputer. Use the arrow keys to switch rooms, and press an entity's key to toggle it. The i key is reserved: it shows this page's address.</p>
<div id="rooms"></div>
<datalist id="ents"></datalist>
<div id="msg"></div>
<div class="bar"><button onclick="addRoom()">+ Room</button><select id="areas" style="width:auto" onchange="addArea(this)"></select><span style="flex:1"></span><button class="primary" onclick="save()">Save to Cardputer</button></div>
</main>
<script>
const ORDER='qwertyuopasdfghjklzxcvbnm1234567890';  // no i: reserved for the info screen
const okKey=k=>/^[a-z0-9]$/.test(k)&&k!=='i';
const keyTip=k=>k==='i'?' title="i is reserved for the info screen"':'';
let rooms=[],ents={};
const $=s=>document.querySelector(s);
function esc(s){return String(s??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
function msg(t,ok){const m=$('#msg');m.textContent=t;m.className=ok?'ok':'err'}
function nextKey(r){const used=new Set(r.items.map(i=>i.key));return [...ORDER].find(k=>!used.has(k))||''}
function render(){
  $('#rooms').innerHTML=rooms.map((r,ri)=>`<div class="room">
   <div class="rh"><input value="${esc(r.name)}" placeholder="Room name" oninput="rooms[${ri}].name=this.value">
   <button onclick="mv(${ri},-1)" title="Move up">&uarr;</button><button onclick="mv(${ri},1)" title="Move down">&darr;</button>
   <button class="del" onclick="if(confirm('Delete room?')){rooms.splice(${ri},1);render()}">&#10005;</button></div>
   ${r.items.length?'<div class="item hdr"><span>Key</span><span>Entity</span><span>Label (optional)</span><span></span></div>':''}
   ${r.items.map((it,ii)=>{const e=ents[it.entity];const dup=r.items.filter(x=>x.key===it.key).length>1;
    return `<div class="item"><input class="key${dup||!okKey(it.key)?' bad':''}"${keyTip(it.key)} maxlength="1" value="${esc(it.key)}" oninput="setKey(${ri},${ii},this)">
     <div><input list="ents" value="${esc(it.entity)}" placeholder="Search entity..." onchange="rooms[${ri}].items[${ii}].entity=this.value.trim();render()">
     <small>${e?[e.name,e.area,e.state].filter(Boolean).map(esc).join(' &middot; '):(it.entity?'not loaded on device':'')}</small></div>
     <input value="${esc(it.label)}" placeholder="${e?esc(e.name):''}" oninput="rooms[${ri}].items[${ii}].label=this.value">
     <button class="del" onclick="rooms[${ri}].items.splice(${ii},1);render()">&#10005;</button></div>`}).join('')}
   <button onclick="addItem(${ri})">+ Entity</button></div>`).join('')||'<p class="sub">No rooms yet. Click "+ Room" to add one.</p>';
}
function setKey(ri,ii,el){el.value=el.value.toLowerCase();rooms[ri].items[ii].key=el.value;
  const r=rooms[ri];const dup=r.items.filter(x=>x.key===el.value).length>1;el.classList.toggle('bad',dup||!okKey(el.value));el.title=el.value==='i'?'i is reserved for the info screen':''}
function addRoom(){rooms.push({name:'Room '+(rooms.length+1),items:[]});render()}
function addArea(sel){const a=sel.value;sel.value='';if(!a)return;
  const r={name:a,items:[]};
  Object.values(ents).filter(e=>e.area===a&&e.domain!=='sensor').forEach(e=>{const k=nextKey(r);if(k)r.items.push({key:k,entity:e.id,label:''})});
  rooms.push(r);render()}
function addItem(ri){const r=rooms[ri];r.items.push({key:nextKey(r),entity:'',label:''});render()}
function mv(ri,d){const j=ri+d;if(j<0||j>=rooms.length)return;[rooms[ri],rooms[j]]=[rooms[j],rooms[ri]];render()}
async function save(){
  const body={rooms:rooms.map(r=>({name:r.name,items:r.items.filter(i=>i.entity)}))};
  try{const res=await fetch('/api/rooms',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
    const t=await res.text();if(res.ok){msg('Saved. The Cardputer has updated.',true)}else msg(t,false)}catch(e){msg('Could not reach the Cardputer: '+e,false)}
}
async function load(){
  try{
    const [er,rr]=await Promise.all([fetch('/api/entities'),fetch('/api/rooms')]);
    const list=await er.json();
    list.sort((a,b)=>(a.area||'\uffff').localeCompare(b.area||'\uffff')||String(a.name).localeCompare(b.name));
    list.forEach(e=>ents[e.id]=e);
    $('#ents').innerHTML=list.map(e=>`<option value="${esc(e.id)}">${esc(e.area?e.name+' \u00b7 '+e.area:e.name)}</option>`).join('');
    const areas=[...new Set(list.map(e=>e.area).filter(Boolean))].sort((a,b)=>a.localeCompare(b));
    $('#areas').innerHTML='<option value="">Add room from HA area\u2026</option>'+areas.map(a=>`<option value="${esc(a)}">${esc(a)}</option>`).join('');
    rooms=(await rr.json()).rooms||[];render();
  }catch(e){msg('Loading failed: '+e,false)}
}
load();
</script></body></html>)rawliteral";

RoomsPortal::RoomsPortal(RoomsConfig& rooms, EntityManager& entities, DisplayManager& display)
    : _rooms(rooms), _entities(entities), _display(display), _server(80) {}

void RoomsPortal::begin() {
    _server.on("/", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/api/entities", HTTP_GET, [this]() { handleEntities(); });
    _server.on("/api/rooms", HTTP_GET, [this]() { handleGetRooms(); });
    _server.on("/api/rooms", HTTP_POST, [this]() { handleSaveRooms(); });
    _server.on("/screenshot.bmp", HTTP_GET, [this]() { handleScreenshot(); });
    _server.onNotFound([this]() { _server.send(404, "text/plain", "Not found"); });
    _server.begin();
    Serial.println("[Rooms] Editor listening on port 80");
    // RoomsPortal is created once per boot, so mDNS starts only once.
    if (MDNS.begin("pocketpanel")) {
        MDNS.addService("http", "tcp", 80);
        Serial.println("[Rooms] mDNS: http://pocketpanel.local/");
    } else {
        Serial.println("[Rooms] mDNS failed to start; use the IP address");
    }
}

void RoomsPortal::update() {
    _server.handleClient();
}

void RoomsPortal::handleRoot() {
    _server.send_P(200, "text/html", kEditorHtml);
}

// Streamed as a chunked response so a few hundred entities never sit in RAM
// as one big string.
void RoomsPortal::handleEntities() {
    _server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    _server.send(200, "application/json", "");
    // Batched into ~1 KB chunks: one TCP write per entity is slow.
    String buf = "[";
    bool first = true;
    for (const auto& kv : _entities.getEntitiesMap()) {
        const Entity& e = kv.second;
        // Scripts that need input can't be run from a single key.
        if (_entities.needsInput(e.id)) continue;
        JsonDocument doc;
        doc["id"] = e.id;
        doc["name"] = e.friendlyName;
        doc["domain"] = e.domain;
        doc["state"] = e.state;
        String area = _entities.areaOf(e.id);
        if (!area.isEmpty()) doc["area"] = area;
        String json;
        serializeJson(doc, json);
        if (!first) buf += ',';
        first = false;
        buf += json;
        if (buf.length() > 1024) {
            _server.sendContent(buf);
            buf = "";
        }
    }
    buf += ']';
    _server.sendContent(buf);
    _server.sendContent("");  // end of chunked response
}

void RoomsPortal::handleGetRooms() {
    _server.send(200, "application/json", _rooms.toJson());
}

void RoomsPortal::handleSaveRooms() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "text/plain", "Missing JSON body");
        return;
    }
    String error;
    if (_rooms.saveJson(_server.arg("plain"), error)) {
        _server.send(200, "text/plain", "OK");
    } else {
        _server.send(400, "text/plain", error);
    }
}

// Streams the last drawn frame as an uncompressed 24-bit BMP, one row at a
// time (BMP rows run bottom-up), so only one row buffer is ever in RAM.
void RoomsPortal::handleScreenshot() {
    M5Canvas* canvas = _display.getCanvas();
    const int w = canvas->width(), h = canvas->height();
    const int rowBytes = (w * 3 + 3) & ~3;
    const uint32_t dataSize = (uint32_t)rowBytes * h;
    const uint32_t fileSize = 54 + dataSize;
    uint8_t hdr[54] = {'B', 'M'};
    auto put32 = [&](int off, uint32_t v) { for (int i = 0; i < 4; i++) hdr[off + i] = (v >> (8 * i)) & 0xFF; };
    put32(2, fileSize);
    put32(10, 54);       // pixel data offset
    put32(14, 40);       // BITMAPINFOHEADER size
    put32(18, w);
    put32(22, h);
    hdr[26] = 1;         // planes
    hdr[28] = 24;        // bits per pixel
    put32(34, dataSize);

    _server.setContentLength(fileSize);
    _server.send(200, "image/bmp", "");
    _server.sendContent((const char*)hdr, sizeof(hdr));
    std::unique_ptr<uint8_t[]> row(new uint8_t[rowBytes]());
    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            uint16_t c = canvas->readPixel(x, y);
            uint8_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
            row[x * 3 + 0] = (b << 3) | (b >> 2);
            row[x * 3 + 1] = (g << 2) | (g >> 4);
            row[x * 3 + 2] = (r << 3) | (r >> 2);
        }
        _server.sendContent((const char*)row.get(), rowBytes);
    }
}
