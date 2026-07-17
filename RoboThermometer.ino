#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

const int oledSda = 22;
const int oledScl = 23;
const int tempPin = 18;
const int buzzerPin = 5;
const int screenWidth = 128;
const int screenHeight = 64;
const int oledReset = -1;
const int oledAddress = 0x3C;

const float coldEnterTemp = 26.0;
const float coldExitTemp = 26.0;
const float hotEnterTemp = 29.0;
const float hotExitTemp = 29.0;

const unsigned long sensorInterval = 2000;
const unsigned long frameInterval = 80;

Adafruit_SSD1306 display(screenWidth, screenHeight, &Wire, oledReset);
DHT dht(tempPin, DHT11);

enum FaceMode{coldMode, normalMode, hotMode};

FaceMode currentMode = normalMode;
unsigned long lastSensorRead = 0;
unsigned long lastFrameUpdate = 0;
uint32_t animationFrame = 0;
float temperatureC = NAN;

void beep(uint16_t frequency, uint16_t duration, uint16_t pauseAfter){
  tone(buzzerPin, frequency);
  delay(duration);
  noTone(buzzerPin);
  delay(pauseAfter);
}

void playModeSound(FaceMode mode){
  if(mode == coldMode){
    beep(280, 90, 50);
    beep(220, 90, 50);
    beep(160, 150, 15);
  }else if(mode == hotMode){
    beep(400, 75, 40);
    beep(520, 75, 40);
    beep(680, 130, 15);
  }else{
    beep(300, 85, 50);
    beep(300, 85, 50);
    beep(380, 140, 15);
  }
}

bool readSensor(){
  float newTemperature = dht.readTemperature();

  if(isnan(newTemperature)){
    Serial.println("DHT temperature reading failed.");
    return false;
  }

  temperatureC = newTemperature;
  return true;
}

FaceMode determineMode(float temperature){
  if(currentMode == coldMode){
    if(temperature >= hotEnterTemp)return hotMode;
    if(temperature >= coldExitTemp)return normalMode;
    return coldMode;
  }

  if(currentMode == hotMode){
    if(temperature <= coldEnterTemp)return coldMode;
    if(temperature <= hotExitTemp)return normalMode;
    return hotMode;
  }

  if(temperature <= coldEnterTemp)return coldMode;
  if(temperature >= hotEnterTemp)return hotMode;
  return normalMode;
}

int getBlinkAmount(uint32_t frame){
  int blinkFrame = frame % 62;

  if(blinkFrame == 54)return 75;
  if(blinkFrame == 55)return 40;
  if(blinkFrame == 56)return 8;
  if(blinkFrame == 57)return 40;
  if(blinkFrame == 58)return 75;

  return 100;
}

void drawThermometerIcon(int x, int y){
  display.drawRect(x + 2, y, 3, 7, SSD1306_WHITE);
  display.drawLine(x + 3, y + 3, x + 3, y + 8, SSD1306_WHITE);
  display.fillCircle(x + 3, y + 9, 2, SSD1306_WHITE);
}

void drawTopBar(){
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextWrap(false);

  String temperatureText = isnan(temperatureC) ? "--.-" : String(temperatureC, 1);
  int textWidth = temperatureText.length() * 6;
  int totalWidth = 10 + textWidth + 11;
  int startX = (screenWidth - totalWidth) / 2;

  drawThermometerIcon(startX, 2);
  display.setCursor(startX + 10, 4);
  display.print(temperatureText);

  int degreeX = startX + 10 + textWidth + 1;

  display.drawCircle(degreeX, 4, 1, SSD1306_WHITE);
  display.setCursor(degreeX + 3, 4);
  display.print("C");
  display.drawLine(0, 15, screenWidth - 1, 15, SSD1306_WHITE);
}

void drawSolidEye(int x, int centerY, int width, int maxHeight, int eyeOpen){
  int eyeHeight = maxHeight * eyeOpen / 100;

  if(eyeHeight < 2)eyeHeight = 2;

  int y = centerY - eyeHeight / 2;
  int cornerRadius = eyeHeight / 3;

  if(cornerRadius > 7)cornerRadius = 7;
  if(cornerRadius < 1)cornerRadius = 1;

  display.fillRoundRect(x, y, width, eyeHeight, cornerRadius, SSD1306_WHITE);
}

void drawSnowflake(int x, int y, int size){
  display.drawLine(x - size, y, x + size, y, SSD1306_WHITE);
  display.drawLine(x, y - size, x, y + size, SSD1306_WHITE);
  display.drawLine(x - size, y - size, x + size, y + size, SSD1306_WHITE);
  display.drawLine(x + size, y - size, x - size, y + size, SSD1306_WHITE);

  if(size >= 3){
    display.drawPixel(x - size, y - 1, SSD1306_WHITE);
    display.drawPixel(x - size, y + 1, SSD1306_WHITE);
    display.drawPixel(x + size, y - 1, SSD1306_WHITE);
    display.drawPixel(x + size, y + 1, SSD1306_WHITE);
    display.drawPixel(x - 1, y - size, SSD1306_WHITE);
    display.drawPixel(x + 1, y - size, SSD1306_WHITE);
    display.drawPixel(x - 1, y + size, SSD1306_WHITE);
    display.drawPixel(x + 1, y + size, SSD1306_WHITE);
  }

  display.fillCircle(x, y, 1, SSD1306_WHITE);
}

void drawSweatDrop(int x, int y, int size){
  display.fillTriangle(
    x, y,
    x - size, y + size + 3,
    x + size, y + size + 3,
    SSD1306_WHITE
  );

  display.fillCircle(x, y + size + 3, size, SSD1306_WHITE);
}

void drawNormalEyes(uint32_t frame, int eyeOpen){
  int bounce = (frame / 20) % 2;

  drawSolidEye(17, 42 + bounce, 38, 22, eyeOpen);
  drawSolidEye(73, 42 + bounce, 38, 22, eyeOpen);
}

void drawColdEyes(uint32_t frame, int eyeOpen){
  int shake = 0;

  if(frame % 4 == 0)shake = -2;
  else if(frame % 4 == 2)shake = 2;

  drawSolidEye(24 + shake, 41, 29, 27, eyeOpen);
  drawSolidEye(75 + shake, 41, 29, 27, eyeOpen);

  if(eyeOpen > 30){
    display.fillTriangle(
      24 + shake, 27,
      36 + shake, 27,
      24 + shake, 34,
      SSD1306_BLACK
    );

    display.fillTriangle(
      92 + shake, 27,
      104 + shake, 27,
      104 + shake, 34,
      SSD1306_BLACK
    );
  }

  int snowflake1Y = 19 + (frame % 42);
  int snowflake2Y = 18 + ((frame * 2) % 43);
  int snowflake3Y = 20 + ((frame + 15) % 41);
  int snowflake4Y = 18 + ((frame + 28) % 43);
  int snowflake5Y = 21 + ((frame * 2 + 10) % 39);

  drawSnowflake(8, snowflake1Y, 3);
  drawSnowflake(119, snowflake2Y, 3);
  drawSnowflake(64, snowflake3Y, 2);
  drawSnowflake(16, snowflake4Y, 2);
  drawSnowflake(111, snowflake5Y, 2);
}

void drawHotEyes(uint32_t frame, int eyeOpen){
  drawSolidEye(17, 44, 39, 18, eyeOpen);
  drawSolidEye(72, 44, 39, 18, eyeOpen);

  if(eyeOpen > 30){
    display.fillTriangle(
      17, 35,
      56, 35,
      56, 41,
      SSD1306_BLACK
    );

    display.fillTriangle(
      72, 35,
      111, 35,
      72, 41,
      SSD1306_BLACK
    );
  }

  int firstDropY = 18 + ((frame * 2) % 35);
  int secondDropY = 23 + ((frame + 15) % 28);

  drawSweatDrop(117, firstDropY, 3);
  drawSweatDrop(9, secondDropY, 2);
}

void drawFrame(FaceMode mode, uint32_t frame, int eyeOpen){
  display.clearDisplay();
  drawTopBar();

  if(mode == coldMode)drawColdEyes(frame, eyeOpen);
  else if(mode == hotMode)drawHotEyes(frame, eyeOpen);
  else drawNormalEyes(frame, eyeOpen);
}

void playTransition(FaceMode oldMode, FaceMode newMode){
  for(int eyeOpen = 100; eyeOpen >= 0; eyeOpen -= 20){
    drawFrame(oldMode, animationFrame, eyeOpen);
    display.display();
    delay(55);
  }

  drawFrame(newMode, animationFrame, 0);
  display.display();
  playModeSound(newMode);

  for(int eyeOpen = 0; eyeOpen <= 100; eyeOpen += 20){
    drawFrame(newMode, animationFrame, eyeOpen);
    display.display();
    delay(55);
  }
}

void setup(){
  Serial.begin(115200);
  pinMode(buzzerPin, OUTPUT);
  noTone(buzzerPin);

  Wire.begin(oledSda, oledScl);

  if(!display.begin(SSD1306_SWITCHCAPVCC, oledAddress)){
    Serial.println("OLED initialization failed.");
    while(true)delay(1000);
  }

  display.clearDisplay();
  display.display();

  dht.begin();
  delay(2000);

  if(readSensor()){
    if(temperatureC <= coldEnterTemp)currentMode = coldMode;
    else if(temperatureC >= hotEnterTemp)currentMode = hotMode;
  }

  for(int eyeOpen = 0; eyeOpen <= 100; eyeOpen += 20){
    drawFrame(currentMode, animationFrame, eyeOpen);
    display.display();
    delay(55);
  }

  playModeSound(currentMode);

  lastSensorRead = millis();
  lastFrameUpdate = millis();
}

void loop(){
  unsigned long now = millis();

  if(now - lastSensorRead >= sensorInterval){
    lastSensorRead = now;

    if(readSensor()){
      FaceMode newMode = determineMode(temperatureC);

      Serial.print("Temperature: ");
      Serial.print(temperatureC, 1);
      Serial.print(" C | Mode: ");

      if(newMode == coldMode)Serial.println("COLD");
      else if(newMode == hotMode)Serial.println("HOT");
      else Serial.println("NORMAL");

      if(newMode != currentMode){
        playTransition(currentMode, newMode);
        currentMode = newMode;
        lastSensorRead = millis();
        lastFrameUpdate = millis();
      }
    }
  }

  if(now - lastFrameUpdate >= frameInterval){
    lastFrameUpdate = now;
    animationFrame++;

    drawFrame(
      currentMode,
      animationFrame,
      getBlinkAmount(animationFrame)
    );

    display.display();
  }
}