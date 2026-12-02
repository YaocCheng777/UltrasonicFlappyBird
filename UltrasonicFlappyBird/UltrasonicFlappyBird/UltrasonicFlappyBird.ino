#include "WiFi.h"
char ssid[]="YOUR_WIFI";
char pass[]="YOUR_PASSWORD";
WiFiServer server(80);
const int TRIG=2,ECHO=1;
float samples[5], cm=0; int count=0,pos=0; bool valid=false;
unsigned long lastSample=0,lastGood=0;
void measure(){
 if(millis()-lastSample<100)return; lastSample=millis();
 digitalWrite(TRIG,LOW); delayMicroseconds(2); digitalWrite(TRIG,HIGH); delayMicroseconds(10); digitalWrite(TRIG,LOW);
 unsigned long t=pulseIn(ECHO,HIGH,26000); float d=t*0.01715f;
 if(t && d>=2 && d<=400){samples[pos]=d;pos=(pos+1)%5;if(count<5)count++;float a[5];for(int i=0;i<count;i++)a[i]=samples[i];for(int i=0;i<count;i++)for(int j=i+1;j<count;j++)if(a[j]<a[i]){float z=a[i];a[i]=a[j];a[j]=z;}cm=a[count/2];lastGood=millis();valid=true;}
 else if(millis()-lastGood>500){valid=false;count=0;pos=0;}
}
const char PAGE[]=R"HTML(<!doctype html><html lang="zh-Hant"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Ultrasonic Flappy Bird</title><style>body{background:#14283c;color:white;font:16px system-ui;text-align:center;margin:20px}canvas{width:min(100%,640px);background:#91d9ef;border-radius:14px;touch-action:none}button,select{padding:10px;margin:5px;border-radius:8px;border:0}#info{margin:12px}small{color:#cbd5e1}</style><h1>隔空飛鳥</h1><p>靠近上升・遠離下降</p><select id="mode"><option value="sensor">超音波模式</option><option value="mouse">滑鼠／觸控模擬</option></select><button id="start">開始／重新開始</button><div id="info"></div><canvas id="game" width="640" height="400"></canvas><p id="msg">按開始遊戲</p><small>有效控制範圍 5–50 cm；無有效資料時暫停</small><script>
const c=document.querySelector('#game'),g=c.getContext('2d'),mode=document.querySelector('#mode'),info=document.querySelector('#info'),msg=document.querySelector('#msg');let d=25,good=0,y=200,pipes=[],score=0,best=0,state='ready',last=0,spawn=0;try{best=Number(localStorage.best)||0}catch(e){};
function reset(){y=200;pipes=[];score=0;spawn=0;state='play';msg.textContent='';}document.querySelector('#start').onclick=reset;mode.onchange=()=>{good=0;state='ready';msg.textContent='按開始遊戲';};
c.onpointermove=e=>{if(mode.value==='mouse'){let r=c.getBoundingClientRect();d=5+45*Math.max(0,Math.min(1,(e.clientY-r.top)/r.height));}};
async function poll(){try{if(mode.value==='sensor'){let r=await fetch('/status',{cache:'no-store',signal:AbortSignal.timeout(800)});let a=await r.json();if(mode.value==='sensor'&&a.valid&&Number.isFinite(a.cm)){d=a.cm;good=performance.now();}else good=0;}}catch(e){good=0;}setTimeout(poll,100);}poll();
function frame(t){let dt=Math.min(.04,(t-last)/1000||0);last=t;let ok=mode.value==='mouse'||(good>0&&t-good<650);if(state==='play'&&ok){msg.textContent='遊戲進行中';let target=25+350*(Math.max(5,Math.min(50,d))-5)/45;y+=(target-y)*Math.min(1,dt*12);spawn-=dt;if(spawn<=0){pipes.push({x:640,h:65+Math.random()*150,passed:false});spawn=2.5;}for(let p of pipes){p.x-=145*dt;if(p.x+64<100&&!p.passed){p.passed=true;score++;if(score>best){best=score;try{localStorage.best=best}catch(e){}}}if(p.x<116&&p.x+64>84&&(y-14<p.h||y+14>p.h+150)){state='over';msg.textContent='遊戲結束！按重新開始';}}pipes=pipes.filter(p=>p.x>-70);}else if(state==='play'){msg.textContent='等待有效感測資料（暫停）';}
 g.fillStyle='#91d9ef';g.fillRect(0,0,640,400);g.fillStyle='#fff';for(let x of [60,260,490]){g.beginPath();g.ellipse(x,45,35,13,0,0,7);g.fill();}for(let p of pipes){g.fillStyle='#369b50';g.fillRect(p.x,0,64,p.h);g.fillRect(p.x,p.h+150,64,400-p.h-150);g.fillStyle='#24733b';g.fillRect(p.x-4,p.h-14,72,14);g.fillRect(p.x-4,p.h+150,72,14);}g.fillStyle='#ffcf32';g.beginPath();g.ellipse(100,y,17,14,0,0,7);g.fill();g.fillStyle='white';g.beginPath();g.arc(107,y-5,6,0,7);g.fill();g.fillStyle='#222';g.beginPath();g.arc(109,y-5,2,0,7);g.fill();g.fillStyle='#ff7830';g.fillRect(115,y,9,5);info.textContent=`距離：${ok?d.toFixed(1)+' cm':'無有效資料'} ｜ 分數：${score} ｜ 最高：${best}`;requestAnimationFrame(frame);}requestAnimationFrame(frame);
</script></html>)HTML";

// Send all bytes, including partial writes.
bool sendAll(WiFiClient &c, const char *data, size_t len) {
  unsigned long progress=millis();
  while(len && c.connected()) {
    size_t chunk=len>512?512:len;
    size_t n=c.write((const uint8_t*)data,chunk);
    if(n>0 && n<=chunk){data+=n;len-=n;progress=millis();}
    else {if(millis()-progress>2000)return false;delay(2);}
  }
  return len==0;
}
void reply(WiFiClient &c,const char *status,const char *type,const char *body){
  char header[256];
  snprintf(header,sizeof(header),"HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %lu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",status,type,(unsigned long)strlen(body));
  bool ok=sendAll(c,header,strlen(header)) && sendAll(c,body,strlen(body));
  Serial.println(ok?"HTTP sent":"HTTP send failed");
}
void setup(){
  Serial.begin(115200);pinMode(TRIG,OUTPUT);pinMode(ECHO,INPUT);digitalWrite(TRIG,LOW);
  while(WiFi.begin(ssid,pass)!=WL_CONNECTED){Serial.println("Connecting WiFi...");delay(1000);}
  server.begin();Serial.print("http://");Serial.println(WiFi.localIP());
}
void loop(){
  measure();
  static unsigned long logTime=0;
  if(millis()-logTime>=1000){logTime=millis();Serial.print("Distance: ");if(valid){Serial.print(cm,2);Serial.println(" cm");}else Serial.println("no echo");}
  WiFiClient c=server.available();if(!c){delay(1);return;}
  char line[256];size_t n=0;bool first=true,complete=false,overflow=false;unsigned int lineLen=0;
  unsigned long start=millis();
  while(millis()-start<1500 && (c.connected()||c.available())){
    if(!c.available()){delay(1);continue;}
    int ch=c.read();if(ch<0)continue;if(ch=='\r')continue;
    if(ch=='\n'){
      if(first){line[n]=0;first=false;}
      else if(lineLen==0){complete=true;break;}
      lineLen=0;
    }else{lineLen++;if(first){if(n<sizeof(line)-1)line[n++]=(char)ch;else overflow=true;}}
  }
  if(complete && !overflow){
    Serial.println(line);char *path=line+4;char *end=strchr(path,' ');
    if(strncmp(line,"GET ",4)!=0 || !end)reply(c,"400 Bad Request","text/plain","Bad request");
    else{
      *end=0;char *query=strchr(path,'?');if(query)*query=0;
      if(strcmp(path,"/")==0)reply(c,"200 OK","text/html; charset=utf-8",PAGE);
      else if(strcmp(path,"/test")==0)reply(c,"200 OK","text/plain","AMB82 HTTP OK");
      else if(strcmp(path,"/status")==0){char body[96];unsigned long hundredths=(unsigned long)(cm*100+0.5f);snprintf(body,sizeof(body),"{\"valid\":%s,\"cm\":%lu.%02lu}",valid?"true":"false",hundredths/100,hundredths%100);reply(c,"200 OK","application/json",body);}
      else reply(c,"404 Not Found","text/plain","Not found");
    }
    delay(30);
  }else Serial.println("HTTP request incomplete or too long");
  c.stop();
}
