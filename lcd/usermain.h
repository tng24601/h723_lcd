#ifndef _USERMAIN_H_
#define _USERMAIN_H_
//#include "main.h"
#define ILI9341_IMPLEMENTATION
#include "ili9341.h"
// #include "testimg.h"
// #define GLCD_IMPLEMENTATION
// #include "glcd.h"

typedef struct {
    char *name;
    void (*func)(void);
} menu_itm_t;

typedef struct {
    int page_num;
    char *page_title;
    int menu_itm_cnt;
    menu_itm_t *pmenu_itms;
} menu_page_t;


void lcd_init(void);
void lcd_drawmenu();
uint32_t prbs32(void);
void btn0_up_hdlr(void);
void btn1_dn_hdlr(void);
void btn2_enter_hdlr(void);
void btn3_esc_hdlr(void);

#ifdef LCD_IMPLEMENTATION

void dummy_hldr(void) {
    printf("dummy_hldr\r\n");
}

#define DRAWMETER_IMPLEMENTATION
#include "drawmeter.h"

menu_itm_t pmenu_itms0[5] = { 
    { .name = "page10   ", .func = dummy_hldr },
    { .name = "page11   ", .func = dummy_hldr },
    { .name = "page12   ", .func = dummy_hldr },
    { .name = "page13   ", .func = dummy_hldr },
    { .name = "page14   ", .func = dummy_hldr },
};

menu_itm_t pmenu_itms1[5] = { 
    { .name = "Test Meter", .func = testmeter_hldr },
    { .name = "page01    ", .func = dummy_hldr },
    { .name = "page02    ", .func = dummy_hldr },
};

char page_title0[] = "Main Menu";
char page_title1[] = "Sub Menu";

menu_page_t page[2] = {
    { .page_num = 0, .page_title = page_title0, .menu_itm_cnt = 5, .pmenu_itms = pmenu_itms0},
    { .page_num = 1, .page_title = page_title1, .menu_itm_cnt = 3, .pmenu_itms = pmenu_itms1},
};

int page_num = -1;
int cur_num = 0;
int page_itmcnt = 0;

void btn0_up_hdlr(void) {
    if (page_num == -1) return;
    cur_num--;
    if (cur_num < 0) {
        cur_num = page_itmcnt - 1;
    }
    lcd_drawmenu();
}

void btn1_dn_hdlr(void) {
    if (page_num == -1) return;
    cur_num++;
    if (cur_num >= page_itmcnt) {
        cur_num = 0;
    }
    lcd_drawmenu();
}

void btn2_enter_hdlr(void) {
    if (page_num == -1) return;
    menu_itm_t *p = page[page_num].pmenu_itms;
    (p+cur_num)->func();    // call handler
}

void btn3_esc_hdlr(void) {
    if (page_num == -1) page_num = 0;
    else {
        page_num++;
        if (page_num >= 2) {
            page_num = -1;
            ILI9341_FillScreen(ILI9341_BLACK);   // clear screen
            return;
        }
    }
    cur_num = 0;
    page_itmcnt = page[page_num].menu_itm_cnt;
    ILI9341_FillScreen(ILI9341_BLACK);
    lcd_drawmenu();
}

// Polynomial: x^32 + x^31 + x^30 + x^10 + 1
uint32_t prbs32(void) {
    static uint32_t lfsr = 1234;
    uint32_t bit;
    
    bit = ((lfsr >> 0) ^ (lfsr >> 1) ^ (lfsr >> 2) ^ (lfsr >> 22)) & 1;
    lfsr = (lfsr >> 1) | (bit << 31);
    return lfsr;
}

void lcd_init(void) {
    ILI9341_Init();
}

void lcd_drawmenu() {
    int line;

    ILI9341_WriteString(0, 20, page[page_num].page_title, Font_11x18, ILI9341_BLACK, ILI9341_GREEN);

    for (line=0; line < page_itmcnt; line++) {
        ILI9341_WriteString(0, line*18+50, page[page_num].pmenu_itms[line].name, Font_11x18, ILI9341_BLACK, line == cur_num ? ILI9341_CYAN : ILI9341_YELLOW);
    }
}

#endif // LCD_IMPLMENTATION

#endif // __USERMAIN_H__
