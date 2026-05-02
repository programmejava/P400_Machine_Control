#include "sys.h"
#include "usart.h"
#include "delay.h"
#include "led.h"
#include "lcd.h"
#include "key.h"
#include "return_and_stop.h"

//ALIENTEK Mini STM32开发板范例代码11
//TFTLCD显示实验   
//技术支持：www.openedv.com
//广州市星翼电子科技有限公司 

enum LOG_TYPE
{
    LOG_NORMAL,
    LOG_WARNING,
    LOG_ERROR
} ;

void LCD_WriteLine(enum LOG_TYPE log_type, const char *str)
{
    static uint8_t current_line = 0;
    
    if(current_line >= 40)
    {
        current_line = 0;
    }
    
    LCD_Fill(0, 20 * current_line, 480, 20, WHITE);
    
    switch(log_type)
    {
        case LOG_NORMAL:
        {
            POINT_COLOR = BLACK;
            LCD_ShowString(0,
                20 * current_line,
                480, 20,
                16, (u8*)str);
            break;
        }
        case LOG_WARNING:
        {
            POINT_COLOR = YELLOW;
            LCD_ShowString(0,
                20 * current_line,
                480, 20,
                16, (u8*)str);
            break;
        }
        case LOG_ERROR:
        {
            POINT_COLOR = RED;
            LCD_ShowString(0,
                20 * current_line,
                480, 20,
                16, (u8*)str);
            break;
        }
    }
    
    current_line++;
}


int Key0_Test(void)
{
    while(1)
    {
        if(KEY0 == 0)
        {
            delay_ms(1000); /* 设置较长的防抖时间，方便观察成功和失败的现象 */
            if(KEY0 == 0)
            {
                LCD_WriteLine(LOG_NORMAL, "KEY 0 TEST PASSED");
                return 0;
            }
            else
            {
                /* 为了简化测试demo逻辑，此处认为过不了防抖的按键就有问题 */
                LCD_WriteLine(LOG_ERROR, "KEY 0 TEST Failed");
                return -1;
            }
        }
    }
}

int Key1_Test(void)
{
    while(1)
    {
        if(KEY1 == 0)
        {
            delay_ms(1000); /* 设置较长的防抖时间，方便观察成功和失败的现象 */
            if(KEY1 == 0)
            {
                LCD_WriteLine(LOG_NORMAL, "KEY 1 TEST PASSED");
                return 0;
            }
            else
            {
                /* 为了简化测试demo逻辑，此处认为过不了防抖的按键就有问题 */
                LCD_WriteLine(LOG_ERROR, "KEY 1 TEST Failed");
                return -1;
            }
        }
    }
}

int Key_WK_UP_Test(void)
{
    while(1)
    {
        if(WK_UP == 1)
        {
            delay_ms(1000); /* 设置较长的防抖时间，方便观察成功和失败的现象 */
            if(WK_UP == 1)
            {
                LCD_WriteLine(LOG_NORMAL, "KEY WK_UP TEST PASSED");
                return 0;
            }
            else
            {
               /* 为了简化测试demo逻辑，此处认为过不了防抖的按键就有问题 */
                LCD_WriteLine(LOG_ERROR, "KEY WK_UP TEST Failed");
                return -1;
            }
        }
    }
}


int main(void)
{
    Stm32_Clock_Init(9);
    uart_init(72, 9600);
    delay_init(72);
    LED_Init();
    LCD_Init();
    
    POINT_COLOR=RED;
    LCD_Clear(WHITE);
    LCD_WriteLine(LOG_NORMAL, "KEY TEST START");
    LCD_WriteLine(LOG_NORMAL, "Please Press KEY 0...");
    
    while(1)
    {
        if(Key0_Test())
        {
            Return_and_Stop(1, "Key 0 NG"); /* KEY 0 测试失败，直接返回错误并结束运行 */
        }
        LCD_WriteLine(LOG_NORMAL, "Please press KEY 1...");
        if(Key1_Test())
        {
            Return_and_Stop(2, "Key 1 NG"); /* KEY 1 测试失败，直接返回错误并结束运行 */
        }
        LCD_WriteLine(LOG_NORMAL, "Please press KEY WK_UP...");
        if(Key_WK_UP_Test())
        {
            Return_and_Stop(3, "Key WK_UP NG"); /* KEY wake up 测试失败，直接返回错误并结束运行 */
        }
        LCD_WriteLine(LOG_NORMAL, "Test finished");
        
        delay_ms(1000);
        delay_ms(1000);
        Return_and_Stop(0, "Test OK");      /* 所有项目测试通过，返回0，并结束运行 */
    }
}











