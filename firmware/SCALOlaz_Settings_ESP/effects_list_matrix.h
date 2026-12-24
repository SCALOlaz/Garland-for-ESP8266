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

// ********************* ЗВЕЗДОПАД ******************
#define TAIL_STEP 100     // длина хвоста кометы
#define SATURATION 150    // насыщенность кометы (от 0 до 255)
#define STAR_DENSE 60     // количество (шанс появления) комет

void starfallRoutine() {
  if (loadingFlag) {
    clr();
  }

  // заполняем головами комет левую и верхнюю линию
  for (byte i = (uint8_t)db["height"] / 2; i < (uint8_t)db["height"]; i++) {
    if (getPixColorXY(0, i) == 0
        && (random(0, STAR_DENSE) == 0)
        && getPixColorXY(0, i + 1) == 0
        && getPixColorXY(0, i - 1) == 0)
      ledss[getPixelNumber(0, i)] = CHSV(random(0, 200), SATURATION, 255);
  }
  
  for (byte i = 0; i < (uint8_t)db["width"] / 2; i++) {
    if (getPixColorXY(i, (uint8_t)db["height"] - 1) == 0
        && (random(0, STAR_DENSE) == 0)
        && getPixColorXY(i + 1, (uint8_t)db["height"] - 1) == 0
        && getPixColorXY(i - 1, (uint8_t)db["height"] - 1) == 0)
      ledss[getPixelNumber(i, (uint8_t)db["height"] - 1)] = CHSV(random(0, 200), SATURATION, 255);
  }

  // сдвигаем по диагонали
  for (byte y = 0; y < (uint8_t)db["height"] - 1; y++) {
    for (byte x = (uint8_t)db["width"] - 1; x > 0; x--) {
        drawPixelXY(x, y, getPixColorXY(x - 1, y + 1));
    }
  }

  // уменьшаем яркость левой и верхней линии, формируем "хвосты"
  for (byte i = (uint8_t)db["height"] / 2; i < (uint8_t)db["height"]; i++) {
    fadePixel(0, i, TAIL_STEP);
  }
  for (byte i = 0; i < (uint8_t)db["width"] / 2; i++) {
    fadePixel(i, (uint8_t)db["height"] - 1, TAIL_STEP);
  }
}

// рандомные гаснущие вспышки
#define DENSE 7           // плотность конфетти
#define BRIGHT_STEP 40    // шаг уменьшения яркости

void sparklesRoutine() {
  if (loadingFlag) {
    clr();
  }
  fader(BRIGHT_STEP);
  
  for (byte i = 0; i < DENSE; i++) {
    byte x = random(1, (uint8_t)db["width"]-1);
    byte y = random(1, (uint8_t)db["height"]-1);
    byte Col = random(0, 255);
    if (getPixColorXY(x, y) == 0) {
      ledss[getPixelNumber(x, y)] = CHSV(Col, 255, 255);

      ledss[getPixelNumber(x-1, y)] = CHSV(Col, 255, 105);
      ledss[getPixelNumber(x+1, y)] = CHSV(Col, 255, 115);
      ledss[getPixelNumber(x, y-1)] = CHSV(Col, 255, 120);
      ledss[getPixelNumber(x, y+1)] = CHSV(Col, 255, 108);

      ledss[getPixelNumber(x-1, y-1)] = CHSV(Col, 255, 89);
      ledss[getPixelNumber(x+1, y-1)] = CHSV(Col, 255, 86);
      ledss[getPixelNumber(x+1, y+1)] = CHSV(Col, 255, 89);
      ledss[getPixelNumber(x-1, y+1)] = CHSV(Col, 255, 85);
    }
  }
}

//======================= Орбиты планет
float MBspeed = 1;
uint8_t ddst = 2;

void metaBallsRoutine() {
    if (loadingFlag) {
      MBspeed = random(1,15)/100;
      ddst = random(1,5);
      db["scale"] = MBspeed;
    clr();
    }

  MBspeed = (int)db["scale"]/1000 + 1;
  // get some 2 random moving points
  uint8_t x2 = inoise8(millis() * MBspeed, 25355, 685 ) / (uint8_t)db["width"];
  uint8_t y2 = inoise8(millis() * MBspeed, 355, 11685 ) / (uint8_t)db["height"];

  uint8_t x3 = inoise8(millis() * MBspeed, 55355, 6685 ) / (uint8_t)db["width"];
  uint8_t y3 = inoise8(millis() * MBspeed, 25355, 22685 ) / (uint8_t)db["height"];

  // and one Lissajou function
  uint8_t x1 = beatsin8(23 * MBspeed, 0, (uint8_t)db["width"]);
  uint8_t y1 = beatsin8(28 * MBspeed, 0, (uint8_t)db["height"]);

  for (uint8_t y = 0; y < (uint8_t)db["height"]; y++) {
    for (uint8_t x = 0; x < (uint8_t)db["width"]; x++) {

      // calculate distances of the 3 points from actual pixel
      // and add them together with weightening
      uint8_t  dx =  abs(x - x1);
      uint8_t  dy =  abs(y - y1);
      uint8_t dist = ddst * sqrt((dx * dx) + (dy * dy));

      dx =  abs(x - x2);
      dy =  abs(y - y2);
      dist += sqrt((dx * dx) + (dy * dy));

      dx =  abs(x - x3);
      dy =  abs(y - y3);
      dist += sqrt((dx * dx) + (dy * dy));

      // inverse result
      byte color = 1000 / dist;

      // map color between thresholds
      if (color > 0 and color < 60) {
        drawPixelXY(x, y, CHSV(color * 9, 255, 255));
      } else {
        drawPixelXY(x, y, CHSV(0, 255, 255));
      }
    }
  }
  // show the 3 points, too
//  drawPixelXY(x1, y1, CRGB(254, 254, 254));
//  drawPixelXY(x2, y2, CRGB(254, 254, 254));
//  drawPixelXY(x3, y3, CRGB(254, 254, 254));
}

const uint8_t BorderWidth = 2U;
// ------------- ПЕЙНТБОЛ ------------- 

int effects_speed = 110; //int обосновано.

void lightBallsRoutine() {
  if (loadingFlag) {
    clr();
  }
  uint8_t blurAmount = dim8_raw(beatsin8(3,64,100));
//  blur2d(ledss, (uint8_t)db["width"], (uint8_t)db["height"], blurAmount); // blur2d - валит компиляцию!!!

  // Use two out-of-sync sine waves  
  uint8_t  i = beatsin8(  91, BorderWidth, maxDim-BorderWidth);
  uint8_t  j = beatsin8( 109, BorderWidth, maxDim-BorderWidth);
  uint8_t  k = beatsin8(  73, BorderWidth, maxDim-BorderWidth);
  uint8_t  m = beatsin8( 123, BorderWidth, maxDim-BorderWidth);

  // The color of each point shifts over time, each at a different speed.
  uint32_t ms = millis();
  int16_t idx, wh = (uint8_t)db["width"] * (uint8_t)db["height"];

  byte cnt = map(effects_speed, 0, 255, 1, 5);
  
  if (cnt <= 1) { idx = getPixelNumber(i, j); if (idx < wh) ledss[idx] += CHSV( ms / 29, 200U, 255U); }
  if (cnt <= 2) { idx = getPixelNumber(j, k); if (idx < wh) ledss[idx] += CHSV( ms / 41, 200U, 255U); }
  if (cnt <= 3) { idx = getPixelNumber(k, m); if (idx < wh) ledss[idx] += CHSV( ms / 73, 200U, 255U); }
  if (cnt <= 4) { idx = getPixelNumber(m, i); if (idx < wh) ledss[idx] += CHSV( ms / 97, 200U, 255U); }
  
}



// ------------- ВОДОВОРОТ -------------

void swirlRoutine() {
  if (loadingFlag) {
    clr();
  }

  // Apply some blurring to whatever's already on the matrix
  // Note that we never actually clear the matrix, we just constantly
  // blur it repeatedly.  Since the blurring is 'lossy', there's
  // an automatic trend toward black -- by design.
  uint8_t blurAmount = beatsin8(2,10,255);
//  blur2d( ledss, (uint8_t)db["width"], (uint8_t)db["height"], blurAmount);  // blur2d - валит компиляцию!!!

  // Use two out-of-sync sine waves
  uint8_t  i = beatsin8( 27, BorderWidth, (uint8_t)db["height"] - BorderWidth);
  uint8_t  j = beatsin8( 41, BorderWidth, (uint8_t)db["width"] - BorderWidth);
  
  // Also calculate some reflections
  uint8_t ni = ((uint8_t)db["width"]-1)-i;
  uint8_t nj = ((uint8_t)db["height"]-1)-j;

  int16_t idx, wh = (uint8_t)db["width"] * (uint8_t)db["height"];
  
  // The color of each point shifts over time, each at a different speed.
  uint32_t ms = millis();  
  idx = getPixelNumber( i, j); if (idx < wh) ledss[idx] += CHSV( ms / 11, 200, 255);
  idx = getPixelNumber( j, i); if (idx < wh) ledss[idx] += CHSV( ms / 13, 200, 255);
  idx = getPixelNumber(ni,nj); if (idx < wh) ledss[idx] += CHSV( ms / 17, 200, 255);
  idx = getPixelNumber(nj,ni); if (idx < wh) ledss[idx] += CHSV( ms / 29, 200, 255);
  idx = getPixelNumber( i,nj); if (idx < wh) ledss[idx] += CHSV( ms / 37, 200, 255);
  idx = getPixelNumber(ni, j); if (idx < wh) ledss[idx] += CHSV( ms / 41, 200, 255);    
}

uint8_t col = 150;
int xadj;
void pspRecreation() {
//PSP background recreation
//@St3p40(aka Stepko)
//01.01.23
  if (loadingFlag) {
    col = random(10, 255);
    clr();
  }
  xadj = (256 / (uint8_t)db["height"]) << 7;
  uint32_t t = millis() << 5;
  for (uint8_t x = 0; x < (uint8_t)db["width"]; x++) {
    uint16_t h1 = map(inoise16(x * xadj + t), 0, 65535, 0, (uint8_t)db["height"] << 8);
    uint16_t h2 = map(inoise16(0, 35550, x * xadj + t), 0, 65535, 0, (uint8_t)db["height"] << 8);
    uint8_t bh1 = uint8_t(h1 >> 8);
    uint8_t bh2 = uint8_t(h2 >> 8);
    for (uint8_t y = 0; y < (uint8_t)db["height"]; y++) {
      ledss[getPixelNumber(x, y)] = CHSV(col, map(y + x, 0, (uint8_t)db["height"] + (uint8_t)db["width"] - 1, 255, 32), map(x - ((uint8_t)db["height"] - 1 - y), 0, (uint8_t)db["width"] - 1, 196, 255));
      if(y < bh1) 
        ledss[getPixelNumber(x, y)] += CHSV(0, 0, map(y << 8, 0, h1, 0, 223));
      if(y < bh2) 
        ledss[getPixelNumber(x, y)] += CHSV(0, 0, map(y << 8, 0, h2, 0, 223));
    }
    ledss[getPixelNumber(x, bh1)] += CHSV(0, 0, (h1 % 256));
//      ledss[getPixelNumber(x, bh1)] = CHSV(bgclr, 255, bgbri);
//      ledss[getPixelNumber(x, bh1)] += ColorFromPalette(gCurrentPalette, (h1 % 256), 256, currentBlending);
    ledss[getPixelNumber(x, bh2)] += CHSV(0, 0, (h2 % 256));
  }
}



//Worley Noise
//@st3p40 (aka Stepko)
//15.05.26
struct {
  int16_t x;
  int16_t y;
  int16_t vx;
  int16_t vy;
} cell [64];

void worleyNoise(uint8_t ntype = 0) {
  uint32_t cell_AM = max((uint8_t)db["width"], (uint8_t)db["height"]);
  if (loadingFlag) {
    for(uint16_t i = 0; i < cell_AM; i++)
    {
      cell[i].x = random(0, (uint8_t)db["width"] << 8);
      cell[i].y = random(0, (uint8_t)db["height"] << 8);
      cell[i].vx = random(-30, 30);
      cell[i].vy = random(-30, 30);
    }
    clr();
  }
  
  if (ntype!=0) fadeToBlackBy(ledss, (int)db["num_leds_m"], 20);              // Fade the strand, where 1 = slow, 255 = fast
  
  for(uint16_t i = 0; i < cell_AM; i++)
  {
    cell[i].x += cell[i].vx;
    cell[i].y += cell[i].vy;

    if (cell[i].x < 0) { cell[i].x = 0; cell[i].vx = -cell[i].vx; }
    if (cell[i].x > ((uint8_t)db["width"]-1) << 8) { cell[i].x = ((uint8_t)db["width"]-1) << 8; cell[i].vx = -cell[i].vx; }
    if (cell[i].y < 0) { cell[i].y = 0; cell[i].vy = -cell[i].vy; }
    if (cell[i].y > ((uint8_t)db["height"]-1) << 8) { cell[i].y = ((uint8_t)db["height"]-1) << 8; cell[i].vy = -cell[i].vy; }
  }
  
  uint32_t ssc1, ssc2 = 0xFFFFFFFF;
  if (ntype==1) ssc1 = (int)db["scale"]*40;
  
  for (uint16_t x = 0; x < (uint8_t)db["width"]; x++)
  {
    int32_t x8 = (int32_t)x << 8;
    for (uint16_t y = 0; y < (uint8_t)db["height"]; y++)
    {
      int32_t y8 = (int32_t)y << 8;
      uint32_t m_dist1 = ssc1, m_dist2 = ssc2, m_i1 = 0; //random(0,2);
      for (uint16_t i = 0; i < cell_AM; i++) {
        int32_t dx = (int32_t)cell[i].x - x8;
        int32_t dy = (int32_t)cell[i].y - y8;
        uint32_t d2 = (dx * dx) + (dy * dy);

        if (d2 < m_dist1) {
          m_dist2 = m_dist1;
          m_dist1 = d2;
          m_i1 = i;
        } else if (d2 < m_dist2) {
          m_dist2 = d2;
        }
      }
      uint8_t val = constrain((int32_t)((sqrt(m_dist2) - sqrt(m_dist1))) >> 2, 0, 255);
      ledss[getPixelNumber(x,y)] = CHSV(m_i1 << 4, 255, val);
    }
  }
//  for(uint16_t i = 0; i < cell_AM; i++)
//  {
//    leds[getPixelNumber(cell[i].x >> 8,cell[i].y >> 8)] = CHSV(0, 255, 255); //testing
//  }
}
void worleyNoiseJust() {
  worleyNoise(0);
}
void worleyNoiseLava() {
  worleyNoise(1);
}

/*

double log2(double num){
  double number = log(num)/log(2);
    return (number);
}

void xorCircles() {
  if (loadingFlag) {
    col = random(10, 250);
    clr();
  }
  uint16_t scale_x = uint16_t(log2(((int)db["scale"]/50)/(uint8_t)db["width"]));
  uint16_t scale_y = uint16_t(log2(((int)db["scale"]/50)/(uint8_t)db["height"]));

  uint16_t x1sh = beatsin16(5, 0, (uint8_t)db["width"]<<8);
  uint16_t y1sh = beatsin16(6, 0, (uint8_t)db["height"]<<8);
  uint16_t x2sh = beatsin16(7, 0, (uint8_t)db["width"]<<8);
  uint16_t y2sh = beatsin16(4, 0, (uint8_t)db["height"]<<8);
  for (uint8_t y = 0; y < (uint8_t)db["height"]; y++) {
    for (uint8_t x = 0; x < (uint8_t)db["width"]; x++) {
      int8_t cx = ((x<<6)-x1sh) >> 8;
      int8_t cy = ((y<<6)-y1sh) >> 8;
      uint16_t a = sqrt16((( cx * cx) + ( cy * cy)));
      cx = ((x<<6)-x2sh) >> 4;
      cy = ((y<<6)-y2sh) >> 4;
      uint8_t v = sqrt16((( cx * cx) + ( cy * cy)));
    //  ledss[getPixelNumber(x, y)] = uint8_t(sin8(a<<3)^sin8(v<<3));
      ledss[getPixelNumber(x, y)] = CHSV( col, map(y + x, 0, (uint8_t)db["height"] + (uint8_t)db["width"] - 1, 255, 32), uint8_t(sin8(a<<3)^sin8(v<<3)) );
    //  leds[getPixelNumber(x, y)] = uint8_t(constrain(map(sin8(a<<3),64,192,0,255),0,255)^ (constrain(map(sin8(v<<3),64,192,0,255),0,255))); // better look
    }
  }
} //trying to make smooth version

*/
