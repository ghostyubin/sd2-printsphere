// ============================================================
// SD2 PrintSphere v4.0 — TFT_eSPI + GFX FreeFont + Bambu Lab Logo
// ============================================================

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include <math.h>

TFT_eSPI tft;
#define LCD_BL_PIN 5

#define BG_BLACK  0x0000
#define C_RING    0x07E0
#define C_TRACK   0x2104
#define C_TEXT    0xFFFF
#define C_DIM     0x8410
#define C_CYAN    0x07FF
#define C_ORANGE  0xFD20
#define C_DEG     0xD3E0  // #d77d00 orange-yellow for °C
#define C_BLUE    0x5D1F
#define C_RED     0xF800

#define RING_CX    120
#define RING_CY    120
#define RING_OUTER 112
#define RING_INNER  96
#define ARC_START  180

// Bambu Lab logo 24x32 bitmap
#define BAMBU_LOGO_W 24
#define BAMBU_LOGO_H 32
const uint8_t BAMBU_LOGO[] PROGMEM = {
  0xFF, 0xE7, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF,
  0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF,
  0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF,
  0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xE7,
  0xFF, 0xFF, 0xE1, 0xFF, 0xFF, 0xEE, 0x3F, 0xFF,
  0xEF, 0x8F, 0xFF, 0xEF, 0xF1, 0xFF, 0xEF, 0xFC,
  0xFF, 0xCF, 0xFF, 0xFE, 0x2F, 0xFF, 0xF8, 0xEF,
  0xFF, 0xC7, 0xEF, 0xFF, 0x1F, 0xEF, 0xFF, 0xFF,
  0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF,
  0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF,
  0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF,
  0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xE7, 0xFF
};

struct PrinterState {
  float progress=-1, nozzleTemp=-1, bedTemp=-1;
  int remainingMin=-1, currentLayer=-1, totalLayers=-1;
  String status="idle"; bool online=false;
} pr;

unsigned long lastP=0,lastT=0,lastC=0,lastD=0,lastW=0;

// ========== API ==========
void wifiConnect(){ WiFi.begin(WIFI_SSID,WIFI_PASSWORD); int t=0; while(WiFi.status()!=WL_CONNECTED&&t++<40)delay(500); }
String haGet(const String& e){ if(WiFi.status()!=WL_CONNECTED)return""; WiFiClient c; HTTPClient h; h.begin(c,"http://"+String(HA_HOST)+":"+String(HA_PORT)+"/api/states/"+e); h.addHeader("Authorization","Bearer "+String(HA_TOKEN)); h.addHeader("Content-Type","application/json"); int code=h.GET(); String b=(code==200)?h.getString():""; h.end(); return b; }
float parseF(const String& j){ if(j.length()<10)return -1; JsonDocument d; if(deserializeJson(d,j))return -1; const char*s=d["state"]; if(!s||!strcmp(s,"unavailable")||!strcmp(s,"unknown")||!strcmp(s,"None"))return -1; return atof(s); }
String parseS(const String& j){ if(j.length()<10)return"unknown"; JsonDocument d; if(deserializeJson(d,j))return"error"; const char*s=d["state"]; return s?s:"unknown"; }
int parseInt(const String& j){ if(j.length()<10)return -1; JsonDocument d; if(deserializeJson(d,j))return -1; const char*s=d["state"]; if(!s||!strcmp(s,"unavailable")||!strcmp(s,"unknown")||!strcmp(s,"None"))return -1; return atoi(s); }
int parseRem(const String& j){ if(j.length()<10)return -1; JsonDocument d; if(deserializeJson(d,j))return -1; const char*s=d["state"]; if(!s||!strcmp(s,"unavailable")||!strcmp(s,"unknown")||!strcmp(s,"None"))return -1; char*e; float f=strtof(s,&e); if(e!=s&&*e=='\0')return(int)(f*60+0.5f); int h,m,sec; if(sscanf(s,"%d:%d:%d",&h,&m,&sec)>=2)return h*60+m; return -1; }

void fetchAll(){ if(WiFi.status()!=WL_CONNECTED)return; float p=parseF(haGet("sensor." PRINTER_ID "_print_progress")); if(p>=0){pr.progress=p;pr.online=true;} pr.status=parseS(haGet("sensor." PRINTER_ID "_print_status")); int rt=parseRem(haGet("sensor." PRINTER_ID "_remaining_time")); if(rt>=0)pr.remainingMin=rt; int cl=parseInt(haGet("sensor." PRINTER_ID "_current_layer")); if(cl>=0)pr.currentLayer=cl; int tl=parseInt(haGet("sensor." PRINTER_ID "_total_layer_count")); if(tl<0)tl=parseInt(haGet("sensor." PRINTER_ID "_total_layer")); if(tl>=0)pr.totalLayers=tl; }
void fetchTemps(){ if(WiFi.status()!=WL_CONNECTED)return; float v=parseF(haGet("sensor." PRINTER_ID "_nozzle_temp")); if(v<0)v=parseF(haGet("sensor." PRINTER_ID "_nozzle_temperature")); pr.nozzleTemp=v; v=parseF(haGet("sensor." PRINTER_ID "_bed_temp")); if(v<0)v=parseF(haGet("sensor." PRINTER_ID "_bed_temperature")); pr.bedTemp=v; }

// ========== 绘图 ==========
void drawBold(const char* s, int32_t x, int32_t y){ tft.drawString(s,x,y); tft.drawString(s,x+1,y); }

void drawTemp(float v, int32_t cx, int32_t cy){
  tft.setFreeFont(&FreeMonoBold12pt7b);
  tft.setTextDatum(TL_DATUM);  // use top-left for precise control
  char b[8];
  if(v>=0){
    snprintf(b,sizeof(b),"%d",(int)v);
    int16_t num_w = tft.textWidth(b);
    int16_t gap = 3;
    // total width: num + gap(3) + circle(5px) + gap(2) + C(8px)
    int16_t total_w = num_w + 3 + 5 + 2 + 8;
    int16_t start_x = cx - total_w/2;  // center the whole unit
    int16_t y = cy - 7;  // baseline offset for FreeFont
    tft.setTextColor(C_TEXT,BG_BLACK);
    tft.setTextPadding(total_w);  // only clear temp text area, not ring
    // draw number
    tft.drawString(b, start_x, y);
    // degree circle (hollow ring, like °)
    int16_t circle_x = start_x + num_w + gap + 2;
    tft.drawCircle(circle_x, y+2, 2, C_DEG);
    // draw C
    tft.setTextColor(C_DEG,BG_BLACK);
    tft.setTextPadding(0);
    tft.drawString("C", circle_x + 2 + 2, y);
  }
  else { 
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_DIM,BG_BLACK); 
    tft.setTextPadding(30); 
    tft.drawString("--",cx,cy); 
  }
  tft.setTextFont(4);
}

void drawArcW(uint32_t s, uint32_t e, uint32_t c){
  if(e>360){ tft.drawArc(RING_CX,RING_CY,RING_OUTER,RING_INNER,s,360,c,BG_BLACK,false); tft.drawArc(RING_CX,RING_CY,RING_OUTER,RING_INNER,0,e-360,c,BG_BLACK,false); }
  else tft.drawArc(RING_CX,RING_CY,RING_OUTER,RING_INNER,s,e,c,BG_BLACK,false);
}

void drawRing(float p){
  static bool fst=true; static uint32_t prev=0;
  if(fst){
    // Draw track in two halves to avoid 0→360 junction gap
    tft.drawArc(RING_CX,RING_CY,RING_OUTER,RING_INNER,0,180,C_TRACK,BG_BLACK,false);
    tft.drawArc(RING_CX,RING_CY,RING_OUTER,RING_INNER,180,360,C_TRACK,BG_BLACK,false);
    fst=false;
  }
  uint32_t s=0;
  if(p>0){ s=(uint32_t)(p*3.6f+0.5f); if(s<1)s=1; if(s>360)s=360; }
  if(s==prev)return;
  uint32_t drawStart = ARC_START + prev;
  uint32_t drawEnd   = ARC_START + s;
  if(s>prev) drawArcW(drawStart, drawEnd+1, C_RING);
  else       drawArcW(drawEnd, drawStart+1, C_TRACK);
  prev=s;
}

bool isRunning(const String& s){ return s.equalsIgnoreCase("running")||s.equalsIgnoreCase("printing"); }

void renderUI(){
  tft.startWrite();
  char b[32];
  float prog=(pr.progress>=0&&pr.progress<=100)?pr.progress:-1;
  bool a=isRunning(pr.status);
  drawRing(prog>=0?prog:0);

  tft.setTextFont(4); tft.setTextDatum(MC_DATUM); tft.setTextColor(C_TEXT,BG_BLACK); tft.setTextPadding(100);
  if(prog>=0)snprintf(b,sizeof(b),"%d%%",(int)prog); else strcpy(b,"--");
  drawBold(b,RING_CX,52);

  tft.setTextFont(4); tft.setTextDatum(MC_DATUM); tft.setTextPadding(140);
  if(a){ tft.setTextColor(C_RING,BG_BLACK); drawBold("printing",RING_CX,82); }
  else if(pr.status.equalsIgnoreCase("paused")){ tft.setTextColor(C_ORANGE,BG_BLACK); drawBold("paused",RING_CX,82); }
  else if(pr.status.equalsIgnoreCase("finish")||pr.status.equalsIgnoreCase("complete")){ tft.setTextColor(C_BLUE,BG_BLACK); drawBold("done",RING_CX,82); }
  else if(pr.status.equalsIgnoreCase("error")){ tft.setTextColor(C_RED,BG_BLACK); drawBold("error",RING_CX,82); }
  else { tft.setTextColor(C_DIM,BG_BLACK); drawBold("idle",RING_CX,82); }

  // Bambu Lab logo
  tft.drawBitmap(108, 102, BAMBU_LOGO, BAMBU_LOGO_W, BAMBU_LOGO_H, C_RING);

  tft.setTextFont(1); tft.setTextDatum(MC_DATUM); tft.setTextColor(C_DIM,BG_BLACK); tft.setTextPadding(60);
  tft.drawString("NOZZLE",68,104);
  tft.drawString("BED",172,104);

  tft.setTextFont(4); tft.setTextColor(C_TEXT,BG_BLACK); tft.setTextPadding(80); tft.setTextDatum(MC_DATUM);
  drawTemp(pr.nozzleTemp,68,121);
  drawTemp(pr.bedTemp,172,121);

  tft.setFreeFont(&FreeSansBold9pt7b); tft.setTextDatum(MC_DATUM); tft.setTextColor(C_TEXT,BG_BLACK); tft.setTextPadding(120);
  if(pr.currentLayer>=0&&pr.totalLayers>0) snprintf(b,sizeof(b),"layer: %d / %d",pr.currentLayer,pr.totalLayers);
  else strcpy(b,"layer: --");
  tft.drawString(b,RING_CX,162);

  tft.setTextFont(4); tft.setTextColor(C_CYAN,BG_BLACK); tft.setTextPadding(100);
  if(pr.remainingMin>0){ int h=pr.remainingMin/60,m=pr.remainingMin%60; if(h>0)snprintf(b,sizeof(b),"%dh %dm",h,m); else snprintf(b,sizeof(b),"%dm",m); }
  else strcpy(b,"--");
  drawBold(b,RING_CX,192);

  tft.endWrite();
}

void renderOffline(){
  tft.startWrite(); tft.fillScreen(BG_BLACK);
  tft.drawArc(RING_CX,RING_CY,RING_OUTER,RING_INNER,0,360,C_TRACK,BG_BLACK,false);
  tft.setTextFont(4); tft.setTextDatum(MC_DATUM); tft.setTextColor(C_ORANGE,BG_BLACK); tft.drawString("OFFLINE",RING_CX,108);
  tft.setTextFont(2); tft.setTextColor(C_DIM,BG_BLACK); tft.drawString("Printer Offline",RING_CX,138);
  tft.endWrite();
}

void setup(){
  Serial.begin(115200); delay(500);
  tft.begin(); tft.invertDisplay(1); tft.setRotation(0);
  pinMode(LCD_BL_PIN,OUTPUT); analogWriteRange(255); analogWriteFreq(1000); analogWrite(LCD_BL_PIN,255-153);
  tft.fillScreen(BG_BLACK);
  wifiConnect();
  if(WiFi.status()==WL_CONNECTED){ fetchAll(); fetchTemps(); lastP=lastT=lastC=millis(); }
}

void loop(){
  unsigned long n=millis();
  if(n-lastW>30000){ lastW=n; if(WiFi.status()!=WL_CONNECTED)wifiConnect(); }
  if(WiFi.status()!=WL_CONNECTED){ delay(1000); return; }
  if(n-lastP>=POLL_PROGRESS){ lastP=n; fetchAll(); }
  if(n-lastT>=POLL_TEMP){ lastT=n; fetchTemps(); }
  if(n-lastD>=DISPLAY_REFRESH){ lastD=n; if(pr.online||pr.progress>=0)renderUI(); else renderOffline(); }
  delay(50);
}
