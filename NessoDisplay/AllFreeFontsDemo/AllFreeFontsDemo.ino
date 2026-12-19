/*
  Example for TFT_eSPI library

  Created by Bodmer 31/12/16

  This example draws all fonts (as used by the Adafruit_GFX library) onto the
  screen. These fonts are called the GFX Free Fonts (GFXFF) in this library.

  The fonts are referenced by a short name, see the Free_Fonts.h file
  attached to this sketch.

  Other True Type fonts could be converted using the utility within the
  "fontconvert" folder inside the library. This converted has also been
  copied from the Adafruit_GFX library. 

  Since these fonts are a recent addition Adafruit do not have a tutorial
  available yet on how to use the fontconvert utility.   Linux users will
  no doubt figure it out!  In the meantime there are 48 font files to use
  in sizes from 9 point to 24 point, and in normal, bold, and italic or
  oblique styles.

  This example sketch uses both the print class and drawString() functions
  to plot text to the screen.

  Make sure LOAD_GFXFF is defined in the User_Setup.h file within the
  library folder.

  --------------------------- NOTE ----------------------------------------
  The free font encoding format does not lend itself easily to plotting
  the background without flicker. For values that changes on screen it is
  better to use Fonts 1- 8 which are encoded specifically for rapid
  drawing with background.
  -------------------------------------------------------------------------

  #########################################################################
  ###### DON'T FORGET TO UPDATE THE User_Setup.h FILE IN THE LIBRARY ######
  ######       TO SELECT YOUR DISPLAY TYPE AND ENABLE FONTS          ######
  #########################################################################
*/

#define TEXT "aA MWyz~12" // Text that will be printed on screen in any font

#include "Free_Fonts.h" // Include the header file attached to this sketch

#include <Arduino_Nesso_N1.h>

// Use hardware SPI
NessoDisplay tft;

unsigned long drawTime = 0;

// All 48 fonts from Free_Fonts.h, in order
const GFXfont *const fonts48[48] = { FF1, FF2, FF3, FF4, FF5, FF6, FF7, FF8, FF9, FF10, FF11, FF12, FF13, FF14, FF15, FF16, FF17, FF18, FF19, FF20, FF21, FF22, FF23, FF24, FF25, FF26, FF27, FF28, FF29, FF30, FF31, FF32, FF33, FF34, FF35, FF36, FF37, FF38, FF39, FF40, FF41, FF42, FF43, FF44, FF45, FF46, FF47, FF48 };
const char *const names48[48] = { sFF1, sFF2, sFF3, sFF4, sFF5, sFF6, sFF7, sFF8, sFF9, sFF10, sFF11, sFF12, sFF13, sFF14, sFF15, sFF16, sFF17, sFF18, sFF19, sFF20, sFF21, sFF22, sFF23, sFF24, sFF25, sFF26, sFF27, sFF28, sFF29, sFF30, sFF31, sFF32, sFF33, sFF34, sFF35, sFF36, sFF37, sFF38, sFF39, sFF40, sFF41, sFF42, sFF43, sFF44, sFF45, sFF46, sFF47, sFF48 };

void setup(void) {
  tft.begin();
  tft.setRotation(1);
}

void loop() {
  // One font per screen: the font's name small at the top, the sample text in that font in the middle.
  // (The TFT_eSPI original drew both lines on a 320x240 screen at fixed positions and only cleared
  // the screen now and then; on the 240x135 Nesso that left leftovers and clipped text.)
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  for (int i = 0; i < 48; i++) {
    tft.fillScreen(TFT_BLACK);

    tft.setTextDatum(top_center);
    tft.setFont(&fonts::Font2);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString(names48[i], tft.width() / 2, 4);

    tft.setTextDatum(middle_center);
    tft.setFont(fonts48[i]);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(TEXT, tft.width() / 2, tft.height() / 2 + 8);

    delay(1500);
  }
}

// There follows a crude way of flagging that this example sketch needs fonts which
// have not been enabled in the User_Setup.h file inside the TFT_HX8357 library.
//
// These lines produce errors during compile time if settings in User_Setup are not correct
//
// The error will be "does not name a type" but ignore this and read the text between ''
// it will indicate which font or feature needs to be enabled
//
// Either delete all the following lines if you do not want warnings, or change the lines
// to suit your sketch modifications.

#ifndef LOAD_GLCD
//ERROR_Please_enable_LOAD_GLCD_in_User_Setup
#endif

#ifndef LOAD_GFXFF
ERROR_Please_enable_LOAD_GFXFF_in_User_Setup!
#endif

