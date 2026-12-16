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


///////////////////////////////////////////////////////////////






// *********** радуга заливка ***********
void rainbow_m() {
  if (loadingFlag) {
    clr();
  }
  if (direct) {
    hue += hstep;
    if (hue>=250) { 
        hue = 255;
        direct = false;
        hstep = random(4, 14);
    }
  }
  else {
    hue -= hstep;
    if (hue <=4) {
        hue = 0;
        direct = true;
        hstep = random(4, 14);
    }
  }
  for (int i = 0; i < (int)db["num_leds"]; i++)
//    ledss[i] = CHSV((byte)(hue + i * float(255 / ((int)db["num_leds"]/2) )), 255, 255);
    ledss[i] = ColorFromPalette(gCurrentPalette, (byte)(hue + i * float(255 / ((int)db["num_leds"]/2) )), 255, currentBlending);
}
