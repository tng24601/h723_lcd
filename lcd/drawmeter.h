#ifndef __DRAWMETER_H__
#define __DRAWMETER_H__

#include <math.h>
#define PI    3.1415926

//--- draw meter
#define PIXEL_PER_DEGREE 2
#define WIN_WIDTH        240 
#define WIN_HEIGHT       240
#define WIN_CENTERX      (int)(WIN_WIDTH / 2)
#define WIN_CENTERY      (int)(WIN_HEIGHT / 2)
#define RADIUS           118  // meter radius
#define DELTA            2    // 5 pixel

// color in ili9341 is uint16_t
#define ILI9341_COLOR565(r, g, b) (((r & 0x1F) << 11) | ((g & 0x3F) << 5) | ((b & 0x1F)))

#define CLR_BLACK        ILI9341_COLOR565(0,0,0)
#define CLR_RED          ILI9341_COLOR565(0x1F,0,0)
#define CLR_GREEN        ILI9341_COLOR565(0,0x3F,0)
#define CLR_DARKGREEN    ILI9341_COLOR565(0,0x1F,0)
#define CLR_BLUE         ILI9341_COLOR565(0,0,0x1F)
#define CLR_SKYBLUE      ILI9341_COLOR565(0x08,0x1F,0x1F)
#define CLR_YELLOW       ILI9341_COLOR565(0x1F,0x3F,0)
#define CLR_MAGENTA      ILI9341_COLOR565(0x1F,0,0x1F)
#define CLR_CYAN         ILI9341_COLOR565(0,0x3F,0x1F)
#define CLR_WHITE        ILI9341_COLOR565(0x1F,0x3F,0x1F)
#define CLR_GREY25       ILI9341_COLOR565(0x08,0x0F,0x08)
#define CLR_GREY50       ILI9341_COLOR565(0x0F,0x1F,0x0F)
#define CLR_GREY75       ILI9341_COLOR565(0x1C,0x38,0x1C)
#define CLR_BROWN        ILI9341_COLOR565(0x0F,0x0F,0)

void testmeter_hldr(void);

#ifdef DRAWMETER_IMPLEMENTATION

uint16_t sky_or_ground(int x, int y) {
  //pitch angle guideline
	if ( (x < WIN_WIDTH / 8) && (x > -WIN_WIDTH / 8) && (y % 25 == 0) ) return CLR_YELLOW;

	if (y > DELTA) return CLR_SKYBLUE;
	else if (y < -DELTA) return CLR_BROWN;
	     else return CLR_WHITE;
}

uint16_t maskcircle(int x, int y, uint16_t color) {   // BUG: should we use float on xy?
	if ( (x*x + y*y) < (RADIUS * RADIUS) ) return color;
	else return CLR_GREY25;
}

void rotate(int x, int y, float s, float c, int *rx, int *ry) {    // BUG: should we use float on xy?
	*rx = (int)(x*c - y*s);
  *ry = (int)(x*s + y*c);
}

void render_meter(float angle, int pitch_y) {
  int rot_x, rot_y;
  uint16_t px_color;

  float s = sin(angle);
  float c = cos(angle);

#define OPTIMIZED 1
#if OPTIMIZED==1
  for (int y=-WIN_HEIGHT/2; y<= WIN_HEIGHT/2; y+=1) {
      ILI9341_SetAddressWindow(0, WIN_CENTERY-y, WIN_WIDTH, WIN_CENTERY-y);
      ILI9341_DC_HIGH();
      ILI9341_Select();
      for (int x=-WIN_WIDTH/2; x<= WIN_WIDTH/2; x+=1) {
          rotate(x, y, s, c, &rot_x, &rot_y);    // rotate back before check in circle
          px_color = sky_or_ground(rot_x, rot_y + pitch_y);
          px_color = maskcircle(x, y, px_color);

          osKernelLock();
          uint8_t data[] = {px_color >> 8, px_color & 0xFF};
          HAL_SPI_Transmit(&ILI9341_SPI_PORT, data, 2, HAL_MAX_DELAY);
          osKernelUnlock();

      }
  }
  ILI9341_Unselect();
#else
  for (int y=-WIN_HEIGHT/2; y<= WIN_HEIGHT/2; y+=1) {
    for (int x=-WIN_WIDTH/2; x<= WIN_WIDTH/2; x+=1) {
      rotate(x, y, s, c, &rot_x, &rot_y);    // rotate back before check in circle
      px_color = sky_or_ground(rot_x, rot_y + pitch_y);
      px_color = maskcircle(x, y, px_color);
      ILI9341_DrawPixel(x+WIN_CENTERX, WIN_CENTERY-y, px_color);
    }
  }
#endif
}

void testmeter_hldr(void) {
    float l_roll = 0;
    float l_pitch = 0;
    uint32_t cnt=0;

    printf("inside testmeter_hdlr\r\n");
    while(1) {
      if (osMutexAcquire(MTX_roll_pitchHandle, osWaitForever) == osOK) {
        l_roll  = g_roll;
        l_pitch = g_pitch;
        osMutexRelease(MTX_roll_pitchHandle);
      }
      render_meter(l_roll*PI/180, (int)l_pitch);

      cnt++;
      // if (cnt % 50 == 0) {
      //     if (osMutexAcquire(MTX_printfHandle, osWaitForever) == osOK) {
      //         printf("cnt %8d: pitch: %d, roll: %d\r\n", cnt, (int)l_pitch, (int)l_roll);
      //         osMutexRelease(MTX_printfHandle);
      //     }
      // }
      if (cnt >= 500) break; //100 sec or so only
      osDelay(20);
    }
    ILI9341_FillScreen(CLR_BLACK);
}

#endif // DRAWMETER_IMPLEMENTATION

#endif // __DRAWMETER_H__
