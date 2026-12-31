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
//byte buff[(32+2)*(32+2)];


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

// замена blur2d() для зигзаг-матрицы — размывает по ЛОГИЧЕСКИМ соседям,
// а не по буферу (обычный blur2d на зигзаге размывает шов между строками).
// width/height — логические размеры матрицы, amount — сила размытия 0..255.
// НЕ зови на одиночные точки (искры) — съест их так же, как blur2d.
void blur2d_zig(CRGB* leds, uint8_t width, uint8_t height, uint8_t amount) {
  // один проход 3x3, нормализованный — не накапливает яркость
  for (uint8_t i = 0; i < width; i++) {
    for (uint8_t j = 0; j < height; j++) {
      uint16_t r = 0, g = 0, b = 0;
      uint8_t n = 0;
      for (int8_t di = -1; di <= 1; di++) {
        for (int8_t dj = -1; dj <= 1; dj++) {
          int16_t ni = i + di;
          int16_t nj = j + dj;
          if (ni < 0 || ni >= width || nj < 0 || nj >= height) continue;
          // берём пиксель из ЛОГИЧЕСКОЙ позиции — зигзаг учтён getPixelNumber,
          // а не рукописной раскладкой: чёт/нечет строки не ломаем вручную
          CRGB c = leds[getPixelNumber((width - 1) - ni, (height - 1) - nj)];
          r += c.r; g += c.g; b += c.b;
          n++;
        }
      }
      if (n == 0) continue; // не бывает, но линкер не ругается на div-by-zero
      // amount: 0 — без размытия (оставить как было), 255 — полное усреднение
      // lerp8by8: blend(old, avg, amount) — плавно, без скачка яркости
      CRGB avg(r / n, g / n, b / n);
      CRGB &dst = leds[getPixelNumber((width - 1) - i, (height - 1) - j)];
      dst = blend(dst, avg, amount);
    }
  }
}

/*
uint16_t buffXY (byte x, byte y){
  return (y*((uint8_t)db["width"]+2)+x);
}

void fadeup(){
  uint16_t sum;
  for (byte x = 1; x < (uint8_t)db["width"]+1; x++) {
    for (byte y = 0; y < (uint8_t)db["height"]+1; y++) {
  
       sum =  buff [buffXY(x,y)]; 
       sum += buff [buffXY(x-1,y+1)];
       sum += buff [buffXY(x,y+1)];
       sum += buff [buffXY(x+1,y+1)];
       sum /=4;
       buff [buffXY(x,y)]=sum;
    }
  }
}
void randomline (){
  for (int i = 0; i < (uint8_t)db["width"]+2; i++) {
    buff[buffXY(i,(uint8_t)db["height"]+1)] = !random8(2)? random8(65,200):0;
  }
}
*/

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

void GammaCorrectionExp( uint8_t tp = 1 ){   //gamma correction function 
  byte r,g,b;
  int nl = (int)db["num_leds"];
  if (tp==1) nl = (int)db["num_leds_m"];
  for (uint16_t i=0; i<nl; i++){
    r=ledss[i].r;
    g=ledss[i].g;
    b=ledss[i].b;
    ledss[i].r = pgm_read_byte(exp_gamma + r);
    ledss[i].g = pgm_read_byte(exp_gamma + g);
    ledss[i].b = pgm_read_byte(exp_gamma + b);
  }
}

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
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 16);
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
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 16);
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
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 36);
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
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 16);
}

// ********************* ЗВЕЗДОПАД ******************
#define TAIL_STEP 100     // длина хвоста кометы
#define SATURATION 150    // насыщенность кометы (от 0 до 255)
#define STAR_DENSE 90     // количество (шанс появления) комет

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
   blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 36);
   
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
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 36);
}

//======================= Орбиты планет
float MBspeed = 1;
uint8_t ddst = 2;
uint8_t col2;
void metaBallsRoutine() {
    if (loadingFlag) {
      MBspeed = random(1,15)/100;
      ddst = random(1,4);
      col2 = random(200,255);
      db["scale"] = MBspeed;
    clr();
    }

  MBspeed = (int)db["scale"]/1500 + 1;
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
        ledss[getPixelNumber(x, y)] = ColorFromPalette(gCurrentPalette, color * 9, col2, currentBlending);
      } else {
        ledss[getPixelNumber(x, y)] = ColorFromPalette(gCurrentPalette, 0, col2, currentBlending);
      }
    }
  }
  blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 26);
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
  blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], blurAmount); // blur2d - валит компиляцию!!!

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
  blur2d_zig( ledss, (uint8_t)db["width"], (uint8_t)db["height"], blurAmount);  // blur2d - валит компиляцию!!!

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
//      ledss[getPixelNumber(x, bh1)] += ColorFromPalette(gCurrentPalette, (h1 % 255), 255, currentBlending);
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
} cell [32];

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
  
  for (uint16_t x = 0; x < (uint8_t)db["width"]; x++){
    int32_t x8 = (int32_t)x << 8;
    for (uint16_t y = 0; y < (uint8_t)db["height"]; y++){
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
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 16);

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


//// ----------------------------- Color Frizzles ------------------------------
//(c)stepko
//04.02.21
void colorFrizzles() {
   if (loadingFlag) {
    col2 = random(2,5);
    clr();    
   }
  fadeToBlackBy(ledss, (int)db["num_leds_m"], 46);
  
  for(byte i=col2; i > 0; i--)   {
    ledss[getPixelNumber(beatsin8(12+i,0,(uint8_t)db["width"]-1),beatsin8(15-i,0,(uint8_t)db["height"]-1))]+=CHSV(beatsin8(12,0,255),255,255);
    if((uint8_t)db["height"] >16 || (uint8_t)db["width"] >16){
      ledss[getPixelNumber(beatsin8(12+i,0,(uint8_t)db["width"]-1)+1,beatsin8(15-i,0,(uint8_t)db["height"]-1))]+=CHSV(beatsin8(12,0,255),255,255);
//      ledss[getPixelNumber(beatsin8(12+i,0,(uint8_t)db["width"]-1)-1,beatsin8(15-i,0,(uint8_t)db["height"]-1))]+=CHSV(beatsin8(12,0,255),255,255);
      ledss[getPixelNumber(beatsin8(12+i,0,(uint8_t)db["width"]-1),beatsin8(15-i,0,(uint8_t)db["height"]-1)+1)]+=CHSV(beatsin8(12,0,255),255,255);
//      ledss[getPixelNumber(beatsin8(12+i,0,(uint8_t)db["width"]-1),beatsin8(15-i,0,(uint8_t)db["height"]-1)-1)]+=CHSV(beatsin8(12,0,255),255,255);
    //  ledss[getPixelNumber(x, bh1)] += ColorFromPalette(gCurrentPalette, (h1 % 256), 2556, currentBlending);
   }
  }
   blur2d_zig(ledss,(uint8_t)db["width"],(uint8_t)db["height"],16);
//  delay(16);
} //loop


/////////////////////////////////////////////////////////////////
//horisontal move heart bump 
//for 14x14 Soulmate matrix ( and any other now )
//Yaroslaw Turbin 29.12.2020
//https://vk.com/ldirko
//https://www.reddit.com/user/ldirko/

//upd 12-03-2020 fix for any resolution and added move texture 

CRGB chsvLut[256];

int8_t bump[]  = {
 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  
 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x11, 0x2b, 0x29, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x2d, 0x34, 0x34, 0x2c, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x00, 0x0d, 0x2c, 0x38, 0x3c, 0x3c, 0x37, 0x2a, 0x0b, 0x00, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x0b, 0x28, 0x38, 0x3e, 0x41, 0x42, 0x3f, 0x37, 0x28, 0x09, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x09, 0x26, 0x36, 0x3e, 0x43, 0x46, 0x46, 0x42, 0x3f, 0x35, 0x25, 0x08, 0x00, 0x00,  
 0x00, 0x00, 0x18, 0x2e, 0x38, 0x41, 0x47, 0x46, 0x46, 0x45, 0x40, 0x38, 0x2c, 0x16, 0x00, 0x00, 
 0x00, 0x03, 0x1c, 0x2d, 0x39, 0x3f, 0x43, 0x47, 0x47, 0x44, 0x3f, 0x37, 0x2d, 0x1a, 0x02, 0x00, 
 0x00, 0x00, 0x17, 0x26, 0x32, 0x39, 0x3e, 0x41, 0x42, 0x3e, 0x39, 0x31, 0x26, 0x15, 0x00, 0x00, 
 0x00, 0x00, 0x0b, 0x1e, 0x26, 0x2c, 0x30, 0x2f, 0x30, 0x30, 0x2c, 0x26, 0x1b, 0x0b, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x0b, 0x12, 0x18, 0x13, 0x09, 0x0a, 0x15, 0x18, 0x12, 0x08, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 
};

void generateCHSVlut(){
  for (int j= 0; j<256; j++) 
//  chsvLut[j] = CHSV(130,255,j);  // for one color 
    chsvLut[j] = HeatColor(j/1.7);
//  chsvLut[j] = ColorFromPalette(gCurrentPalette, (j/1.7), 255, currentBlending);  // На разных палитрах выглядит говённо.
}

void Bumpmap(int8_t lightx, int8_t lighty){ 
  int col;

// byte text_y_offs = beatsin8(5,1,32);  // for X and Y texture move
// byte text_x_offs = beatsin8(6,1,32);  // for X and Y texture move
//byte text_y_offs = 16;                 // for horisontal texture move      for 16x16 matrix byte text_y_offs = 13; 
  byte text_x_offs = beatsin8(4,1,22);        // for horisontal texture move
  byte text_y_offs = beatsin8(5,1,32);        // for vertical texture move
// byte text_x_offs = 0;                      // for vertical texture move

// byte text_y_offs = 0;  //for stay 
// byte text_x_offs = 0;  //for stay 

  int8_t vly=lighty; 

  for (byte y = 0; y < (uint8_t)db["height"]; y++) { 
    ++vly;
    text_y_offs=(text_y_offs+1)%15; if (text_y_offs == 0) {text_y_offs++;} 
    int8_t vlx=lightx;
    int y_offs=text_y_offs*16; 
    int x_offs = text_x_offs;
  
    for (byte x = 0; x < (uint8_t)db["width"]; x++) {
      ++vlx;
      x_offs = (x_offs+1)&15;     //%16 changed to &15, be carieful if texture size not 16x16! 
      int8_t nx=bump[x_offs+y_offs+1]-bump[x_offs+y_offs-1];
      int8_t ny=bump[x_offs+y_offs+16]-bump[x_offs+y_offs-16];  
      byte difx=abs8(vlx*7-nx);
      byte dify=abs8(vly*7-ny);
      uint16_t temp = difx*difx+dify*dify;
      // col = (255-(temp/32));   // its very fast
      col = temp? 255-sqrt16(temp)*3 : 255;      //3 is contrast value, try up if your matrix very blur 
      if (col<0) col=0; 
      ledss[getPixelNumber(x,y)] = chsvLut[col]; //thx satubarosu ))
    }
  }
}

#define BumpmapSpeed 10
void heartBump() {
   if (loadingFlag) {
    generateCHSVlut();
    clr();    
   }
  int8_t lightX = 1- beatsin8(BumpmapSpeed,1,(uint8_t)db["width"]+1,64);
  int8_t lightY = 1- beatsin8(BumpmapSpeed-5,1,(uint8_t)db["height"]+1, 12);
  Bumpmap(lightX, lightY);
} 

///////////////////////////////////////////////

//Sin plasma  
//16x16 rgb led matrix demo
//Yaroslaw Turbin, 09.11.2020 
//https://vk.com/ldirko
//https://www.reddit.com/user/ldirko/

void sinPlazma() {
   if (loadingFlag) {

    clr();    
   }
  float t=millis()/250.0;
 
  for (int i = 0; i < (uint8_t)db["width"]; i++) { 
    for (int j = 0; j < (uint8_t)db["height"]; j++) {
      byte ind = sin8(i*8+sin8(i*2+6*t))/2+sin8(j*8+sin8(j*2+t*7)/2);
    //  byte ind = sin8(i*16*sin(PI*j/32+t)+j*8*cos(2*PI*i/32+t*2))>>1;
    //  byte ind = sin8(i*j)/2-sin8(i*8+t)/2+sin8(i*i+j*j+t)/2;
    //  byte ind = sin8((i<<4)+t)/2+sin8((j<<4)+t)/2;
    
//       ledss[getPixelNumber(i,j)] = CHSV (ind,255,255);
       ledss[getPixelNumber(i,j)] = ColorFromPalette(gCurrentPalette, ind, 255, currentBlending);  // На разных палитрах выглядит говённо.
    }
  }
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 16);
}

/////////////////////////////////////////////////////

//Perlin noise fire procedure 
//16x16 rgb led matrix demo
//Yaroslaw Turbin, 22.06.2020 
//https://vk.com/ldirko
//https://www.reddit.com/user/ldirko/
//https://www.reddit.com/r/FastLED/comments/hgu16i/my_fire_effect_implementation_based_on_perlin/

//idea in make perlin noise with time offset X and Z coord 
//this automatic scroll fire pattern    
//and distort fire noise.
//then substract Y based coodrd value to shift 
//fire color (not brightness) in palette. 
//this fadeout color from bottom matrix to up.
//this need some palette tweak for good looking fire color
#define SPARK_COUNT 24
struct Spark {
  float x, y;
  float vx, vy;
  uint8_t phase;
  bool alive;
};

Spark sparks[SPARK_COUNT];

int scalexy = 60; // scale of fire
int speed = 20; //speed of effect 

void fireRoutine() {
   if (loadingFlag) {
    scalexy = random(40,70);
    speed = random(10,40);
    db["scale"] = scalexy*10;
    for (uint8_t k = 0; k < SPARK_COUNT; k++) sparks[k].alive = false;
    clr();    
   }
  CRGBPalette16 myPal = firepal;
  scalexy = (int)db["scale"]/10 + 10;
  
uint16_t a = millis();
  for (int i = 0; i < (uint8_t)db["width"]; i++) {
    for (int j = 0; j < (uint8_t)db["height"]; j++) {
      ledss[getPixelNumber(((uint8_t)db["width"] - 1) - i, ((uint8_t)db["height"] - 1) - j)] = ColorFromPalette(myPal, qsub8(inoise8(i * scalexy, j * scalexy + a, a / speed), abs8(j - ((uint8_t)db["height"] - 1)) * 255 / ((uint8_t)db["height"] - 1)), 255 /*currentBlending*/ );
    }
  }
  
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 36);
    
  if (random(0, 3) == 0) {
    for (uint8_t k = 0; k < SPARK_COUNT; k++) {
      if (!sparks[k].alive) {
        sparks[k].x  = random(0, (uint8_t)db["width"]);
    //    sparks[k].y  = (uint8_t)db["height"]/2;
        sparks[k].y = (uint8_t)db["height"]/2 + random(-2, 3);
        sparks[k].vx = random(-15, 15) / 50.0;
        sparks[k].vy = random(-40, -20) / 50.0;
        sparks[k].phase = 255;
        sparks[k].alive = true;
        break;
      }
    }
  }

  for (uint8_t k = 0; k < SPARK_COUNT; k++) {
    if (!sparks[k].alive) continue;
    if (random(0, 12) == 0) sparks[k].vx += random(-8, 8) / 50.0;
    if (random(0, 40) == 0) sparks[k].vy = +random(10, 25) / 50.0;
    sparks[k].x += sparks[k].vx;
    sparks[k].y += sparks[k].vy;
    sparks[k].phase -= 4;
    if (sparks[k].phase < 10 || sparks[k].y < -2 ||
        sparks[k].x < 0 || sparks[k].x >= (uint8_t)db["width"]) {
      sparks[k].alive = false;
      continue;
    }
    uint8_t idx = (uint8_t)sparks[k].x;
    uint8_t jdx = (uint8_t)sparks[k].y;
    if (idx >= (uint8_t)db["width"] || jdx >= (uint8_t)db["height"]) continue;
    uint8_t bri = sparks[k].phase;
    CRGB c = ColorFromPalette(myPal, bri, bri);
    CRGB &dst = ledss[getPixelNumber(((uint8_t)db["width"] - 1) - idx,
                                     ((uint8_t)db["height"] - 1) - jdx)];
    if (c.r > dst.r) dst.r = c.r;
    if (c.g > dst.g) dst.g = c.g;
    if (c.b > dst.b) dst.b = c.b;
  }
}

/////////////////////////////////////

void distorsionWaves() {
  if (loadingFlag) {
    
    clr();    
  }
  byte speed = 5;

  uint8_t w = 2;
  uint8_t scale = (int)db["scale"]/200;

  uint16_t a=millis()/32;
  uint16_t a2=a/2;
  uint16_t a3=a/3;

  uint16_t cx =  beatsin8 (10-speed,0,(uint8_t)db["width"])*scale;
  uint16_t cy =  beatsin8 (12-speed,0,(uint8_t)db["height"])*scale;
  uint16_t cx1 = beatsin8 (13-speed,0,(uint8_t)db["width"])*scale;
  uint16_t cy1 = beatsin8 (15-speed,0,(uint8_t)db["height"])*scale;
  uint16_t cx2 = beatsin8 (17-speed,0,(uint8_t)db["width"])*scale;
  uint16_t cy2 = beatsin8 (14-speed,0,(uint8_t)db["height"])*scale;
  
  uint16_t xoffs=0;

  for (int x = 0; x < (uint8_t)db["width"]; x++) {

     xoffs += scale;
     uint16_t yoffs = 0;

    for (int y = 0; y < (uint8_t)db["height"]; y++) {

       yoffs += scale;

      // byte rdistort = cos_wave [((x+y)*8+a2)&255]>>1; 
      // byte gdistort = cos_wave [((x+y)*8+a3+32)&255]>>1;
      // byte bdistort = cos_wave [((x+y)*8+a+64)&255]>>1;

      byte rdistort = cos_wave [(cos_wave[((x<<3)+a )&255]+cos_wave[((y<<3)-a2)&255]+a3   )&255]>>1; 
      byte gdistort = cos_wave [(cos_wave[((x<<3)-a2)&255]+cos_wave[((y<<3)+a3)&255]+a+32 )&255]>>1; 
      byte bdistort = cos_wave [(cos_wave[((x<<3)+a3)&255]+cos_wave[((y<<3)-a) &255]+a2+64)&255]>>1; 

      byte valueR = rdistort+ w*  (a- ( ((xoffs - cx) *  (xoffs - cx) +  (yoffs - cy) *   (yoffs - cy))>>7  ));
      byte valueG = gdistort+ w*  (a2-( ((xoffs - cx1) * (xoffs - cx1) + (yoffs - cy1) *  (yoffs - cy1))>>7 ));
      byte valueB = bdistort+ w*  (a3-( ((xoffs - cx2) * (xoffs - cx2) + (yoffs - cy2) *  (yoffs - cy2))>>7 ));

      valueR = cos_wave [(valueR)];
      valueG = cos_wave [(valueG)];
      valueB = cos_wave [(valueB)];

      uint16_t index = getPixelNumber(x, y);
      ledss[index].setRGB (valueR,valueG,valueB); 
    }
  }
  GammaCorrectionExp(1);
}

//////////////////////////////////////////////////////////

void wavingCells() {
  if (loadingFlag) {
    
    clr();    
  }
  float t = millis()/50.;
  for(byte x =0; x <(uint8_t)db["width"]; x++){
    for(byte y =0; y <(uint8_t)db["height"]; y++){
      ledss[getPixelNumber(x,y)] = ColorFromPalette(gCurrentPalette /*HeatColors_p*/,((sin8((x*10)+sin8(y*5+t*5.))+cos8(y*10))+1)+t, 255, currentBlending);
    }
  }
}

///////////////////////////////////

//// ----------------------------- Plasm Ball ------------------------------
//(c)stepko
//24.03.21
byte scalel = 30;
void plazmaBall() {
  if (loadingFlag) {
     scalel = random(3,50);
     db["scale"] = scalel*25;
    clr();    
  }
  fadeToBlackBy(ledss, (int)db["num_leds_m"], 38);
  
  double t = millis()/16;
  scalel = (int)db["scale"]/25;
  
  for (byte i = 0; i < (uint8_t)db["width"]; i++) {
    byte thisVal = inoise8(i * scalel /*30*/, t, t);
    byte thisMax = map(thisVal, 0, 255, 0, (uint8_t)db["width"]);
    for (byte j = 0; j < (uint8_t)db["height"]; j++) {
      byte thisVal_ = inoise8(t, j * scalel /*30*/, t);
      byte thisMax_ = map(thisVal_, 0, 255, 0, (uint8_t)db["height"]);
      byte x = (i+thisMax_ -((uint8_t)db["width"] * 2 - (uint8_t)db["width"]) / 2);
      byte y = (j+thisMax -((uint8_t)db["width"] * 2 - (uint8_t)db["width"]) / 2)-2;
      byte cx = (i+thisMax_);
      byte cy = (j+thisMax);
      ledss[getPixelNumber(i, j)] += ((x-y > -2) && (x-y < 2)) || (((uint8_t)db["width"] - 1 - x-y) > -2 && ((uint8_t)db["width"] - 1 - x-y < 2)) || ((uint8_t)db["width"] - cx == 0) || ((uint8_t)db["width"] - 1 - cx == 0) || (((uint8_t)db["height"] - cy == 0) || ((uint8_t)db["height"] - 1 - cy == 0)) ? CHSV(beat8(5), thisVal_, thisVal) : CHSV(0, 0, 0);
    }
  }
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 16);
//  delay(16);
}

/////////////////////////////////////////

int ap, xp, yp;
void patTrick() {
  if (loadingFlag) {
    
    clr();    
  }
  ap = millis() / 5;
  for (xp = 0; xp < (uint8_t)db["width"]; xp++) {
    for (yp = 0; yp < (uint8_t)db["height"]; yp++) {
      if (!(((xp + sin8(ap / 2) / 16) % (uint8_t)db["width"] * 6 ^ (yp + cos8(ap / 3) / 16) % (uint8_t)db["height"] * 6) % 5))
        ledss[getPixelNumber(xp, yp)].setHue(sin8(xp * 4 + cos8(yp * 2 + ap / 4) + ap / 3));
      else ledss[getPixelNumber(xp, yp)] = 0; 
    } 
  }
    blur2d_zig(ledss, (uint8_t)db["width"], (uint8_t)db["height"], 16);
}

///////////////////////////////////////

uint8_t regime = 1;
uint8_t CodeR(byte x, byte y, double t) {
   switch (regime) {
     case 0:
       return sin8((x - 8) * cos8((y + 20) * 4) / 4 + t);
       break;
     case 1:
       return inoise8(x * 20, y * 20, t);
       break;
     default:
      return 0;
      break;
   }
}
uint8_t CodeG(byte x, byte y, double t) {
   switch (regime) {
     case 0:
       return (sin8(x * 16 + t / 3) + cos8(y * 8 + t / 2)) / 2;
       break;
     case 1:
       return inoise8(x * 20, y * 20 + t);
       break;
     default:
      return 0;
      break;
   }
}
uint8_t CodeB(byte x, byte y, double t) {
   switch (regime) {
     case 0:
       return sin8(cos8(x * 8 + t / 3) + sin8(y * 8 + t / 4) + t);
       break;
     case 1:
       return inoise8(x * 20 + t, y * 20);
       break;
     default:
      return 0;
      break;
   }
}

void stepkoLand() {
  if (loadingFlag) {
    regime = random(0,1);
    clr();    
  }
   double t = millis() / 5;
   for (byte x = 0; x < (uint8_t)db["width"]; x++) {
     for (byte y = 0; y < (uint8_t)db["height"]; y++) {
       ledss[getPixelNumber(x, y)].r = CodeR(x, y, t);
       ledss[getPixelNumber(x, y)].g = CodeG(x, y, t);
       ledss[getPixelNumber(x, y)].b = CodeB(x, y, t);
     }
   }
}

///////////////////////////////////////////////
/* GigaChat "Тяга"
 *  
 */
void tyaga() {
  if (loadingFlag) {

    clr();    
  }
  uint32_t t = millis();
  for (uint16_t y = 0; y < (uint8_t)db["width"]; y++)
    for (uint16_t x = 0; x < (uint8_t)db["height"]; x++) {

      // куда сместить — из шума (не синус!):
      uint8_t ang = inoise8(x * 9, y * 9, t / 13);      // 0..255 — угол
      int16_t dx = (sin8(ang) - 128) / 9;               // амплитуда ~14 пикселей
      int16_t dy = (cos8(ang) - 128) / 9;

      // что показать — второй шум, в смещённой точке
      uint8_t n = inoise8((x * 10 + dx), (y * 10 + dy), t / 19);

      // цвет — из палитры по смещённому шуму, яркость — по его же второй шкале
      uint8_t bri = inoise8(x * 10 + dx * 2, y * 10 + dy * 2, t / 23);
      ledss[getPixelNumber(x, y)] = ColorFromPalette(gCurrentPalette, n, bri, currentBlending);
    }
}

/* GigaChat "Pulse"
 *  
 */
void pulseKromky() {
  if (loadingFlag) {

    clr();    
  }
  unsigned long t = millis();
  for (int y = 0; y < (uint8_t)db["height"]; y++)
    for (int x = 0; x < (uint8_t)db["width"]; x++) {

      // СИНУС №1 в рисунке: граница свет/тень, бежит по X, период ~x*5, время t/9
      unsigned char edge = sin8(x * 5 + t / 9);          // 0..255, волна вдоль строки

      // ШУМ: выедает дыры в границе — там, где nB высок, кромка гаснет (не светит)
      unsigned char nB = inoise8(x * 13,  y * 7 + t / 19,  t / 31);
      unsigned char bri = qsub8(edge, nB * 3 / 4);       // кромка минус шум: дыры по краю волны

      // СИНУС №2 в ЦВЕТЕ: медленный, по Y, не привязан к краю — свой период, своё время
      //  это НЕ цвет=координата (как в плазме), а цвет=sin(y + t/26) — движется, не сетка
      unsigned char nH = sin8(y * 6 + t / 26);
      unsigned char idx = nH + inoise8(x * 4, y * 3, t / 47) / 4;   // +малая доля шума — не повтор

      ledss[getPixelNumber(x, y)] = ColorFromPalette(gCurrentPalette, idx, bri, currentBlending);
    }
}


//////////////////////////////////////
/*
void toLeds (){
  CRGBPalette256 myPal = firepal;

  uint16_t buffIndex = 1;//(COLS+3);
  for (int y = 0; y < (uint8_t)db["height"]; y++) {
   for (int x = 0; x < (uint8_t)db["width"]; x++) {
      int index = getPixelNumber(x, ((uint8_t)db["height"]-1)-y);
      ledss[index] = ColorFromPalette (myPal, buff [buffIndex],255);
      buffIndex++;
    }
  buffIndex+=2; 
  } 
}

void fireOldscool() {
  if (loadingFlag) {
    
    clr();    
  }
 randomline();
 fadeup();
 toLeds();
// delay(40);
}
*/
//////////////////////////////////////////////////////////////



/*

double xlog2(double num){
    double number = log(num)/log(2);
  return (number);
}
void xorCircles() {
  if (loadingFlag) {
    col = random(10, 250);
    clr();
  }
  uint16_t scale_x = uint16_t(xlog2(((int)db["scale"]/50)/(uint8_t)db["width"]));
  uint16_t scale_y = uint16_t(xlog2(((int)db["scale"]/50)/(uint8_t)db["height"]));

  uint16_t x1sh = beatsin8(5, 0, (uint8_t)db["width"]<<8);
  uint16_t y1sh = beatsin8(6, 0, (uint8_t)db["height"]<<8);
  uint16_t x2sh = beatsin8(7, 0, (uint8_t)db["width"]<<8);
  uint16_t y2sh = beatsin8(4, 0, (uint8_t)db["height"]<<8);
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


/*
void waveWave() {
  FastLED.clear();
  double t = millis()/2;
    for(byte i=0; i < LED_COLS; i++) {
      byte thisVal = inoise8(i * 45 ,t , t);
      byte thisMax = map(thisVal, 0, 255, 0, LED_ROWS);
      for(byte j = 0; j < thisMax; j++) {
        leds[XY(i, j)] += ColorFromPalette(RainbowColors_p, map(j, 0, thisMax, 250, 0), 255, LINEARBLEND);
        leds[XY((LED_COLS-1)-i, (LED_ROWS-1)-j)] += ColorFromPalette(RainbowColors_p, map(j, 0, thisMax, 250, 0), 255, LINEARBLEND);
}}blur2d(leds, LED_COLS, LED_ROWS, 64);delay(16);}

 */



/*
//oldschool twister demo effect   
//rgb led matrix demo
//Yaroslaw Turbin 03-05-2021
//https://twitter.com/ldir_ko
//https://vk.com/ldirko
//https://www.reddit.com/user/ldirko/
void mydrawLine(byte x, byte x1, byte y, CHSV color, bool dot, bool grad, byte numline, byte side, byte sinOff, uint16_t a) { // my ugly hori line draw function )))
  
  byte steps = abs8(x1 - x)+1 ;
  
  for (uint16_t i = 1; i <= steps; i++) {
    byte dx = lerp8by8(x1, x, i * 255 / steps);
    uint16_t index = getPixelNumber(dx, y);
    ledss[index] = color; 
    if (grad) ledss[index] %= (sin8(numline*8+side*64+a+sinOff)+i*255/steps)/2; //for draw gradient line  
  }
    if (dot) { //add white point at the ends of line 
    ledss[getPixelNumber(x, y)] = CRGB::Black;
    ledss[getPixelNumber(x1, y)] = CRGB::Black;
  }
}

uint16_t az;

void twister() {
   if (loadingFlag) {
      clr();    
   }
//    clr();
    az = millis() / 12;
 
    fadeToBlackBy(ledss, (int)db["num_leds_m"], 46);
    
    for (uint16_t i = 0; i < (uint8_t)db["width"]; i++) {
      byte sinOff = sin8(i*8/PI+cos8(az/2+i)/4+az/3);
  
      byte x1 = sin8(sinOff+az)*((uint8_t)db["height"])/255;
      byte x2 = sin8(sinOff+az+64)*((uint8_t)db["height"])/255;
      byte x3 = sin8(sinOff+az+128)*((uint8_t)db["height"])/255;
      byte x4 = sin8(sinOff+az+192)*((uint8_t)db["height"])/255;
      x1= x1>=(uint8_t)db["height"]? ((uint8_t)db["height"]-1):x1;
      x2= x2>=(uint8_t)db["height"]? ((uint8_t)db["height"]-1):x2;
      x3= x3>=(uint8_t)db["height"]? ((uint8_t)db["height"]-1):x3;
      x4= x4>=(uint8_t)db["height"]? ((uint8_t)db["height"]-1):x4;
  
      byte hueColor = sin8(az/20);
      if (x1<x2) mydrawLine(x1, x2, i, CHSV (hueColor,255,255), 1, 1,i,0,sinOff,az);
      if (x2<x3) mydrawLine(x2, x3, i, CHSV (hueColor+64,255,255), 1, 1,i,1,sinOff,az);
      if (x3<x4) mydrawLine(x3, x4, i, CHSV (hueColor+128,255,255), 1, 1,i,2,sinOff,az);
      if (x4<x1) mydrawLine(x4, x1, i, CHSV (hueColor+192,255,255), 1,1,i,3,sinOff,az);
    } 
    GammaCorrectionExp(1); //uncomment this when load on matrix
  }
*/


/*
//rgb-hiphotic  
// rgb led matrix demo
//Yaroslaw Turbin 
//https://twitter.com/ldir_ko
//https://vk.com/ldirko
//https://www.reddit.com/user/ldirko/
void rgbHiphotic() {
  if (loadingFlag) {
    clr();    
  }
  int a = millis()/8;
  for (int x = 0; x < (uint8_t)db["width"]; x++) {
    for (int y = 0; y < (uint8_t)db["height"]; y++) {
//      int index = XY(x, y);
     ledss[getPixelNumber(x, y)].b=exp_gamma [sin8((x-8)*cos8((y+20)*4)/4+a)];
     ledss[getPixelNumber(x, y)].g=exp_gamma [(sin8(x*16+a/3)+cos8(y*8+a/2))/2];
     ledss[getPixelNumber(x, y)].r=exp_gamma [sin8(cos8(x*8+a/3)+sin8(y*8+a/4)+a)];
   }
}
}
*/
