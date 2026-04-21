/* vim: set ai et ts=4 sw=4: */
#ifndef __ILI9341_H__
#define __ILI9341_H__

#include <stdbool.h>

#define FONTS_NEW_IMPLEMENTATION
#include "fonts_new.h"

#define ILI9341_MADCTL_MY  0x80
#define ILI9341_MADCTL_MX  0x40
#define ILI9341_MADCTL_MV  0x20
#define ILI9341_MADCTL_ML  0x10
#define ILI9341_MADCTL_RGB 0x00
#define ILI9341_MADCTL_BGR 0x08
#define ILI9341_MADCTL_MH  0x04

//TODO: redefine spi port if necessary
#define ILI9341_SPI_PORT hspi6
extern SPI_HandleTypeDef ILI9341_SPI_PORT;

#define ILI9341_Select()   HAL_GPIO_WritePin(GPIOG,GPIO_PIN_8,GPIO_PIN_RESET)
#define ILI9341_Unselect() HAL_GPIO_WritePin(GPIOG,GPIO_PIN_8,GPIO_PIN_SET)
// #define ILI9341_RST_LOW()  HAL_GPIO_WritePin(p_lcd_rstn_GPIO_Port, p_lcd_rstn_Pin, GPIO_PIN_RESET)
// #define ILI9341_RST_HIGH() HAL_GPIO_WritePin(p_lcd_rstn_GPIO_Port, p_lcd_rstn_Pin, GPIO_PIN_SET)
#define ILI9341_DC_LOW()   HAL_GPIO_WritePin(GPIOG,GPIO_PIN_15,GPIO_PIN_RESET)
#define ILI9341_DC_HIGH()  HAL_GPIO_WritePin(GPIOG,GPIO_PIN_15,GPIO_PIN_SET)
#define ILI9341_LED_ON()   HAL_GPIO_WritePin(GPIOG,GPIO_PIN_12,GPIO_PIN_SET)
#define ILI9341_LED_OFF()  HAL_GPIO_WritePin(GPIOG,GPIO_PIN_12,GPIO_PIN_RESET)

// default orientation
#define ILI9341_WIDTH  240
#define ILI9341_HEIGHT 320
#define ILI9341_ROTATION (ILI9341_MADCTL_MX | ILI9341_MADCTL_BGR)

// rotate right
/*
#define ILI9341_WIDTH  320
#define ILI9341_HEIGHT 240
#define ILI9341_ROTATION (ILI9341_MADCTL_MX | ILI9341_MADCTL_MY | ILI9341_MADCTL_MV | ILI9341_MADCTL_BGR)
*/

// rotate left
/*
#define ILI9341_WIDTH  320
#define ILI9341_HEIGHT 240
#define ILI9341_ROTATION (ILI9341_MADCTL_MV | ILI9341_MADCTL_BGR)
*/

// upside down
/*
#define ILI9341_WIDTH  240
#define ILI9341_HEIGHT 320
#define ILI9341_ROTATION (ILI9341_MADCTL_MY | ILI9341_MADCTL_BGR)
*/

/****************************/

// Color definitions
#define	ILI9341_BLACK   0x0000
#define	ILI9341_BLUE    0x001F
#define	ILI9341_RED     0xF800
#define	ILI9341_GREEN   0x07E0
#define ILI9341_CYAN    0x07FF
#define ILI9341_MAGENTA 0xF81F
#define ILI9341_YELLOW  0xFFE0
#define ILI9341_WHITE   0xFFFF
#define ILI9341_COLOR565(r, g, b) (((r & 0x1F) << 11) | ((g & 0x3F) << 5) | ((b & 0x1F)))

// call before initializing any SPI devices
void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ILI9341_WriteString(uint16_t x, uint16_t y, const char* str, FontDef font, uint16_t color, uint16_t bgcolor);
void ILI9341_FillRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ILI9341_FillScreen(uint16_t color);
void ILI9341_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* data);
void ILI9341_InvertColors(bool invert);
// extern void uart_printf(char *fmt, ...);
static void ILI9341_Reset();
static void ILI9341_WriteCommand(uint8_t cmd);
static void ILI9341_WriteData(uint8_t* buff, size_t buff_size);
static void ILI9341_WriteData8(uint8_t data8);
static void ILI9341_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
static void ILI9341_Init();
static void ILI9341_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color, uint16_t bgcolor);

#ifdef ILI9341_IMPLEMENTATION

static void ILI9341_Reset() {
    // osDelay(5);
    // ILI9341_RST_LOW();
    // ILI9341_RST_HIGH();    BUG: This could be an issues. LCD reset pin is not connected to GPIO
    // osDelay(5);
}

static void ILI9341_WriteCommand(uint8_t cmd) {
    osKernelLock();
    ILI9341_DC_LOW();
    ILI9341_Select();
    HAL_SPI_Transmit(&ILI9341_SPI_PORT, &cmd, 1, HAL_MAX_DELAY);
    ILI9341_Unselect();
    osKernelUnlock();
}

static void ILI9341_WriteData(uint8_t* buff, size_t buff_size) {
    ILI9341_DC_HIGH();
    ILI9341_Select();
    osKernelLock();
    //split data in small chunks because HAL can't send more then 64K at once
    while(buff_size > 0) {
        uint16_t chunk_size = buff_size > 32768 ? 32768 : buff_size;
        HAL_SPI_Transmit(&ILI9341_SPI_PORT, buff, chunk_size, HAL_MAX_DELAY);
        buff += chunk_size;
        buff_size -= chunk_size;
    }
    ILI9341_Unselect();
    osKernelUnlock();
}

static void ILI9341_WriteData8(uint8_t data8) {
    osKernelLock();
    ILI9341_DC_HIGH();
    ILI9341_Select();
    HAL_SPI_Transmit(&ILI9341_SPI_PORT, &data8, 1, HAL_MAX_DELAY);
    ILI9341_Unselect();
    osKernelUnlock();
}

#if 0
static void ILI9341_WriteData16(uint16_t data16) {
    uint8_t data[2] = { (data16>>8) & 0xFF, data16 & 0xFF };

    ILI9341_DC_HIGH();
    ILI9341_Select();
    HAL_SPI_Transmit(&ILI9341_SPI_PORT, data, sizeof(data), HAL_MAX_DELAY);
    ILI9341_Unselect();
}
#endif

static void ILI9341_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    // column address set
    ILI9341_WriteCommand(0x2A); // CASET
    {
        uint8_t data[] = { (x0 >> 8) & 0xFF, x0 & 0xFF, (x1 >> 8) & 0xFF, x1 & 0xFF };
        ILI9341_WriteData(data, sizeof(data));
    }

    // row address set
    ILI9341_WriteCommand(0x2B); // RASET
    {
        uint8_t data[] = { (y0 >> 8) & 0xFF, y0 & 0xFF, (y1 >> 8) & 0xFF, y1 & 0xFF };
        ILI9341_WriteData(data, sizeof(data));
    }

    // write to RAM
    ILI9341_WriteCommand(0x2C); // RAMWR
}

void ILI9341_Init() {
    ILI9341_LED_ON();
    // ILI9341_Unselect();
    ILI9341_Select();
    ILI9341_Reset();

    //use TFTv2 library testedin Lolin32 project
    //uart_printf("Enter ILI9341_Init\r\n");

	ILI9341_WriteCommand(0xCB);  

	ILI9341_WriteData8(0x39); 
	ILI9341_WriteData8(0x2C); 
	ILI9341_WriteData8(0x00); 
	ILI9341_WriteData8(0x34); 
	ILI9341_WriteData8(0x02); 


	ILI9341_WriteCommand(0xCF);  
	ILI9341_WriteData8(0x00); 
	ILI9341_WriteData8(0XC1); 
	ILI9341_WriteData8(0X30); 

	ILI9341_WriteCommand(0xE8);  
	ILI9341_WriteData8(0x85); 
	ILI9341_WriteData8(0x00); 
	ILI9341_WriteData8(0x78); 

	ILI9341_WriteCommand(0xEA);  
	ILI9341_WriteData8(0x00); 
	ILI9341_WriteData8(0x00); 

	ILI9341_WriteCommand(0xED);  
	ILI9341_WriteData8(0x64); 
	ILI9341_WriteData8(0x03); 
	ILI9341_WriteData8(0X12); 
	ILI9341_WriteData8(0X81); 

	ILI9341_WriteCommand(0xF7);  
	ILI9341_WriteData8(0x20); 

	ILI9341_WriteCommand(0xC0);    	//Power control 
	ILI9341_WriteData8(0x23);   	//VRH[5:0] 

	ILI9341_WriteCommand(0xC1);    	//Power control 
	ILI9341_WriteData8(0x10);   	//SAP[2:0];BT[3:0] 

	ILI9341_WriteCommand(0xC5);    	//VCM control 
	ILI9341_WriteData8(0x3e);   	//Contrast
	ILI9341_WriteData8(0x28); 

	ILI9341_WriteCommand(0xC7);    	//VCM control2 
	ILI9341_WriteData8(0x86);  	 //--

	ILI9341_WriteCommand(0x36);    	// Memory Access Control 
	ILI9341_WriteData8(0x48);  	//C8	   //48 68绔栧睆//28 E8 妯睆

	ILI9341_WriteCommand(0x3A);    
	ILI9341_WriteData8(0x55); 

	ILI9341_WriteCommand(0xB1);    
	ILI9341_WriteData8(0x00);  
	ILI9341_WriteData8(0x18); 

	ILI9341_WriteCommand(0xB6);    	// Display Function Control 
	ILI9341_WriteData8(0x08); 
	ILI9341_WriteData8(0x82);
	ILI9341_WriteData8(0x27);  
 
	ILI9341_WriteCommand(0xF2);    	// 3Gamma Function Disable 
	ILI9341_WriteData8(0x00); 

	ILI9341_WriteCommand(0x26);    	//Gamma curve selected 
	ILI9341_WriteData8(0x01); 

	ILI9341_WriteCommand(0xE0);    	//Set Gamma 
	ILI9341_WriteData8(0x0F); 
	ILI9341_WriteData8(0x31); 
	ILI9341_WriteData8(0x2B); 
	ILI9341_WriteData8(0x0C); 
	ILI9341_WriteData8(0x0E); 
	ILI9341_WriteData8(0x08); 
	ILI9341_WriteData8(0x4E); 
	ILI9341_WriteData8(0xF1); 
	ILI9341_WriteData8(0x37); 
	ILI9341_WriteData8(0x07); 
	ILI9341_WriteData8(0x10); 
	ILI9341_WriteData8(0x03); 
	ILI9341_WriteData8(0x0E); 
	ILI9341_WriteData8(0x09); 
	ILI9341_WriteData8(0x00); 

	ILI9341_WriteCommand(0XE1);    	//Set Gamma 
	ILI9341_WriteData8(0x00); 
	ILI9341_WriteData8(0x0E); 
	ILI9341_WriteData8(0x14); 
	ILI9341_WriteData8(0x03); 
	ILI9341_WriteData8(0x11); 
	ILI9341_WriteData8(0x07); 
	ILI9341_WriteData8(0x31); 
	ILI9341_WriteData8(0xC1); 
	ILI9341_WriteData8(0x48); 
	ILI9341_WriteData8(0x08); 
	ILI9341_WriteData8(0x0F); 
	ILI9341_WriteData8(0x0C); 
	ILI9341_WriteData8(0x31); 
	ILI9341_WriteData8(0x36); 
	ILI9341_WriteData8(0x0F); 

	ILI9341_WriteCommand(0x11);    	//Exit Sleep 
	osDelay(120); 

	ILI9341_WriteCommand(0x29);    //Display on 
	ILI9341_WriteCommand(0x2c);   
	//fillScreen();
    ILI9341_FillScreen(ILI9341_BLACK);

    ILI9341_Unselect();
    //uart_printf("Exit init\r\n");
}

void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    if((x >= ILI9341_WIDTH) || (y >= ILI9341_HEIGHT))
        return;

    ILI9341_Select();

    ILI9341_SetAddressWindow(x, y, x+1, y+1);
    uint8_t data[] = { color >> 8, color & 0xFF };
    ILI9341_WriteData(data, sizeof(data));

    ILI9341_Unselect();
}

static void ILI9341_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color, uint16_t bgcolor) {
    uint32_t i, b, j;

    ILI9341_SetAddressWindow(x, y, x+font.width-1, y+font.height-1);

    for(i = 0; i < font.height; i++) {
        b = font.data[(ch - 32) * font.height + i];
        for(j = 0; j < font.width; j++) {
            if((b << j) & 0x8000)  {
                uint8_t data[] = { color >> 8, color & 0xFF };
                ILI9341_WriteData(data, sizeof(data));
            } else {
                uint8_t data[] = { bgcolor >> 8, bgcolor & 0xFF };
                ILI9341_WriteData(data, sizeof(data));
            }
        }
    }
}

void ILI9341_WriteString(uint16_t x, uint16_t y, const char* str, FontDef font, uint16_t color, uint16_t bgcolor) {
    ILI9341_Select();

    while(*str) {
        if(x + font.width >= ILI9341_WIDTH) {
            x = 0;
            y += font.height;
            if(y + font.height >= ILI9341_HEIGHT) {
                break;
            }

            if(*str == ' ') {
                // skip spaces in the beginning of the new line
                str++;
                continue;
            }
        }

        ILI9341_WriteChar(x, y, *str, font, color, bgcolor);
        x += font.width;
        str++;
    }

    ILI9341_Unselect();
}

void ILI9341_FillRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    // clipping
    if((x >= ILI9341_WIDTH) || (y >= ILI9341_HEIGHT)) return;
    if((x + w - 1) >= ILI9341_WIDTH) w = ILI9341_WIDTH - x;
    if((y + h - 1) >= ILI9341_HEIGHT) h = ILI9341_HEIGHT - y;

    ILI9341_Select();
    ILI9341_SetAddressWindow(x, y, x+w-1, y+h-1);

    uint8_t data[] = { color >> 8, color & 0xFF };
    ILI9341_DC_HIGH();
    ILI9341_Select();
    osKernelLock();
    for(y = h; y > 0; y--) {
        for(x = w; x > 0; x--) {
            HAL_SPI_Transmit(&ILI9341_SPI_PORT, data, sizeof(data), HAL_MAX_DELAY);
        }
    }
    osKernelUnlock();

    ILI9341_Unselect();
}

void ILI9341_FillScreen(uint16_t color) {
    ILI9341_FillRectangle(0, 0, ILI9341_WIDTH, ILI9341_HEIGHT, color);
}

void ILI9341_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* data) {
    if((x >= ILI9341_WIDTH) || (y >= ILI9341_HEIGHT)) return;
    if((x + w - 1) >= ILI9341_WIDTH) return;
    if((y + h - 1) >= ILI9341_HEIGHT) return;

    ILI9341_Select();
    ILI9341_SetAddressWindow(x, y, x+w-1, y+h-1);
    ILI9341_WriteData((uint8_t*)data, sizeof(uint16_t)*w*h);
    ILI9341_Unselect();
}

void ILI9341_InvertColors(bool invert) {
    ILI9341_Select();
    ILI9341_WriteCommand(invert ? 0x21 /* INVON */ : 0x20 /* INVOFF */);
    ILI9341_Unselect();
}

#endif // ILI9341_IMPLEMENTATION

#endif // __ILI9341_H__
