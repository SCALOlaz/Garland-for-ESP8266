#pragma once
/*
  Effects and List
  SCALOlaz 10.07.2024 - 20.11.2024
  Разделено на два файла для удобства редактирования и оперирования
*/
#include "util.h"
#include "effects.h"
#include "effects_list.h"

// Специальные функции

// залить все
void fillAllMatrix(CRGB color) {
  for (int i = 0; i < (int)db["num_leds_m"]; i++) {
    ledss[i] = color;
  }
}

// функция получения цвета пикселя по его номеру
uint32_t getPixColorMatrix(int thisPixel) {
  if (thisPixel < 0 || thisPixel > (int)db["num_leds_m"] - 1) return 0;
  return (((uint32_t)ledss[thisPixel].r << 16) | ((long)ledss[thisPixel].g << 8 ) | (long)ledss[thisPixel].b);
}

// **************** НАСТРОЙКА МАТРИЦЫ ****************
static uint8_t _g_x, _g_y;           // Координаты X и Y, рассчитанные по распайке и направлению матрицы
static uint8_t _g_width, _g_type;    // Рабочие ширина и тип раскладки
byte maxDim = max((uint8_t)db["width"], (uint8_t)db["height"]);

void getMatrixUniverse() {
  if (db["conangle"] == 0 && db["stripdir"] == 0) {
    _g_width = db["width"];
    _g_type = 0;
  }
  else if (db["conangle"] == 0 && db["stripdir"] == 1) {
    _g_width = db["height"];
    _g_type = 1;
  }
  else if (db["conangle"] == 1 && db["stripdir"] == 0) {
    _g_width = db["width"];
    _g_type = 2;
  }
  else if (db["conangle"] == 1 && db["stripdir"] == 3) {
    _g_width = db["height"];
    _g_type = 3;
  }
  else if (db["conangle"] == 2 && db["stripdir"] == 2) {
    _g_width = db["width"];
    _g_type = 4;
  }
  else if (db["conangle"] == 2 && db["stripdir"] == 3) {
    _g_width = db["height"];
    _g_type = 5;
  }
  else if (db["conangle"] == 3 && db["stripdir"] == 2) {
    _g_width = (uint8_t)db["width"];
    _g_type = 6;
  }
  else if (db["conangle"] == 3 && db["stripdir"] == 1) {
    _g_width = (uint8_t)db["height"];
    _g_type = 7;
  }
  else {
    _g_width = (uint8_t)db["width"];
    _g_type = 8;
  }
  maxDim = max((uint8_t)db["width"], (uint8_t)db["height"]);
  Serial.print("Score _g_type: ");Serial.print(_g_type);Serial.print(", _g_width: ");Serial.println(_g_width);
}
void getMatrixXY(uint8_t x, uint8_t y) {
  switch (_g_type) {
    case 0:
      _g_x = x; _g_y = y;
      break;
    case 1:
      _g_x = y; _g_y = x;
      break;
    case 2:
      _g_x = x; _g_y = ((uint8_t)db["height"] - y - 1);
      break;
    case 3:
      _g_x = ((uint8_t)db["height"] - y - 1); _g_y = x;
      break;
    case 4:
      _g_x = ((uint8_t)db["width"] - x - 1); _g_y = ((uint8_t)db["height"] - y - 1);
      break;
    case 5:
      _g_x = ((uint8_t)db["height"] - y - 1); _g_y = ((uint8_t)db["width"] - x - 1);
      break;
    case 6:
      _g_x = ((uint8_t)db["width"] - x - 1); _g_y = y;
      break;
    case 7:
      _g_x = y;
      _g_y = ((uint8_t)db["width"] - x - 1);
      break;
    case 8:
      _g_x = x;
      _g_y = y;
      break;
  }
}

// получить номер пикселя в ленте по координатам
uint16_t getPixelNumber(uint8_t x, uint8_t y) {
  getMatrixXY(x, y);
  if ((_g_y % 2 == 0) || db["mattype"]) {               // если чётная строка
//    Serial.print(", NUM: ");Serial.println(_g_y * _g_width + _g_x);
    return (_g_y * _g_width + _g_x);
  } else {  
//    Serial.print(", NUM: ");Serial.println(_g_y * _g_width + _g_width - _g_x - 1);// если нечётная строка
    return (_g_y * _g_width + _g_width - _g_x - 1);
  }
}

// функция отрисовки точки по координатам X Y
void drawPixelXY(uint8_t x, uint8_t y, CRGB color) {
  if (x < 0 || x > (uint8_t)db["width"] - 1 || y < 0 || y > (uint8_t)db["height"]) return;
  int thisPixel = getPixelNumber(x, y);

    ledss[thisPixel] = color;

}

// функция получения цвета пикселя в матрице по его координатам
uint32_t getPixColorXY(uint8_t x, uint8_t y) {
  return getPixColorMatrix(getPixelNumber(x, y));
}

void fadePixel(byte i, byte j, byte step) {     // новый фейдер
  int pixelNum = getPixelNumber(i, j);
  if (getPixColorMatrix(pixelNum) == 0) return;

  if (ledss[pixelNum].r >= 30 ||
      ledss[pixelNum].g >= 30 ||
      ledss[pixelNum].b >= 30) {
    ledss[pixelNum].fadeToBlackBy(step);
  } else {
    ledss[pixelNum] = 0;
  }
}

// функция плавного угасания цвета для всех пикселей
void fader(byte step) {
  for (byte i = 0; i < (uint8_t)db["width"]; i++) {
    for (byte j = 0; j < (uint8_t)db["height"]; j++) {
      fadePixel(i, j, step);
    }
  }
}

// Trivial XY function for the SmartMatrix; use a different XY
// function for different matrix grids. See XYMatrix example for code.
/*
uint16_t XY(uint8_t x, uint8_t y)
{
  uint16_t i;
  uint8_t reverse;
  if ((uint8_t)db["width"] >= (uint8_t)db["height"]) {
    if (y & 0x01)
    {
      // Odd rows run backwards
      reverse = ((uint8_t)db["width"] - 1) - x;
      i = (y * (uint8_t)db["width"]) + reverse;
    }
    else
    {
      // Even rows run forwards
      i = (y * (uint8_t)db["width"]) + x;
    }
  } else {
    if (x & 0x01)
    {
      // Odd rows run backwards
      reverse = ((uint8_t)db["height"] - 1) - y;
      i = (x * (uint8_t)db["height"]) + reverse;
    }
    else
    {
      // Even rows run forwards
      i = (x * (uint8_t)db["height"]) + y;
    }
  }

  return i;
}
*/
///////////////////////////////////////////////////////////////


// *********** радуга заливка ***********
int  rainSt = 16;

void rainbowHorizontalRoutine() {
  if (loadingFlag) {
    clr();
    rainSt = random(1,25)+5;
  }

  (thisdir) ? hue -= rainSt : hue += rainSt;
  
  for (byte i = 0; i < (uint8_t)db["width"]; i++) {
    for (byte j = 0; j < (uint8_t)db["height"]; j++)
    //  drawPixelXY(i, j, thisColor);   //ledss[getPixelNumber(i, j)] = thisColor;
      ledss[getPixelNumber(i, j)] = ColorFromPalette(gCurrentPalette, (byte)(hue + i * float(255 / (uint8_t)db["width"])), 255, currentBlending);
  }
}

void rainbow_loft2() {
  if (loadingFlag) {
      clr();
  }
  if (thisdir) {
    hue += hstep;
    if (hue>=255) { 
        thisdir = false;
        hstep = random(4, 14);
    }
  }
  else {
    hue -= hstep;
    if (hue <=2) {
        thisdir = true;
        hstep = random(4, 14);
    }
  }
  for (byte i = 0; i < (int)db["num_leds_m"]/2; i++) {
    ledss[i]  = ColorFromPalette(gCurrentPalette, (byte)(hue + i * float(255 / ((int)db["num_leds_m"]/2) )), 255, currentBlending);
    int j = (int)db["num_leds_m"] - i - 1;
    ledss[j] = ColorFromPalette(gCurrentPalette, (byte)(hue + ((int)db["num_leds_m"] + i) * float(255 / ((int)db["num_leds_m"]/2) )), 255, currentBlending);
  }
}

// *********** радуга диагональная ***********
float twirlFactorI = 2.0F;  // Угол поворота
float twirlFactorSpeed = 0.4;
int   twirlStep = 0;
bool  twirlPos = false;

void rainbowDiagonalRoutine() {
  if (loadingFlag) {
    twirlPos = (random(1,2)==2) ? false : true;
    twirlFactorSpeed = random(2,4)/4;
    rainSt = random(1,25)+10;
    db["scale"] = (random(50,200)+1) * 5;
    clr();
  }
  (thisdir == true) ? hue -= rainSt : hue += rainSt;
  for (byte x = 0; x < (uint8_t)db["width"]; x++) {
    for (byte y = 0; y < (uint8_t)db["height"]; y++) {
      float twirlFactor = twirlFactorI * ( ((int)db["scale"]/5) / 100.0F );      // на сколько будет закручена матрица, [0..3]

      CHSV thisColor = CHSV((uint8_t/*byte*/)(hue + (float)((uint8_t)db["width"] / (uint8_t)db["height"] * x + y * twirlFactor) * (float)(255 / maxDim)), 255, 255); 
      drawPixelXY(x, y, thisColor); //leds[getPixelNumber(i, j)] = thisColor;
    }
  }
  twirlStep++;
  if (twirlStep>3) { // Крутим градус поворота радуги
    if (twirlPos==false) { 
      twirlFactorI += twirlFactorSpeed;
      if (twirlFactorI >= 360) twirlFactorI = 0.0;
    }
    else { 
      twirlFactorI -= twirlFactorSpeed;
      if (twirlFactorI <= 0) twirlFactorI = 360.0;
    }
    twirlStep = 0;
  }
}

// ***************************** БЛУДНЫЙ КУБИК *****************************
#define BALL_SIZE 3       // размер квадрата
#define RANDOM_COLOR 1
int coordA[6];
int coordB[6];
int8_t vectorA[6];
int8_t vectorB[6];
int ballcount = 1;    // Число шаров, не более 6
CRGB ballColor;
uint8_t fadelen = 34;

void crazyCubesRoutine() {
  if (loadingFlag) {
    if ((uint8_t)db["width"] > 8 && (uint8_t)db["height"] > 8)
        ballcount = random(2, 6);
    fadelen = random(3, 10) * 10;
    for (byte i = 0; i < ballcount; i++) {
      coordA[i] = (uint8_t)db["width"] / 2 * 10;
      coordB[i] = (uint8_t)db["height"] / 2 * 10;
      vectorA[i] = random(3, 18);
      vectorB[i] = random(3, 18);
      ballColor = CHSV(random(0, 9) * 28, 255, 255);
    }
    clr();
  }
  for (byte k = 0; k < ballcount; k++) {
    fadePixel(coordA[k] / 10, coordB[k] / 10, 219);
    fadePixel(coordA[k] / 10 + (BALL_SIZE-1), coordB[k] / 10, 219);
    fadePixel(coordA[k] / 10 + (BALL_SIZE-1), coordB[k] / 10 + (BALL_SIZE-1), 219);
    fadePixel(coordA[k] / 10, coordB[k] / 10 + (BALL_SIZE-1), 219);
  }
  
  for (byte i = 0; i < ballcount; i++) {
    coordA[i] += vectorA[i];
    if (coordA[i] < 0) {
      coordA[i] = 0;
      vectorA[i] = -vectorA[i];
      if (RANDOM_COLOR) ballColor = CHSV(random(0, 9) * 28, 255, 255);
      //vectorA[i] += random(0, 6) - 3;
    }
    coordB[i] += vectorB[i];
    if (coordB[i] < 0) {
      coordB[i] = 0;
      vectorB[i] = -vectorB[i];
      if (RANDOM_COLOR) ballColor = CHSV(random(0, 9) * 28, 255, 255);
      //vectorB[i] += random(0, 6) - 3;
    }
  }
  
  for (byte i = 0; i < ballcount; i++) {
    if (coordA[i] > ((uint8_t)db["width"] - BALL_SIZE) * 10) {
      coordA[i] = ((uint8_t)db["width"] - BALL_SIZE) * 10;
      vectorA[i] = -vectorA[i];
      if (RANDOM_COLOR) ballColor = CHSV(random(0, 9) * 28, 255, 255);
      //vectorA[i] += random(0, 6) - 3;
    }
    if (coordB[i] > ((uint8_t)db["height"] - BALL_SIZE) * 10) {
    coordB[i] = ((uint8_t)db["height"] - BALL_SIZE) * 10;
    vectorB[i] = -vectorB[i];
    if (RANDOM_COLOR) ballColor = CHSV(random(0, 9) * 28, 255, 255);
    //vectorB[i] += random(0, 6) - 3;
  }
  }

  fadeToBlackBy(ledss, (int)db["num_leds_m"], fadelen);              // Fade the strand, where 1 = slow, 255 = fast
  
  for (byte k = 0; k < ballcount; k++) {
    for (byte i = 0; i < BALL_SIZE; i++)
      for (byte j = 0; j < BALL_SIZE; j++)
        ledss[getPixelNumber(coordA[k] / 10 + i, coordB[k] / 10 + j)] = ballColor;
  }

}

// *********** радуга активных светодиодов (рисунка) ***********
void rainbowColorsRoutine() {
  if (loadingFlag) {
    rainSt = random(1,25)+10;
  }
  (thisdir == true) ? hue -= rainSt : hue += rainSt;
  
  for (byte i = 0; i < (uint8_t)db["width"]; i++) {
    CHSV thisColor = CHSV((byte)(hue + i * float(255 / (uint8_t)db["width"])), 255, 255);
    for (byte j = 0; j < (uint8_t)db["height"]; j++)
      if (getPixColorMatrix(getPixelNumber(i, j)) > 0) drawPixelXY(i, j, thisColor);
  }
}

// **************** МАТРИЦА *****************
void matrixRoutine() {
  if (loadingFlag) {
    clr();
  }
  for (byte x = 0; x < (uint8_t)db["width"]; x++) {
    // заполняем случайно верхнюю строку
    uint32_t thisColor = getPixColorXY(x, (uint8_t)db["height"] - 1);
    if (thisColor == 0)
      drawPixelXY(x, (uint8_t)db["height"] - 1, 0x00FF00 * (random(0, 10) == 0));
    else if (thisColor < 0x002000)
      drawPixelXY(x, (uint8_t)db["height"] - 1, 0);
    else
      drawPixelXY(x, (uint8_t)db["height"] - 1, thisColor - 0x002000);
  }
  // сдвигаем всё вниз
  for (byte x = 0; x < (uint8_t)db["width"]; x++) {
    for (byte y = 0; y < (uint8_t)db["height"] - 1; y++) {
      drawPixelXY(x, y, getPixColorXY(x, y + 1));
    }
  }
}

// ********************************* ШАРИКИ *********************************
#define BALLS_AMOUNT 8
#define BALL_TRACK 1      // (0 / 1) - вкл/выкл следы шариков
#define CLEAR_PATH 1      // очищать путь
#define DRAW_WALLS 0      // режим с рисованием препятствий для шаров (не работает на ESP и STM32)
#define TRACK_STEP 70     // длина хвоста шарика (чем больше цифра, тем хвост короче)
int coord[BALLS_AMOUNT][2];
int8_t vector[BALLS_AMOUNT][2];
CRGB ballColors[BALLS_AMOUNT];

void ballsRoutine() {
  if (loadingFlag) {
    for (byte j = 0; j < BALLS_AMOUNT; j++) {
      int sign;

      // забиваем случайными данными
      coord[j][0] = (uint8_t)db["width"] / 2 * 10;
      random(0, 2) ? sign = 1 : sign = -1;
      vector[j][0] = random(4, 15) * sign;
      coord[j][1] = (uint8_t)db["height"] / 2 * 10;
      random(0, 2) ? sign = 1 : sign = -1;
      vector[j][1] = random(4, 15) * sign;
      ballColors[j] = CHSV(random(0, 9) * 28, 255, 255);
    }
    clr();
  }


  if (!BALL_TRACK)    // если режим БЕЗ следов шариков
    FastLED.clear();  // очистить
  else {              // режим со следами
    fader(TRACK_STEP);
  }

  // движение шариков
  for (byte j = 0; j < BALLS_AMOUNT; j++) {

    // движение шариков
    for (byte i = 0; i < 2; i++) {
      coord[j][i] += vector[j][i];
      if (coord[j][i] < 0) {
        coord[j][i] = 0;
        vector[j][i] = -vector[j][i];
      }
    }

    if (coord[j][0] > ((uint8_t)db["width"] - 1) * 10) {
      coord[j][0] = ((uint8_t)db["width"] - 1) * 10;
      vector[j][0] = -vector[j][0];
    }
    if (coord[j][1] > ((uint8_t)db["height"] - 1) * 10) {
      coord[j][1] = ((uint8_t)db["height"] - 1) * 10;
      vector[j][1] = -vector[j][1];
    }
    ledss[getPixelNumber(coord[j][0] / 10, coord[j][1] / 10)] =  ballColors[j];
  }
}
