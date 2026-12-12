// PicoNav
// p1 lcd cs, p2 lcd dc, p3 lcd rst, p4 touch cs, p5 sd cs
// p6 battery, p7 lora aux, p8 lora m0, p9 lora m1
// pg = page (0 pos, 1 compass, 2 alt, 3 trip, 4 waypoint, 5 system)
// touch: left = back, right = next, middle = page action

#include <SPI.h>
#include <Wire.h>
#include <SD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <TinyGPSPlus.h
#include <Adafruit_BMP280.h>
#include <QMC5883LCompass.h>

int p1 = 17;
int p2 = 20;
int p3 = 21;
int p4 = 22;
int p5 = 13;
int p6 = 26;
int p7 = 7;
int p8 = 10;
int p9 = 11;

Adafruit_ILI9341 s(&SPI, p2, p1, p3);   // screen
XPT2046_Touchscreen t(p4);              // touch
TinyGPSPlus g;                          // gps, uses Serial1
Adafruit_BMP280 b;                      // barometer
QMC5883LCompass cm;                     // compass

int pg = 0;
bool newpg = true;      // true right after a page change
bool bmpok = false;
bool sdok = false;
bool fliptouch = false; // set true if left/right are swapped
bool down = false;      // finger is on the screen

float decl = 2.6;       // magnetic declination, 2.6 fro doha
float sealvl = 1013.25;  //doha sea level is 10 to 15 m above sealvl
bool seadone = false;

// timers
unsigned long t1 = 0;   // last draw
unsigned long t2 = 0;   // last tap
unsigned long t3 = 0;   // last sd save
unsigned long t4 = 0;   // last lora send
unsigned long t5 = 0;   // last trip update

// old needle end, needed to erase it
int ox1 = 120;   // compass page
int oy1 = 190;
int ox2 = 120;   // waypoint page
int oy2 = 190;

// trip
double trip = 0;        // meters
float maxsp = 0;
unsigned long movems = 0;   // time spent moving
double lat1 = 0;        // last counted point
double lng1 = 0;
bool have1 = false;

// waypoint
bool havewp = false;
double wplat = 0;
double wplng = 0;

// lora
String m1 = "";         // last full msg
String m2 = "";         // msg still coming in
bool haveother = false; // got a pos from the other node
float olat = 0;
float olng = 0;


// fix = 4+ sats and fresh data
bool fix() {
  if (g.satellites.value() < 4) return false;
  if (g.location.age() > 3000) return false;   // data older than 3s
  return true;
}

// print 1 line. pads with spaces so the old text gets covered
void say(int y, String w, uint16_t col) {
  while (w.length() < 18) {
    w = w + " ";
  }
  s.setTextSize(2);
  s.setTextColor(col, ILI9341_BLACK);
  s.setCursor(8, y);
  s.print(w);
}

// full clear, only used on page change
void clr(String title, String hint) {
  s.fillScreen(ILI9341_BLACK);
  say(8, title, ILI9341_CYAN);
  s.setTextSize(1);
  s.setTextColor(ILI9341_DARKGREY, ILI9341_BLACK);
  s.setCursor(8, 305);
  s.print(hint);
}

// 5 -> "05"
String two(int n) {
  if (n < 10) return "0" + String(n);
  return String(n);
}

// 2 equal resistors, so adc sees half the voltage
float getbat() {
  int raw = analogRead(p6);
  float v = raw * 3.3 / 4095;
  //multiply return value by 2 to compnsate
  return v * 2;  
}

// rough %, lipo isnt linear
int batpct() {
  // bat% = bat volatge /batt range
  int r = (getbat() - 3.3) / (4.2 - 3.3) * 100;
  if (r > 100) r = 100;
  if (r < 0) r = 0;
  return r;
}

// heading in degrees (0-359)
float gethead() {
  cm.read();
  float h = cm.getAzimuth() + decl;
  if (h >= 360) h = h - 360;
  if (h < 0) h = h + 360;
  return h;
}

void resettrip() {
  // evrything =0
  trip = 0;
  maxsp = 0;
  movems = 0;
  have1 = false;
}

// called every 1s
void updatetrip() {
  t5 = millis();
  if (!fix()) return;

  double la = g.location.lat();
  double lo = g.location.lng();
  float sp = g.speed.kmph();

  if (!have1) {
    lat1 = la;
    lng1 = lo;
    have1 = true;
    return;
  }

  double d = TinyGPSPlus::distanceBetween(lat1, lng1, la, lo);

  if (d >= 200) {
    // gps jumped (lost signal), restart from here
    lat1 = la;
    lng1 = lo;
  } else if (sp > 2 && d > 3) {
    // moving, and more than gps noise (3m)
    trip = trip + d;
    movems = movems + 1000;
    lat1 = la;
    lng1 = lo;
  }

  if (sp > maxsp && sp < 400) maxsp = sp;
}

// save current pos as waypoint (also logs it to sd)
void savewp() {
  if (!fix()) return;
  wplat = g.location.lat();
  wplng = g.location.lng();
  havewp = true;

  if (sdok) {
    File f = SD.open("waypoints.csv", FILE_WRITE);
    if (f) {
      f.print(wplat, 6);
      f.print(",");
      f.println(wplng, 6);
      f.close();
    }
  }
}

// touch: only counts a new press, not a held finger
void tap() {
  if (!t.touched()) {
    down = false;
    return;
  }
  if (down) return;
  down = true;
  if (millis() - t2 < 300) return;   // debounce
  t2 = millis();

  TS_Point p = t.getPoint();
  int x = map(p.x, 200, 3800, 0, 240);   // rough range, tune on the board
  if (x < 0) x = 0;
  if (x > 240) x = 240;
  if (fliptouch) x = 240 - x;

  if (x < 80) {
    pg = pg - 1;
    newpg = true;
  } else if (x > 160) {
    pg = pg + 1;
    newpg = true;
  } else {
    // middle = action of the current page
    if (pg == 3) resettrip();
    if (pg == 4) savewp();
    t1 = 0;   // redraw now
  }

  if (pg > 5) pg = 0;
  if (pg < 0) pg = 5;
}

// sets sea level pressure once from gps altitude
// baro drifts with weather so re check from gps
void sea() {
  if (seadone || !bmpok || !fix()) return;
  if (g.satellites.value() < 6) return;   // wait for a better fix

  float pr = b.readPressure() / 100.0;
  float f = 1.0 - g.altitude.meters() / 44330.0;
  if (pr <= 0 || f <= 0) return;

  sealvl = pr / pow(f, 5.255);
  seadone = true;
}

// 1 row in track.csv
void savesd() {
  t3 = millis();

  bool isnew = !SD.exists("track.csv");   // write header only once

  File f = SD.open("track.csv", FILE_WRITE);
  if (!f) return;

  if (isnew) f.println("time,lat,lng,alt,speed");

  if (g.time.isValid()) {
    f.print(two(g.time.hour()) + ":" + two(g.time.minute()) + ":" + two(g.time.second()));
  }
  f.print(",");
  f.print(g.location.lat(), 6);
  f.print(",");
  f.print(g.location.lng(), 6);
  f.print(",");
  f.print(g.altitude.meters(), 1);
  f.print(",");
  f.println(g.speed.kmph(), 1);
  f.close();
}

// e22 is in transparent mode, so plain text works
void sendlora() {
  if (digitalRead(p7) == LOW) return;   // aux low = module busy
  if (!fix()) return;

  Serial2.print(g.location.lat(), 5);
  Serial2.print(",");
  Serial2.println(g.location.lng(), 5);
  t4 = millis();
}

// reads msgs from the other node, format "lat,lng"
void readlora() {
  while (Serial2.available()) {
    char ch = Serial2.read();

    if (ch == '\n') {
      if (m2.length() > 0) {
        m1 = m2;

        // pull the position out of the msg
        int c = m2.indexOf(',');
        if (c > 0) {
          float a = m2.substring(0, c).toFloat();
          float o = m2.substring(c + 1).toFloat();
          if (a != 0 || o != 0) {
            olat = a;
            olng = o;
            haveother = true;
          }
        }
      }
      m2 = "";
    } else if (ch != '\r') {
      m2 += ch;
    }

    if (m2.length() > 30) m2 = "";   // too long, must be noise
  }
}


// 3 pages 

void page1() {
  if (newpg) clr("POSITION", "left / right = change page");

  if (fix()) say(40, "FIX OK", ILI9341_GREEN);
  else say(40, "searching...", ILI9341_RED);

  say(70, "Lat " + String(g.location.lat(), 5), ILI9341_WHITE);
  say(100, "Lon " + String(g.location.lng(), 5), ILI9341_WHITE);
  say(130, "Spd " + String(g.speed.kmph(), 1) + " kmh", ILI9341_WHITE);
  say(160, "Sats " + String(g.satellites.value()), ILI9341_WHITE);
  say(190, "HDOP " + String(g.hdop.hdop(), 1), ILI9341_WHITE);

  if (g.time.isValid()) {
    int h = (g.time.hour() + 3) % 24;   // gps time is utc, qatar = +3
    say(220, two(h) + ":" + two(g.time.minute()) + ":" + two(g.time.second()), ILI9341_WHITE);
  } else {
    say(220, "--:--:--", ILI9341_WHITE);
  }
}

void page2() {
  if (newpg) {
    clr("COMPASS", "left / right = change page");
    s.drawCircle(120, 190, 75, ILI9341_WHITE);
    ox1 = 120;
    oy1 = 190;
  }
// void page2() {
//   if (newpg) {
//     clr("COMPASS", "left / right = change page");
//     s.drawCircle(12, 19, 7.5, ILI9341_WHITE);
//     ox1 = 180;
//     oy1 = 20;
//   }
  float h = gethead();

  // needle points north, so it turns opposite to the heading
  float a = -h * DEG_TO_RAD;
  int x = 120 + 67 * sin(a);
  int y = 190 - 67 * cos(a);
  s.drawLine(120, 190, ox1, oy1, ILI9341_BLACK);   // erase old needle
  s.drawLine(120, 190, x, y, ILI9341_RED);
  ox1 = x;
  oy1 = y;

  String d[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  int i = (h + 22) / 45;
  if (i == 8) i = 0;
  say(40, String((int)h) + " deg " + d[i], ILI9341_WHITE);
}

void page3() {
  if (newpg) clr("ALTITUDE", "left / right = change page");

  say(40, "GPS " + String(g.altitude.meters(), 0) + " m", ILI9341_WHITE);

  if (bmpok) {
    say(70, "Baro " + String(b.readAltitude(sealvl), 0) + " m", ILI9341_WHITE);
    say(100, "Pres " + String(b.readPressure() / 100.0, 1) + " hPa", ILI9341_WHITE);
    say(130, "Temp " + String(b.readTemperature(), 1) + " C", ILI9341_WHITE);
  } else {
    say(70, "no bmp280", ILI9341_RED);
  }
}

void page4() {
  if (newpg) clr("TRIP", "middle = reset trip");

  float avg = 0;
  if (movems > 0) avg = (trip / 1000.0) / (movems / 3600000.0);   //covert into km/hours

  // meters under 1km, km after that
  if (trip < 1000) say(40, "Dist " + String((int)trip) + " m", ILI9341_WHITE);
  else say(40, "Dist " + String(trip / 1000.0, 2) + " km", ILI9341_WHITE);

  say(70, "Max " + String(maxsp, 1) + " kmh", ILI9341_WHITE);
  say(100, "Avg " + String(avg, 1) + " kmh", ILI9341_WHITE);

  unsigned long sec = movems / 1000;
  say(130, "Time " + two(sec / 3600) + ":" + two((sec / 60) % 60) + ":" + two(sec % 60), ILI9341_WHITE);
}

void page5() {
  if (newpg) {
    clr("WAYPOINT", "middle = save this spot");
    s.drawCircle(120, 190, 75, ILI9341_WHITE);
    ox2 = 120;
    oy2 = 190;
  }

  if (!havewp) {
    say(40, "no waypoint", ILI9341_RED);
    say(65, "tap middle to", ILI9341_WHITE);
    say(90, "save a spot", ILI9341_WHITE);
    return;
  }

  if (!fix()) {
    say(40, "no fix", ILI9341_RED);
    say(65, "", ILI9341_WHITE);
    say(90, "", ILI9341_WHITE);
    return;
  }

  double la = g.location.lat();
  double lo = g.location.lng();
  double d = TinyGPSPlus::distanceBetween(la, lo, wplat, wplng);
  double br = TinyGPSPlus::courseTo(la, lo, wplat, wplng);

  if (d < 1000) say(40, "Dist " + String((int)d) + " m", ILI9341_WHITE);
  else say(40, "Dist " + String(d / 1000.0, 2) + " km", ILI9341_WHITE);
  say(65, "Brg " + String((int)br) + " deg", ILI9341_WHITE);
  say(90, "", ILI9341_WHITE);

  // arrow angle = bearing to the waypoint minus where we face
  float a = (br - gethead()) * DEG_TO_RAD;
  int x = 120 + 67 * sin(a);
  int y = 190 - 67 * cos(a);
  s.drawLine(120, 190, ox2, oy2, ILI9341_BLACK);
  s.drawLine(120, 190, x, y, ILI9341_GREEN);
  ox2 = x;
  oy2 = y;
}

void page6() {
  if (newpg) clr("SYSTEM", "left / right = change page");

  int r = batpct();
  uint16_t col = ILI9341_GREEN;
  if (r < 20) col = ILI9341_RED;
  say(40, String(getbat(), 2) + " V " + String(r) + "%", col);

  if (sdok) say(70, "SD ok", ILI9341_GREEN);
  else say(70, "SD missing", ILI9341_RED);

  say(100, "Up " + String(millis() / 60000) + " min", ILI9341_WHITE);
  say(130, "LoRa rx:", ILI9341_CYAN);

  if (m1 == "") say(160, "nothing yet", ILI9341_WHITE);
  else say(160, m1, ILI9341_WHITE);

  // distance to the other node
  if (haveother && fix()) {
    double d = TinyGPSPlus::distanceBetween(g.location.lat(), g.location.lng(), olat, olng);
    if (d < 1000) say(190, "Node " + String((int)d) + " m", ILI9341_WHITE);
    else say(190, "Node " + String(d / 1000.0, 2) + " km", ILI9341_WHITE);
  } else {
    say(190, "Node --", ILI9341_WHITE);
  }
}

void draw() {
  if (pg == 0) page1();
  if (pg == 1) page2();
  if (pg == 2) page3();
  if (pg == 3) page4();
  if (pg == 4) page5();
  if (pg == 5) page6();
  newpg = false;
}


void setup() {
  Serial.begin(115200);

  // all cs pins high first, or the spi bus gets mixed up
  pinMode(p1, OUTPUT);
  pinMode(p4, OUTPUT);
  pinMode(p5, OUTPUT);
  digitalWrite(p1, HIGH);
  digitalWrite(p4, HIGH);
  digitalWrite(p5, HIGH);

  // m0 + m1 low = normal mode for the e22
  pinMode(p8, OUTPUT);
  pinMode(p9, OUTPUT);
  digitalWrite(p8, LOW);
  digitalWrite(p9, LOW);
  pinMode(p7, INPUT);

  analogReadResolution(12);

  s.begin();
  s.setRotation(0);
  s.fillScreen(ILI9341_BLACK);
  say(8, "booting...", ILI9341_WHITE);

  t.begin(SPI);

  // bigger buffer, gps data got lost while the screen was drawing
  Serial1.setFIFOSize(512);
  Serial1.begin(9600);
  Serial2.begin(9600);

  Wire.begin();
  bmpok = bmp_start();
  cm.init();
  cm.setCalibration(-1500, 1500, -1500, 1500, -1500, 1500);   // placeholder, needs a real calibraton (figure 8)

  sdok = SD.begin(p5);

  Serial.println("setup done");
}

// some bmp280 boards use 0x77 instead of 0x76
bool bmp_start() {
  if (b.begin(0x76)) return true;
  if (b.begin(0x77)) return true;
  return false;
}

void loop() {
  while (Serial1.available()) {
    g.encode(Serial1.read());
  }

  readlora();
  tap();
  sea();

  if (millis() - t5 >= 1000) updatetrip();

  // compass + waypoint pages redraw faster
  int wait = 1000;
  if (pg == 1 || pg == 4) wait = 200;

  if (newpg || millis() - t1 >= wait) {
    draw();
    t1 = millis();
  }

  if (sdok && fix() && millis() - t3 >= 5000) savesd();
  if (fix() && millis() - t4 >= 15000) sendlora();
}