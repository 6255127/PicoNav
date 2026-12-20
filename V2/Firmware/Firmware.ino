// PicoNav 

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <TinyGPSPlus.h>
#include <Adafruit_BMP280.h>

int lcdCs = 17;
int lcdDc = 20;
int lcdRst = 21;
int touchCs = 22;

Adafruit_ILI9341 screen(&SPI, lcdDc, lcdCs, lcdRst);
XPT2046_Touchscreen touch(touchCs);
TinyGPSPlus gps;
Adafruit_BMP280 bmp;

int page = 0;
bool redraw = true;
bool bmpOk = false;
unsigned long lastDraw = 0;
unsigned long lastTap = 0;
unsigned long lastTrip = 0;

float seaLevel = 1013.25;
bool seaSet = false;

// trip
double tripMeters = 0;
float maxSpeed = 0;
unsigned long movingMs = 0;
double lastLat = 0;
double lastLng = 0;
bool haveLast = false;

// waypoint
bool haveWp = false;
double wpLat = 0;
double wpLng = 0;


bool hasFix() {
  if (gps.satellites.value() < 4) return false;
  if (gps.location.age() > 3000) return false;
  return true;
}

// prints a line, pads with spaces so old text gets erased
void show(int y, String text, uint16_t color) {
  while (text.length() < 18) text = text + " ";
  screen.setTextSize(2);
  screen.setTextColor(color, ILI9341_BLACK);
  screen.setCursor(8, y);
  screen.print(text);
}

void newScreen(String title) {
  screen.fillScreen(ILI9341_BLACK);
  show(8, title, ILI9341_CYAN);
}

String two(int n) {
  if (n < 10) return "0" + String(n);
  return String(n);
}

void updateTrip() {
  lastTrip = millis();
  if (!hasFix()) return;

  double lat = gps.location.lat();
  double lng = gps.location.lng();
  float speed = gps.speed.kmph();

  if (!haveLast) {
    lastLat = lat;
    lastLng = lng;
    haveLast = true;
    return;
  }

  double d = TinyGPSPlus::distanceBetween(lastLat, lastLng, lat, lng);

  // under 3m is just gps noise, over 200m is a jump
  if (speed > 2 && d > 3 && d < 200) {
    tripMeters = tripMeters + d;
    movingMs = movingMs + 1000;
    lastLat = lat;
    lastLng = lng;
  }
  if (d >= 200) {
    lastLat = lat;
    lastLng = lng;
  }

  if (speed > maxSpeed && speed < 400) maxSpeed = speed;
}

void checkTouch() {
  if (!touch.touched()) return;
  if (millis() - lastTap < 400) return;
  lastTap = millis();

  TS_Point p = touch.getPoint();
  int x = map(p.x, 200, 3800, 0, 240);   // rough numbers, tune on the board

  if (x < 80) page = page - 1;
  else if (x > 160) page = page + 1;
  else {
    if (page == 2) {
      tripMeters = 0;
      maxSpeed = 0;
      movingMs = 0;
      haveLast = false;
    }
    if (page == 3 && hasFix()) {
      wpLat = gps.location.lat();
      wpLng = gps.location.lng();
      haveWp = true;
    }
  }

  if (page > 3) page = 0;
  if (page < 0) page = 3;
  redraw = true;
}

// works out sea level pressure once, using the gps altitude
void setSeaLevel() {
  if (seaSet || !bmpOk || !hasFix()) return;
  if (gps.satellites.value() < 6) return;

  float pressure = bmp.readPressure() / 100.0;
  float f = 1.0 - gps.altitude.meters() / 44330.0;
  if (pressure <= 0 || f <= 0) return;

  seaLevel = pressure / pow(f, 5.255);
  seaSet = true;
}


void drawPosition() {
  if (redraw) newScreen("POSITION");

  if (hasFix()) show(40, "FIX OK", ILI9341_GREEN);
  else show(40, "searching...", ILI9341_RED);

  show(70, "Lat " + String(gps.location.lat(), 5), ILI9341_WHITE);
  show(100, "Lon " + String(gps.location.lng(), 5), ILI9341_WHITE);
  show(130, "Spd " + String(gps.speed.kmph(), 1) + " kmh", ILI9341_WHITE);
  show(160, "Sats " + String(gps.satellites.value()), ILI9341_WHITE);

  if (gps.time.isValid()) {
    int h = (gps.time.hour() + 3) % 24;   // gps time is utc, qatar is +3
    show(190, two(h) + ":" + two(gps.time.minute()) + ":" + two(gps.time.second()), ILI9341_WHITE);
  }
}

void drawAltitude() {
  if (redraw) newScreen("ALTITUDE");

  show(40, "GPS " + String(gps.altitude.meters(), 0) + " m", ILI9341_WHITE);

  if (bmpOk) {
    show(70, "Baro " + String(bmp.readAltitude(seaLevel), 0) + " m", ILI9341_WHITE);
    show(100, "Pres " + String(bmp.readPressure() / 100.0, 1) + " hPa", ILI9341_WHITE);
    show(130, "Temp " + String(bmp.readTemperature(), 1) + " C", ILI9341_WHITE);
  } else {
    show(70, "no bmp280", ILI9341_RED);
  }
}

void drawTrip() {
  if (redraw) newScreen("TRIP (mid=reset)");

  float avg = 0;
  if (movingMs > 0) avg = (tripMeters / 1000.0) / (movingMs / 3600000.0);

  show(40, "Dist " + String(tripMeters / 1000.0, 2) + " km", ILI9341_WHITE);
  show(70, "Max " + String(maxSpeed, 1) + " kmh", ILI9341_WHITE);
  show(100, "Avg " + String(avg, 1) + " kmh", ILI9341_WHITE);

  unsigned long sec = movingMs / 1000;
  show(130, "Time " + two(sec / 3600) + ":" + two((sec / 60) % 60) + ":" + two(sec % 60), ILI9341_WHITE);
}

void drawWaypoint() {
  if (redraw) newScreen("WAYPOINT (mid=save)");

  if (!haveWp) {
    show(40, "no waypoint", ILI9341_RED);
    return;
  }
  if (!hasFix()) {
    show(40, "no fix", ILI9341_RED);
    return;
  }

  double d = TinyGPSPlus::distanceBetween(gps.location.lat(), gps.location.lng(), wpLat, wpLng);
  double bearing = TinyGPSPlus::courseTo(gps.location.lat(), gps.location.lng(), wpLat, wpLng);

  if (d < 1000) show(40, "Dist " + String((int)d) + " m", ILI9341_WHITE);
  else show(40, "Dist " + String(d / 1000.0, 2) + " km", ILI9341_WHITE);

  String names[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  int i = ((int)bearing + 22) / 45;
  if (i == 8) i = 0;
  show(70, String((int)bearing) + " deg " + names[i], ILI9341_WHITE);
}

void setup() {
  Serial.begin(115200);

  // cs high first or the spi bus gets mixed up
  pinMode(lcdCs, OUTPUT);
  pinMode(touchCs, OUTPUT);
  digitalWrite(lcdCs, HIGH);
  digitalWrite(touchCs, HIGH);

  screen.begin();
  screen.setRotation(0);
  screen.fillScreen(ILI9341_BLACK);
  touch.begin(SPI);

  Serial1.setFIFOSize(512);   // gps data was getting lost while drawing
  Serial1.begin(9600);

  Wire.begin();
  bmpOk = bmp.begin(0x76);
  if (!bmpOk) bmpOk = bmp.begin(0x77);   // some boards use 0x77
}

void loop() {
  while (Serial1.available()) {
    gps.encode(Serial1.read());
  }

  checkTouch();
  setSeaLevel();
  if (millis() - lastTrip >= 1000) updateTrip();

  if (redraw || millis() - lastDraw >= 1000) {
    if (page == 0) drawPosition();
    if (page == 1) drawAltitude();
    if (page == 2) drawTrip();
    if (page == 3) drawWaypoint();
    redraw = false;
    lastDraw = millis();
  }
}
