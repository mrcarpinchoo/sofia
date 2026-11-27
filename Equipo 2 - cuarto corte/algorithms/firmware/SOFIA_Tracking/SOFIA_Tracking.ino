/* SOFIA: ESP32 WROOM clasico; UNITS unidades (8 por ahora, hasta 16).
   Unidad N: q1 en PCA 0x40 canal N-1, q2 en PCA 0x41 canal N-1.
   SDA21 SCL22; OE de ambos PCA a GND. GPIO23 sin usar.
   MAX485: TX26 DI, RX27 RO mediante adaptador 5V/3V3, DIR25 DE+/RE.
   Centro y signo por servo en SERVO[][]; escala 11.6667 us/grado.
   USB 115200; RS485 19200 ASCII @1 comando, no Modbus.
   MOVE/CIRCLE/MOVEUNIT: perfil triangular/trapezoidal. STREAM + TRACKALL: sin ese perfil.
   STREAM y TRACKALL por USB o por el telefono (Wi-Fi). 500ms sin TRACKALL: retener ultima consigna.
   OE a GND: STOP retiene PWM; OFF por I2C no corta potencia.
   ARM energiza un servo cada 20 ms (evita el pico de corriente de todos a la vez).
   Encender fuente de servos DESPUES de Listo y estado confirmado.

   AGREGAR UNIDADES: subir UNITS y agregar sus filas en SERVO[][]. STATUS
   informa units=N y el HTML y el telefono envian N unidades solos.

   TELEFONO (Wi-Fi): el ESP32 crea la red SOFIA-Maestro (clave sofia-maestro).
   El telefono abre http://192.168.4.1/ (phone.html, incluida en phone_page.h)
   y envia las mismas lineas de texto por WebSocket (puerto 81).
   - Un solo origen controla el STREAM a la vez (USB o un telefono). El otro
     recibe "ERR STREAM de otro origen" hasta que haya STOP o 500 ms sin TRACKALL.
   - STOP y OFF funcionan desde cualquier origen.
   - STOP desde el telefono mientras la PC seguia: STREAM por USB se rechaza
     hasta que la PC envie STOP u OFF (el HTML lo hace solo al fallar), para
     que la PC no retome el movimiento sola.
   - TRACKALL del telefono pasa por un limitador de VMAX grados/s; el de USB no
     (el HTML ya filtra).
   - Telefono desconectado mientras controla: retener ultima consigna.
   Libreria requerida: "WebSockets" de Markus Sattler (Gestor de bibliotecas).
   Tras editar phone.html: python embed_phone.py y volver a cargar.

   CALIBRACION (USB, modo Calibracion del HTML): centros y limites por servo
   guardados en memoria (NVS), sobreviven a reinicios y recargas del programa.
   SERVO[][] solo da los valores de fabrica (CALRESET vuelve a ellos).
   Los limites recortan el pulso final en TODOS los modos (TRACKALL, telefono,
   MOVEUNIT, MOVE, CIRCLE). Se activan cuando ambos (A y B) estan marcados.
     CALGET            OK CAL units=N p=pulsos c=centros la=limA lb=limB (us; 0 = sin)
     CALUS u a us      pulso directo para calibrar (requiere ARM, sin STREAM)
     CALSET u a        el pulso actual pasa a ser el centro (0 grados)
     CALLA u a/CALLB u a  el pulso actual pasa a ser el limite A / B
     CALCLR u a        quita los limites de ese servo
     CALEND            sale de calibracion: todos vuelven a centro + consigna
     CALRESET          valores de fabrica: centros y limites de SERVO[][]
   u = 1..UNITS, a = 1 (q1) o 2 (q2).
*/
#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "phone_page.h"
constexpr uint8_t PCA[2]={0x40,0x41};
constexpr int DIR485=25,TX485=26,RX485=27;
constexpr unsigned NODE_ID=1;
constexpr uint32_t TS_MS=20,TRACK_TIMEOUT_MS=500;
constexpr float OSC_HZ[2]={25000000.0f,25000000.0f};
constexpr uint8_t PRESCALE=121;
constexpr float Q_LIMIT=90,RADIUS=15,VMAX=150,AMAX=120;
// Rango angular por servo SIN limites calibrados (el telefono y el HTML usan 15).
// Sin limites de software: el rango sale de los limites A/B o de MIN_US..MAX_US.
constexpr float DEFAULT_RANGE=15,Q_LIMIT_CAL=90;
constexpr int POINTS=24;
constexpr int UNITS=16,AXES=2;
constexpr uint32_t I2C_HZ=100000;
// Un servo: pulso a 0 grados (us), sentido (+1/-1) y limites A/B de fabrica (us; 0 = sin).
struct ServoCal{float centerUs;int8_t sign;int limA,limB;};
// Filas: U1..UNITS. Columnas: q1 (PCA 0x40) y q2 (PCA 0x41), canal = unidad-1.
// Valores de FABRICA: una placa nueva arranca con ellos y CALRESET vuelve a ellos.
// Lo que se calibra en el HTML se guarda en el ESP32 (NVS) y tiene prioridad.
// U1-U4: centros medidos el 2026-11-17; sin limites de fabrica (se fijan con Lim A/B en el HTML).
// U5-U16: sin calibrar (copian el centro original de U1, sin limites); calibrar desde el HTML.
constexpr ServoCal SERVO[UNITS][AXES]={
 {{1465,1,   0,   0},{1850,1,   0,   0}}, // U1
 {{1700,1,   0,   0},{1730,1,   0,   0}}, // U2
 {{1810,1,   0,   0},{1540,1,   0,   0}}, // U3
 {{1770,1,   0,   0},{1330,1,   0,   0}}, // U4
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U5
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U6
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U7
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U8
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U9
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U10
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U11
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U12
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U13
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U14
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U15
 {{1675,1,   0,   0},{1780,1,   0,   0}}, // U16
};
static_assert(UNITS>=1&&UNITS<=16,"Cada PCA9685 tiene 16 canales: maximo 16 unidades");
constexpr float US_PER_DEG[2]={11.6667f,11.6667f};
constexpr float MIN_US[2]={500,500},MAX_US[2]={2500,2500};  // recorrido completo del MG90S
HardwareSerial Bus(2);
// Calibracion en tiempo de ejecucion (NVS). centerUs empieza con SERVO[][].
Preferences prefs;
float centerUs[UNITS][AXES];
int limA[UNITS][AXES]={},limB[UNITS][AXES]={};  // 0 = sin marcar
int calUs[UNITS][AXES]={};                       // pulso directo de calibracion; 0 = sin
// Limites validos: A y B marcados y separados al menos LIM_MIN_SPAN us (unos 8.5 grados).
// Si se marcaron casi en el mismo punto se ignoran, para que el servo no quede trabado.
constexpr int LIM_MIN_SPAN=100;
bool hasLim(int u,int a){return limA[u][a]&&limB[u][a]&&abs(limA[u][a]-limB[u][a])>=LIM_MIN_SPAN;}
float loUs(int u,int a){return hasLim(u,a)?fmaxf(MIN_US[a],min(limA[u][a],limB[u][a])):MIN_US[a];}
float hiUs(int u,int a){return hasLim(u,a)?fminf(MAX_US[a],max(limA[u][a],limB[u][a])):MAX_US[a];}
// Calibracion: solo el ultimo servo movido con CALUS recibe pulso; los demas en FULL_OFF.
int calSolo=-1;                                  // indice u*AXES+a, -1 = todos
void clearCal();
bool healthy=false,armed=false,moving=false,circle=false,streaming=false;
float q[UNITS][AXES]={},startQ[UNITS][AXES]={},targetQ[UNITS][AXES]={},trackQ[UNITS][AXES]={},duration=0;
float distance=0,tAcc=0,tCruise=0,vPeak=0,dAcc=0;
uint32_t started=0,tick=0,lastTrack=0;
int circleIndex=0,powered=0;  // powered: servos energizados desde ARM (U1q1, U1q2, U2q1...)
// Al salir del modo solo se vuelven a energizar de uno en uno (powered=0).
void clearCal(){memset(calUs,0,sizeof(calUs));if(calSolo>=0){calSolo=-1;powered=0;}}
// Lineas de hasta 2*16 angulos: "TRACKALL" + 32 x " -15.00" = 233 caracteres.
constexpr size_t CMD_LEN=320;
char usbLine[CMD_LEN],rsLine[CMD_LEN];size_t usbN=0,rsN=0;bool usbDrop=false,rsDrop=false;
// Telefono por Wi-Fi. Potencia reducida: evita reinicios por caida de tension.
constexpr char AP_SSID[]="SOFIA-Maestro",AP_PASS[]="sofia-maestro";
constexpr uint8_t AP_CHANNEL=6;
constexpr uint16_t HTTP_PORT=80,WS_PORT=81;
// IP fija de la red del ESP32: el telefono siempre abre http://192.168.4.1/
const IPAddress AP_IP(192,168,4,1),AP_MASK(255,255,255,0);
WebServer http(HTTP_PORT);
WebSocketsServer ws(WS_PORT);
// Origen de cada comando. streamSrc/streamClient: quien controla el STREAM.
constexpr uint8_t SRC_USB=0,SRC_RS=1,SRC_WIFI=2;
uint8_t streamSrc=SRC_USB,streamClient=0,lastStreamSrc=SRC_USB,wsClient=0;
bool usbLocked=false;
bool regWrite(uint8_t addr,uint8_t reg,uint8_t value){
 Wire.beginTransmission(addr);Wire.write(reg);Wire.write(value);return Wire.endTransmission()==0;
}
bool channelWrite(uint8_t addr,uint8_t ch,uint16_t ticks,bool off=false){
 Wire.beginTransmission(addr);Wire.write(uint8_t(0x06+4*ch));
 Wire.write(uint8_t(0));Wire.write(uint8_t(0));Wire.write(uint8_t(ticks&255));
 Wire.write(uint8_t(off?0x10:((ticks>>8)&15)));return Wire.endTransmission()==0;
}
bool initPCA(uint8_t addr){
 if(!regWrite(addr,0x00,0x30)||!regWrite(addr,0xFE,PRESCALE)||!regWrite(addr,0x01,0x04)||!regWrite(addr,0x00,0x20))return false;
 delay(2);if(!regWrite(addr,0x00,0xA0))return false;
 for(uint8_t ch=0;ch<16;ch++)if(!channelWrite(addr,ch,0,true))return false;
 return true;
}
bool allOff(){bool a=regWrite(PCA[0],0xFD,0x10),b=regWrite(PCA[1],0xFD,0x10);return a&&b;}
void hold(){moving=false;circle=false;streaming=false;memcpy(trackQ,q,sizeof(q));}
void fault(){
 healthy=false;armed=false;hold();bool stopped=allOff();
 Serial.println(stopped?"ERROR I2C; apagado por registros confirmado. Reiniciar.":"ERROR I2C; no se garantiza apagar PWM con OE a GND. Cortar fuente servos y revisar.");
}
bool validUnit(int u,float a,float b){
 if(u<0||u>=UNITS)return false;
 float target[2]={a,b};for(int i=0;i<AXES;i++){
  // Con limites calibrados el pulso se recorta a ellos; se admite mas angulo.
  if(!isfinite(target[i])||fabsf(target[i])>(hasLim(u,i)?Q_LIMIT_CAL:Q_LIMIT))return false;
  // El pulso no se valida aqui: pulseUs() lo recorta a MIN/MAX y a los limites
  // calibrados, para que una trama de seguimiento no se rechace completa.
 }return true;
}
bool validTarget(float a,float b){return validUnit(0,a,b);}
bool validFrame(const float frame[][2]){
 for(int u=0;u<UNITS;u++)if(!validUnit(u,frame[u][0],frame[u][1]))return false;
 return true;
}
// Una transmision por placa: canales 0..UNITS-1 seguidos (autoincremento de
// registros, activado en initPCA). Los servos aun no energizados tras ARM
// reciben "full off".
// Pulso real de un servo: calibracion directa o centro + signo*escala*q, recortado.
float pulseUs(int u,int a){
 float us=calUs[u][a]?calUs[u][a]:centerUs[u][a]+SERVO[u][a].sign*US_PER_DEG[a]*q[u][a];
 return fmaxf(loUs(u,a),fminf(hiUs(u,a),us));
}
bool outputQ(){
 for(int a=0;a<AXES;a++){
  Wire.beginTransmission(PCA[a]);Wire.write(uint8_t(0x06));
  for(int u=0;u<UNITS;u++){
   float us=pulseUs(u,a);
   uint16_t count=uint16_t(lroundf(us*OSC_HZ[a]/((PRESCALE+1)*1000000.0f)));
   bool on=u*AXES+a<powered&&(calSolo<0||calSolo==u*AXES+a);
   Wire.write(uint8_t(0));Wire.write(uint8_t(0));Wire.write(uint8_t(count&255));
   Wire.write(uint8_t(on?((count>>8)&15):0x10));
  }
  if(Wire.endTransmission()!=0){fault();return false;}
 }return true;
}
float progress(float elapsed){
 if(distance<=0||elapsed>=duration)return 1;
 if(elapsed<=0)return 0;
 float x;
 if(elapsed<tAcc)x=0.5f*AMAX*elapsed*elapsed;
 else if(elapsed<tAcc+tCruise)x=dAcc+vPeak*(elapsed-tAcc);
 else {float remaining=duration-elapsed;x=distance-0.5f*AMAX*remaining*remaining;}
 return fmaxf(0,fminf(1,x/distance));
}
void planFrame(const float frame[][2]){
 memcpy(startQ,q,sizeof(q));memcpy(targetQ,frame,sizeof(targetQ));
 distance=0;
 for(int u=0;u<UNITS;u++)for(int a=0;a<AXES;a++)
  distance=fmaxf(distance,fabsf(targetQ[u][a]-q[u][a]));
 if(distance<=VMAX*VMAX/AMAX){tAcc=sqrtf(distance/AMAX);tCruise=0;vPeak=AMAX*tAcc;}
 else {tAcc=VMAX/AMAX;vPeak=VMAX;tCruise=(distance-VMAX*VMAX/AMAX)/VMAX;}
 dAcc=0.5f*AMAX*tAcc*tAcc;duration=2*tAcc+tCruise;started=millis();moving=true;
}
// Comandos antiguos MOVE/CIRCLE conservados para U1; las otras mantienen consigna.
void plan(float a,float b){
 float frame[UNITS][AXES];memcpy(frame,q,sizeof(q));frame[0][0]=a;frame[0][1]=b;
 planFrame(frame);
}
void nextCircle(){float phi=2*PI*circleIndex/POINTS;plan(RADIUS*cosf(phi),RADIUS*sinf(phi));}
// Aviso para quien controla el STREAM (el HTML no debe ver los del telefono).
void notifyStreamOwner(const char* msg){
 if(streamSrc==SRC_WIFI)ws.sendTXT(streamClient,msg);else Serial.println(msg);
}
void updateMotion(){
 if(!armed)return;
 // Tras ARM: un servo mas en cada periodo hasta energizar todos.
 const bool ramping=powered<UNITS*AXES;if(ramping)powered++;
 if(streaming){
  if(uint32_t(millis()-lastTrack)>TRACK_TIMEOUT_MS){hold();notifyStreamOwner("EVENT TRACK_TIMEOUT HOLD");return;}
  if(streamSrc==SRC_WIFI){
   // El telefono no filtra: limitar a VMAX grados/s por articulacion.
   const float step=VMAX*TS_MS*0.001f;
   for(int u=0;u<UNITS;u++)for(int a=0;a<AXES;a++)q[u][a]+=fmaxf(-step,fminf(step,trackQ[u][a]-q[u][a]));
  }
  // La referencia del HTML ya viene filtrada. Sin perfil adicional ni rampa.
  else memcpy(q,trackQ,sizeof(q));
  outputQ();return;
 }
 if(!moving){if(ramping)outputQ();return;}
 float elapsed=uint32_t(millis()-started)*0.001f,s=progress(elapsed);
 for(int u=0;u<UNITS;u++)for(int a=0;a<AXES;a++)q[u][a]=startQ[u][a]+(targetQ[u][a]-startQ[u][a])*s;
 if(!outputQ())return;
 if(elapsed>=duration){moving=false;if(circle){if(circleIndex<POINTS){++circleIndex;nextCircle();}else circle=false;}}
}
void reply(uint8_t src,const char* msg){
 if(src==SRC_WIFI){ws.sendTXT(wsClient,msg);return;}
 if(src==SRC_USB){Serial.println(msg);return;}delayMicroseconds(2000);digitalWrite(DIR485,HIGH);delayMicroseconds(30);
 Bus.printf("@%u %s\n",NODE_ID,msg);Bus.flush();delayMicroseconds(100);digitalWrite(DIR485,LOW);
}
// El origen de este comando es el que controla el STREAM (USB o ese telefono).
bool ownsStream(uint8_t src){return streamSrc==src&&(src!=SRC_WIFI||streamClient==wsClient);}
// Exactamente 2*UNITS numeros: u1q1 u1q2 u2q1 ... (grados). Valida en validFrame.
bool parseFrame(const char* s,float frame[][AXES]){
 for(int i=0;i<UNITS*AXES;i++){
  char* end;float v=strtof(s,&end);if(end==s)return false;
  frame[i/AXES][i%AXES]=v;s=end;
 }
 while(*s==' ')s++;
 return *s==0;
}
void saveCal(int u,int a){
 char k[8];
 snprintf(k,sizeof(k),"c%d_%d",u,a);prefs.putFloat(k,centerUs[u][a]);
 snprintf(k,sizeof(k),"a%d_%d",u,a);prefs.putInt(k,limA[u][a]);
 snprintf(k,sizeof(k),"b%d_%d",u,a);prefs.putInt(k,limB[u][a]);
}
void loadCal(){
 prefs.begin("sofia_cal",false);
 // CAL_VER 2: recorrido completo 500-2500 us. Los limites guardados con versiones
 // anteriores (rango 800-2100) se borran una vez; los centros se conservan.
 constexpr int CAL_VER=2;
 const bool resetLimits=prefs.getInt("ver",1)!=CAL_VER;
 for(int u=0;u<UNITS;u++)for(int a=0;a<AXES;a++){
  char k[8];
  snprintf(k,sizeof(k),"c%d_%d",u,a);float c=prefs.getFloat(k,SERVO[u][a].centerUs);
  centerUs[u][a]=(isfinite(c)&&c>=MIN_US[a]&&c<=MAX_US[a])?c:SERVO[u][a].centerUs;
  snprintf(k,sizeof(k),"a%d_%d",u,a);limA[u][a]=prefs.getInt(k,SERVO[u][a].limA);
  snprintf(k,sizeof(k),"b%d_%d",u,a);limB[u][a]=prefs.getInt(k,SERVO[u][a].limB);
  if(resetLimits){limA[u][a]=limB[u][a]=0;saveCal(u,a);}
 }
 if(resetLimits){prefs.putInt("ver",CAL_VER);Serial.println("CAL limites anteriores borrados (version 2, recorrido completo)");}
}
// Lista separada por comas de UNITS*AXES enteros, orden U1q1,U1q2,U2q1...
void appendList(String& s,const char* name,int (*f)(int,int)){
 s+=' ';s+=name;s+='=';
 for(int u=0;u<UNITS;u++)for(int a=0;a<AXES;a++){if(u||a)s+=',';s+=String(f(u,a));}
}
// Rango en grados de un servo: de sus limites A/B, o de MIN_US..MAX_US si no tiene.
void degRange(int u,int a,float& lo,float& hi){
 float k=SERVO[u][a].sign*US_PER_DEG[a],d1=(loUs(u,a)-centerUs[u][a])/k,d2=(hiUs(u,a)-centerUs[u][a])/k;
 lo=fmaxf(-Q_LIMIT_CAL,fminf(d1,d2));hi=fminf(Q_LIMIT_CAL,fmaxf(d1,d2));
}
// LIMITS (todas las fuentes): OK LIMITS units=N lo=g,g,... hi=g,g,... (U1q1,U1q2,...)
void limitsReply(uint8_t src){
 String s="OK LIMITS units="+String(UNITS),lo=" lo=",hi=" hi=";
 for(int u=0;u<UNITS;u++)for(int a=0;a<AXES;a++){
  float l,h;degRange(u,a,l,h);
  if(u||a){lo+=',';hi+=',';}
  lo+=String(l,2);hi+=String(h,2);
 }
 s+=lo+hi;
 if(src==SRC_WIFI)ws.sendTXT(wsClient,s.c_str());else if(src==SRC_USB)Serial.println(s);else reply(src,s.c_str());
}
void calCommand(char* line,uint8_t src){
 int u=0,a=0,v=0;char extra;
 if(src!=SRC_USB){reply(src,"ERR calibracion solo por USB");return;}
 if(strcmp(line,"CALGET")==0){
  String s="OK CAL units="+String(UNITS);
  appendList(s,"p",[](int u,int a){return (armed&&u*AXES+a<powered&&(calSolo<0||calSolo==u*AXES+a))?int(lroundf(pulseUs(u,a))):0;});
  appendList(s,"c",[](int u,int a){return int(lroundf(centerUs[u][a]));});
  appendList(s,"la",[](int u,int a){return limA[u][a];});
  appendList(s,"lb",[](int u,int a){return limB[u][a];});
  Serial.println(s);return;
 }
 if(strcmp(line,"CALRESET")==0){
  for(u=0;u<UNITS;u++)for(a=0;a<AXES;a++){centerUs[u][a]=SERVO[u][a].centerUs;limA[u][a]=SERVO[u][a].limA;limB[u][a]=SERVO[u][a].limB;saveCal(u,a);}
  if(armed)outputQ();reply(src,"OK CAL valores de fabrica (SERVO[][])");return;
 }
 if(strcmp(line,"CALEND")==0){clearCal();if(armed)outputQ();reply(src,"OK CAL fin; centro + consigna");return;}
 char cmd[12]={0};
 if(sscanf(line,"%11s %d %d",cmd,&u,&a)<3||u<1||u>UNITS||a<1||a>2){reply(src,"ERR CAL unidad 1..N eje 1..2");return;}
 u--;a--;
 if(strcmp(cmd,"CALCLR")==0){limA[u][a]=limB[u][a]=0;saveCal(u,a);if(armed)outputQ();reply(src,"OK CAL sin limites");return;}
 if(!healthy){reply(src,"ERR I2C reiniciar");return;}
 if(!armed){reply(src,"ERR enviar ARM primero");return;}
 if(streaming){reply(src,"ERR STREAM activo; STOP antes de calibrar");return;}
 if(strcmp(cmd,"CALUS")==0){
  if(sscanf(line,"%11s %*d %*d %d %c",cmd,&v,&extra)!=2){reply(src,"ERR CALUS unidad eje us");return;}
  if(v<MIN_US[a]||v>MAX_US[a]){reply(src,"ERR pulso fuera de MIN_US..MAX_US");return;}
  calUs[u][a]=int(fmaxf(loUs(u,a),fminf(hiUs(u,a),v)));  // no sale de los limites
  calSolo=u*AXES+a;                                       // solo este servo con pulso
  if(!outputQ())return;
  char out[40];snprintf(out,sizeof(out),"OK CALUS %d %d %d",u+1,a+1,calUs[u][a]);reply(src,out);return;
 }
 int cur=int(lroundf(pulseUs(u,a)));
 if(strcmp(cmd,"CALSET")==0){
  centerUs[u][a]=cur;saveCal(u,a);
  if(!calUs[u][a])calUs[u][a]=cur;  // que no salte si su consigna no era 0
  char out[40];snprintf(out,sizeof(out),"OK CALSET %d %d %d",u+1,a+1,cur);reply(src,out);return;
 }
 if(strcmp(cmd,"CALLA")==0||strcmp(cmd,"CALLB")==0){
  (cmd[4]=='A'?limA:limB)[u][a]=cur;saveCal(u,a);
  char out[48];
  if(hasLim(u,a))snprintf(out,sizeof(out),"OK CAL limites %d..%d",int(loUs(u,a)),int(hiUs(u,a)));
  else snprintf(out,sizeof(out),"OK CAL limite %c=%d; falta el otro",cmd[4],cur);
  reply(src,out);return;
 }
 reply(src,"ERR CAL comando");
}
void execute(char* line,uint8_t src){
 const bool rs=src==SRC_RS;
 if(rs){unsigned id;int n=0;if(sscanf(line,"@%u %n",&id,&n)!=1||n==0||id!=NODE_ID)return;line+=n;}
 char cmd[16]={0},extra;float a,b;if(sscanf(line,"%15s",cmd)!=1)return;
 if(strcmp(line,"OFF")==0){
  if(src==SRC_USB)usbLocked=false;
  armed=false;hold();clearCal();if(!allOff()){fault();reply(src,"ERR OFF no confirmado; revisar potencia");return;}reply(src,"OK OFF por registros; potencia sigue conectada");return;
 }
 if(strcmp(line,"STATUS")==0){
  char out[176];int n=snprintf(out,sizeof(out),"OK health=%d armed=%d busy=%d q1=%.2f q2=%.2f proto=SOFIA_TRACKALL stream=%d units=%d",healthy,armed,moving,q[0][0],q[0][1],streaming,UNITS);
  // Solo el telefono recibe owner= (quien controla el STREAM).
  if(src==SRC_WIFI&&n>0&&n<int(sizeof(out)))snprintf(out+n,sizeof(out)-n," owner=%s",!streaming?"none":ownsStream(src)?"you":streamSrc==SRC_USB?"usb":"wifi");
  reply(src,out);return;
 }
 if(strcmp(line,"LIMITS")==0){limitsReply(src);return;}
 if(strncmp(line,"CAL",3)==0){calCommand(line,src);return;}
 if(!healthy){reply(src,"ERR I2C reiniciar");return;}
 if(strcmp(line,"ARM")==0){
  if(armed){reply(src,"OK ya habilitado");return;}memset(q,0,sizeof(q));hold();clearCal();powered=0;
  if(!outputQ()){reply(src,"ERR I2C");return;}armed=true;reply(src,"OK centro comandado");return;
 }
 if(!armed){reply(src,"ERR enviar ARM primero");return;}
 if(strcmp(line,"STOP")==0){
  // STOP de otro origen despues de un STREAM de la PC: la PC no puede retomar
  // el STREAM hasta que ella misma envie STOP u OFF (ver encabezado).
  if(src==SRC_USB)usbLocked=false;else if(lastStreamSrc==SRC_USB)usbLocked=true;
  hold();reply(src,"OK retiene ultima consigna");return;
 }
 if(strcmp(line,"STREAM")==0){
  if(rs){reply(src,"ERR STREAM solo USB o Wi-Fi");return;}
  if(streaming){reply(src,ownsStream(src)?"OK STREAM activo":"ERR STREAM de otro origen; STOP primero");return;}
  if(src==SRC_USB&&usbLocked){reply(src,"ERR STOP desde el telefono; enviar STOP antes de STREAM");return;}
  if(moving){reply(src,"ERR BUSY; esperar o STOP");return;}
  hold();clearCal();streaming=true;streamSrc=lastStreamSrc=src;streamClient=wsClient;lastTrack=millis();
  reply(src,src==SRC_USB?"OK STREAM filtros HTML":"OK STREAM telefono");return;
 }
 // TRACKALL es una trama completa: U1q1 U1q2 ... UNq1 UNq2 (N = UNITS).
 // Validacion de toda la trama ANTES de modificar ninguna consigna.
 if(strcmp(cmd,"TRACKALL")==0){
  if(rs){reply(src,"ERR TRACKALL solo USB o Wi-Fi");return;}
  if(!streaming){reply(src,"ERR enviar STREAM primero");return;}
  if(!ownsStream(src)){reply(src,"ERR STREAM de otro origen; STOP primero");return;}
  float frame[UNITS][AXES];
  if(!parseFrame(strstr(line,"TRACKALL")+8,frame)){reply(src,"ERR TRACKALL requiere 2 angulos por unidad");return;}
  if(!validFrame(frame)){reply(src,"ERR trama/angulo/pulso fuera de rango");return;}
  memcpy(trackQ,frame,sizeof(trackQ));lastTrack=millis();reply(src,"OK TRACKALL");return;
 }
 // Manual exclusivo: seleccion 1..UNITS; las otras unidades reciben 0/0 (sus centros).
 if(strcmp(cmd,"MOVEUNIT")==0){
  int u=0;float frame[UNITS][AXES]={};
  if(sscanf(line,"%15s %d %f %f %c",cmd,&u,&a,&b,&extra)!=4||u<1||u>UNITS){reply(src,"ERR MOVEUNIT unidad q1 q2");return;}
  frame[u-1][0]=a;frame[u-1][1]=b;
  if(!validFrame(frame)){reply(src,"ERR angulo/pulso fuera de rango");return;}
  hold();clearCal();planFrame(frame);reply(src,"OK MOVEUNIT otras unidades al centro");return;
 }
 if(strcmp(cmd,"TRACK")==0&&sscanf(line,"%15s %f %f %c",cmd,&a,&b,&extra)==3){
  if(src!=SRC_USB){reply(src,"ERR TRACK solo USB");return;}
  if(!streaming){reply(src,"ERR enviar STREAM primero");return;}
  if(!ownsStream(src)){reply(src,"ERR STREAM de otro origen; STOP primero");return;}
  if(!validTarget(a,b)){reply(src,"ERR angulo/pulso fuera de rango");return;}
  trackQ[0][0]=a;trackQ[0][1]=b;lastTrack=millis();reply(src,"OK TRACK");return;
 }
 if(streaming){reply(src,"ERR STREAM activo; STOP antes de MOVE o CIRCLE");return;}
 if(moving){reply(src,"ERR BUSY; esperar o STOP");return;}
 if(strcmp(line,"CIRCLE")==0){
  if(!validTarget(RADIUS,RADIUS)||!validTarget(-RADIUS,-RADIUS)){reply(src,"ERR radio excede limites");return;}
  clearCal();circle=true;circleIndex=0;nextCircle();reply(src,"OK circulo por tramos");return;
 }
 if(strcmp(cmd,"MOVE")==0&&sscanf(line,"%15s %f %f %c",cmd,&a,&b,&extra)==3){
  if(!validTarget(a,b)){reply(src,"ERR angulo/pulso fuera de rango; limite angular +/-90 grados");return;}
  clearCal();circle=false;plan(a,b);reply(src,"OK MOVE");return;
 }
 reply(src,"ERR comando");
}
void poll(Stream& port,char* buf,size_t& n,bool& dropping,uint8_t src){
 for(int k=0;k<64&&port.available();k++){
  char c=port.read();if(c=='\r')continue;
  if(c=='\n'){if(!dropping){buf[n]=0;execute(buf,src);}n=0;dropping=false;}
  else if(!dropping){if(n<CMD_LEN-1)buf[n++]=c;else{n=0;dropping=true;}}
 }
}
// Telefono: cada mensaje WebSocket de texto es una linea de comando, sin '\n'.
// Las lineas de registro por USB empiezan con "WIFI" para que el HTML las ignore.
void onWs(uint8_t client,WStype_t type,uint8_t* payload,size_t length){
 if(type==WStype_CONNECTED){Serial.printf("WIFI telefono #%u conectado\n",client);return;}
 if(type==WStype_DISCONNECTED){
  Serial.printf("WIFI telefono #%u desconectado\n",client);
  if(streaming&&streamSrc==SRC_WIFI&&streamClient==client){hold();Serial.println("WIFI el telefono controlaba: retiene ultima consigna");}
  return;
 }
 if(type!=WStype_TEXT)return;
 wsClient=client;char line[CMD_LEN];
 if(length>=sizeof(line)){reply(SRC_WIFI,"ERR comando");return;}
 memcpy(line,payload,length);line[length]=0;execute(line,SRC_WIFI);
}
void servePhone(){http.sendHeader("Cache-Control","no-cache");http.send_P(200,"text/html; charset=utf-8",PHONE_PAGE);}
void redirectPhone(){http.sendHeader("Location","/");http.send(302,"text/plain","");}
bool wifiUp=false;
void startWifi(){
 WiFi.mode(WIFI_AP);WiFi.setTxPower(WIFI_POWER_8_5dBm);
 if(!WiFi.softAP(AP_SSID,AP_PASS,AP_CHANNEL)){Serial.println("WIFI no se pudo crear la red; USB sigue disponible");return;}
 if(!WiFi.softAPConfig(AP_IP,AP_IP,AP_MASK))Serial.println("WIFI no se pudo fijar la IP 192.168.4.1");
 // Repetir con la red ya creada: en el nucleo 3.x la llamada anterior puede no aplicarse.
 WiFi.setTxPower(WIFI_POWER_8_5dBm);
 Serial.printf("WIFI potencia %.1f dBm\n",int(WiFi.getTxPower())*0.25f);
 http.on("/",HTTP_GET,servePhone);http.onNotFound(redirectPhone);http.enableDelay(false);http.begin();
 ws.begin();ws.onEvent(onWs);ws.enableHeartbeat(2000,1000,2);wifiUp=true;
 Serial.printf("WIFI red %s lista: en el telefono abrir http://%s/\n",AP_SSID,WiFi.softAPIP().toString().c_str());
}
void initServos(){
 loadCal();
 if(!Wire.begin(21,22,I2C_HZ)){fault();return;}Wire.setTimeOut(20);
 if(!allOff()){fault();return;}bool a=initPCA(PCA[0]),b=initPCA(PCA[1]);healthy=a&&b;
 float centers[UNITS][AXES]={};
 if(!validFrame(centers)){allOff();healthy=false;Serial.println("ERR centros fuera de limites");return;}
 if(!healthy){fault();return;}
 Serial.println("MOVE/CIRCLE: VMAX=150 grados/s, AMAX=120 grados/s^2. TRACK: filtros HTML, sin perfil adicional.");
 Serial.printf("Listo: %d unidades. ARM, MOVE q1 q2, CIRCLE, STOP, OFF, STATUS, STREAM, TRACKALL u1q1 u1q2 ... u%dq1 u%dq2, MOVEUNIT unidad q1 q2, CALGET/CALUS/CALSET/CALLA/CALLB/CALCLR/CALEND/CALRESET. Fin de linea NL.\n",UNITS,UNITS,UNITS);
}
void setup(){
 digitalWrite(DIR485,LOW);pinMode(DIR485,OUTPUT);Serial.begin(115200);Bus.begin(19200,SERIAL_8N1,RX485,TX485);
 // PWM apagado primero; la red se crea aunque falle I2C (el telefono vera health=0).
 initServos();startWifi();
}
void loop(){
 uint32_t now=millis();if(uint32_t(now-tick)>=TS_MS){tick=now;updateMotion();}
 poll(Serial,usbLine,usbN,usbDrop,SRC_USB);poll(Bus,rsLine,rsN,rsDrop,SRC_RS);
 if(wifiUp){ws.loop();http.handleClient();}
}
