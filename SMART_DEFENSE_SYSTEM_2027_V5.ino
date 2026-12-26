// SMART DEFENSE SYSTEM 2027 - V5
// Lifehackstogo | Separate educational light-position and alarm modes

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

const int LDR_L = 34, LDR_R = 35;
const int SERVO = 25, TRIG = 16, ECHO = 17;
const int GREEN = 18, YELLOW1 = 19, RED = 23, YELLOW2 = 33;
const int BUZZER = 32;
const int LIGHT_ON = 300;
const int LIGHT_OFF = 180;
const int LIGHT_POSITION_BAND = 100;
const unsigned long LIGHT_ALARM_DELAY = 1000;
const unsigned long DEMO_MS = 5000;

WebServer server(80);
Servo sensorServo;

int leftADC = 0, rightADC = 0;
int baseL = 0, baseR = 0;
int servoAngle = 90;
bool lightMode = true;
bool autoScan = false;
int scanDirection = 1;
unsigned long lastScan = 0;
float distanceCm = -1;
bool demoActive = false, demoDone = false;
bool lightDetected = false, lightAlarm = false;
unsigned long lightStart = 0;
unsigned long demoStart = 0, lastSample = 0, lastSerial = 0;

int readLDR(int pin) {
  int sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(pin);
  return sum / 8;
}

float readDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long duration = pulseIn(ECHO, HIGH, 25000);
  if (!duration) return -1;
  float cm = duration * 0.0343f / 2.0f;
  return (cm >= 2 && cm <= 400) ? cm : -1;
}

void calibrate() {
  unsigned long sumL = 0, sumR = 0;
  for (int i = 0; i < 25; i++) {
    sumL += readLDR(LDR_L);
    sumR += readLDR(LDR_R);
    delay(20);
  }
  baseL = sumL / 25;
  baseR = sumR / 25;
  leftADC = baseL;
  rightADC = baseR;
  lightDetected = false;
  lightAlarm = false;
}

void stopDemo() {
  demoActive = false;
  demoDone = false;
  digitalWrite(BUZZER, LOW);
  digitalWrite(RED, LOW);
  digitalWrite(YELLOW2, LOW);
}

void startDemo() {
  stopDemo();
  demoStart = millis();
  demoActive = true;
}

void setAngle(int a) {
  // Manual positioning of the ultrasound sensor only.
  servoAngle = a;
  sensorServo.write(a);
}

void manualAngle(int a) {
  autoScan = false;
  setAngle(a);
}

void scanSensor(unsigned long now) {
  // Independent, continuous distance sensor sweep.
  if (lightMode || !autoScan || now - lastScan < 75) return;
  lastScan = now;
  int next = servoAngle + scanDirection * 3;
  if (next >= 160) { next = 160; scanDirection = -1; }
  if (next <= 20)  { next = 20;  scanDirection = 1; }
  setAngle(next);
}

void selectMode(bool follow) {
  stopDemo();
  lightMode = follow;
  autoScan = !follow;
  lightDetected = false;
  lightAlarm = false;
  distanceCm = -1;
  scanDirection = 1;
  setAngle(90);
}

const char* stateName() {
  if (lightMode) {
    if (servoAngle == 45) return "LIGHT LEFT";
    if (servoAngle == 135) return "LIGHT RIGHT";
    return "CENTER";
  }
  if (demoActive) return "ALARM TEST";
  if (demoDone) return "DEMO COMPLETE";
  if (lightAlarm) return "LIGHT ALARM";
  if (lightDetected) return "LIGHT DETECTED";
  return "READY";
}

void updateOutputs(unsigned long now) {
  unsigned long elapsed = now - demoStart;
  if (demoActive && elapsed >= DEMO_MS) {
    demoActive = false;
    demoDone = true;
  }

  // Independent light-only warning. Neither distance nor servo
  // position is used to activate the alarm.
  int increase = max(leftADC - baseL, rightADC - baseR);
  if (!lightDetected && increase >= LIGHT_ON) {
    lightDetected = true;
    lightStart = now;
  } else if (lightDetected && increase < LIGHT_OFF) {
    lightDetected = false;
  }
  // Standalone light-position demonstration with three fixed positions.
  // Alarm and ultrasound measurements are disabled in this mode.
  if (lightMode) {
    int diff = (leftADC - baseL) - (rightADC - baseR);
    int position = 90;
    if (lightDetected && diff > LIGHT_POSITION_BAND) position = 45;
    if (lightDetected && diff < -LIGHT_POSITION_BAND) position = 135;
    if (position != servoAngle) setAngle(position);
    lightAlarm = false;
    digitalWrite(GREEN, lightDetected ? LOW : HIGH);
    digitalWrite(YELLOW1, lightDetected ? HIGH : LOW);
    digitalWrite(RED, LOW);
    digitalWrite(YELLOW2, LOW);
    digitalWrite(BUZZER, LOW);
    return;
  }
  lightAlarm = !demoActive && !demoDone && lightDetected &&
               now - lightStart >= LIGHT_ALARM_DELAY;

  digitalWrite(YELLOW1, lightDetected ? HIGH : LOW);
  digitalWrite(GREEN, (!demoActive && !demoDone && !lightDetected) ? HIGH : LOW);
  digitalWrite(RED, (demoActive || lightAlarm) ? HIGH : LOW);
  digitalWrite(YELLOW2, demoDone ? HIGH : LOW);
  bool manualBeep = demoActive && elapsed % 700 < 150;
  bool lightBeep = lightAlarm && (now - lightStart) % 700 < 150;
  digitalWrite(BUZZER, (manualBeep || lightBeep) ? HIGH : LOW);
}

const char PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SMART DEFENSE SYSTEM 2027</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:16px;background:#090e13;color:#eef6fa;font:16px Arial,sans-serif}
main{max-width:560px;margin:auto}
h1{text-align:center;color:#8efab1;font-size:25px;line-height:1.2}
.panel{padding:16px;background:#111b24;border:1px solid #253947;border-radius:15px;margin-bottom:12px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.small{color:#acbdc9;font-size:12px}
.val{font-size:30px;font-weight:bold;margin:8px 0}
#state,#timer{text-align:center;font-size:28px;font-weight:bold}
#timer{margin:12px;color:#ffe052}
.buttons{display:flex;gap:8px}
button{flex:1;padding:13px;border:0;border-radius:8px;font-size:15px;font-weight:bold;cursor:pointer;background:#d3dce4;color:#101820}
#start{background:#ff6173}#reset{background:#58df98}
.lamps{display:flex;justify-content:space-around;gap:8px;text-align:center;margin-top:12px}
.lamp{height:20px;width:20px;border-radius:50%;background:#29343a;margin:0 auto 6px}
.lamp.on{background:var(--c);box-shadow:0 0 12px var(--c)}
.bar{height:7px;background:#23333d;border-radius:5px;overflow:hidden}
.bar div{height:100%;width:0;background:#58df98}
button:disabled{opacity:.35;cursor:default}
.mode.active{background:#58df98}
#scanButton{background:#58df98}
#scanButton.inactive{background:#d3dce4}
#holdButton{background:#d3dce4}
#radar{display:block;width:100%;height:auto;margin:8px 0}
#radar path{stroke:#3a6255;fill:none;stroke-width:1.5}
#beam{stroke:#58df98;stroke-width:4;stroke-linecap:round;filter:drop-shadow(0 0 5px #58df98)}
footer{text-align:center;color:#acbdc9;font-size:12px;padding:8px}
</style>
</head>
<body><main>
<h1>SMART DEFENSE SYSTEM 2027</h1>
<section class="panel buttons">
  <button id="followMode" class="mode active" onclick="cmd('/lightMode')">LIGHT FOLLOW</button>
  <button id="alarmMode" class="mode" onclick="cmd('/alarmMode')">ALARM MODE</button>
</section>
<section class="panel grid">
  <div><div class="small">LDR LEFT · GPIO 34</div><div id="left" class="val">—</div><div class="bar"><div id="bl"></div></div><p id="baseL" class="small">—</p></div>
  <div><div class="small">LDR RIGHT · GPIO 35</div><div id="right" class="val">—</div><div class="bar"><div id="br"></div></div><p id="baseR" class="small">—</p></div>
</section>
<section class="panel">
  <div class="small">ULTRASONIC DISTANCE</div><div id="distance" class="val">—</div>
  <div class="small">SENSOR ANGLE (COMMAND)</div><div id="angle" class="val">90°</div>
  <svg id="radar" viewBox="0 0 320 178" aria-label="Sensor sweep illustration">
    <path d="M22 150 A138 138 0 0 1 298 150 M63 150 A97 97 0 0 1 257 150 M106 150 A54 54 0 0 1 214 150"/>
    <path d="M22 150 H298 M160 12 V150 M63 53 L160 150 L257 53"/>
    <line id="beam" x1="160" y1="150" x2="160" y2="15"/>
    <circle cx="160" cy="150" r="5" fill="#58df98"/>
    <g fill="#acbdc9" font-size="12">
      <text x="15" y="169">0°</text><text x="147" y="169">90°</text><text x="276" y="169">180°</text>
    </g>
  </svg>
  <div class="buttons" style="margin-bottom:8px">
    <button id="scanButton" class="alarmControl" onclick="cmd('/scan')">AUTO SCAN</button>
    <button id="holdButton" class="alarmControl" onclick="cmd('/hold')">HOLD</button>
  </div>
  <div class="buttons">
    <button class="alarmControl" onclick="cmd('/angle45')">45°</button>
    <button class="alarmControl" onclick="cmd('/angle90')">90°</button>
    <button class="alarmControl" onclick="cmd('/angle135')">135°</button>
  </div>
</section>
<section class="panel">
  <div id="state">CONNECTING</div>
  <div id="timer">—</div>
  <div class="lamps">
    <div><div id="g" class="lamp" style="--c:#58df98"></div><span class="small">READY</span></div>
    <div><div id="y1" class="lamp" style="--c:#ff9800"></div><span class="small">LIGHT</span></div>
    <div><div id="r" class="lamp" style="--c:#ff6173"></div><span class="small">ALARM</span></div>
    <div><div id="y2" class="lamp" style="--c:#ffe052"></div><span class="small">DONE</span></div>
  </div>
  <p class="small" id="modeInfo">Light-position demonstration. Alarm and ultrasound paused.</p>
  <div class="buttons">
    <button id="start" class="alarmControl" onclick="cmd('/demo')">ALARM TEST</button>
    <button id="reset" onclick="cmd('/reset')">RESET</button>
  </div>
</section>
<section class="panel buttons"><button onclick="cmd('/calibrate')">CALIBRATE ROOM LIGHT</button></section>
<footer>Lifehackstogo | SMART LAB 2027 | V5</footer>
</main>
<script>
const e=id=>document.getElementById(id);
let busy=false;
async function cmd(path){
  try{const r=await fetch(path,{cache:'no-store'});if(!r.ok)throw Error('command');}
  catch(err){e('state').textContent='OFFLINE';}
}
async function refresh(){
  if(busy)return;
  busy=true;
  try{
    const r=await fetch('/status',{cache:'no-store'});
    if(!r.ok)throw Error('status');
    const d=await r.json();
    e('left').textContent=d.left;
    e('right').textContent=d.right;
    e('baseL').textContent='Ambient: '+d.baseL;
    e('baseR').textContent='Ambient: '+d.baseR;
    e('bl').style.width=(100*d.left/4095)+'%';
    e('br').style.width=(100*d.right/4095)+'%';
    e('distance').textContent=d.follow?'PAUSED':d.distance<0?'NO ECHO':d.distance.toFixed(1)+' cm';
    e('followMode').classList.toggle('active',d.follow);
    e('alarmMode').classList.toggle('active',!d.follow);
    for(const b of document.querySelectorAll('.alarmControl'))b.disabled=d.follow;
    e('modeInfo').textContent=d.follow?'Light-position demonstration. Alarm and ultrasound paused.':'Independent light warning and manual LED/buzzer test.';
    e('angle').textContent=d.angle+'°';
    const a=d.angle*Math.PI/180;
    e('beam').setAttribute('x2',160-135*Math.cos(a));
    e('beam').setAttribute('y2',150-135*Math.sin(a));
    e('scanButton').classList.toggle('inactive',!d.scan || d.follow);
    e('state').textContent=d.state;
    e('state').style.color=d.r?'#ff6173':d.y2?'#ffe052':d.y1?'#ff9800':'#58df98';
    e('timer').textContent=d.y2?'DONE':d.state==='ALARM TEST'?(d.remaining/1000).toFixed(1)+' s':'—';
    for(const k of ['g','y1','r','y2'])e(k).classList.toggle('on',d[k]);
  }catch(err){e('state').textContent='OFFLINE';e('state').style.color='#ff6173';}
  finally{busy=false;}
}
setInterval(refresh,200);
refresh();
</script>
</body></html>
)HTML";

void setup() {
  Serial.begin(115200);
  pinMode(LDR_L, INPUT);
  pinMode(LDR_R, INPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  for (int pin : {GREEN, YELLOW1, RED, YELLOW2, BUZZER}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  digitalWrite(TRIG, LOW);
  sensorServo.attach(SERVO);
  setAngle(90);

  // Start without a flashlight; allow 2.5 seconds for room-light calibration.
  delay(2000);
  calibrate();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("Lifehackstogo-Defense", "12345678");

  server.on("/", [](){server.send_P(200,"text/html",PAGE);});
  server.on("/lightMode", [](){selectMode(true);server.send(200,"text/plain","OK");});
  server.on("/alarmMode", [](){selectMode(false);server.send(200,"text/plain","OK");});
  server.on("/angle45", [](){if (!lightMode) manualAngle(45);server.send(200,"text/plain","OK");});
  server.on("/angle90", [](){if (!lightMode) manualAngle(90);server.send(200,"text/plain","OK");});
  server.on("/angle135", [](){if (!lightMode) manualAngle(135);server.send(200,"text/plain","OK");});
  server.on("/scan", [](){if (!lightMode) autoScan=true;server.send(200,"text/plain","OK");});
  server.on("/hold", [](){autoScan=false;server.send(200,"text/plain","OK");});
  server.on("/demo", [](){if (!lightMode) startDemo();server.send(200,"text/plain","OK");});
  server.on("/reset", [](){stopDemo();server.send(200,"text/plain","OK");});
  server.on("/calibrate", [](){stopDemo();calibrate();server.send(200,"text/plain","OK");});
  server.on("/status", [](){
    unsigned long elapsed = millis() - demoStart;
    unsigned long remaining = demoDone ? 0 :
      (demoActive ? (elapsed < DEMO_MS ? DEMO_MS - elapsed : 0) : DEMO_MS);
    char json[512];
    snprintf(json,sizeof(json),
      "{\"left\":%d,\"right\":%d,\"baseL\":%d,\"baseR\":%d,"
      "\"distance\":%.1f,\"angle\":%d,\"remaining\":%lu,\"state\":\"%s\","
      "\"follow\":%s,\"scan\":%s,\"g\":%s,\"y1\":%s,\"r\":%s,\"y2\":%s}",
      leftADC,rightADC,baseL,baseR,distanceCm,servoAngle,remaining,
      stateName(),
      lightMode?"true":"false",
      autoScan?"true":"false",
      digitalRead(GREEN)?"true":"false",
      digitalRead(YELLOW1)?"true":"false",
      digitalRead(RED)?"true":"false",
      digitalRead(YELLOW2)?"true":"false");
    server.sendHeader("Cache-Control","no-store");
    server.send(200,"application/json",json);
  });
  server.begin();
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  unsigned long now = millis();
  if (now - lastSample >= 100) {
    lastSample = now;
    leftADC = readLDR(LDR_L);
    rightADC = readLDR(LDR_R);
    distanceCm = lightMode ? -1 : readDistance();
  }
  scanSensor(millis());
  updateOutputs(millis());
  if (now - lastSerial >= 500) {
    lastSerial = now;
    Serial.printf("LDR LEFT: %d | RIGHT: %d | DISTANCE: %.1f cm | ANGLE: %d | %s\n",
      leftADC,rightADC,distanceCm,servoAngle,
      stateName());
  }
  delay(2);
}
