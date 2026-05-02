#include "led.h"
#include "delay.h"
#include "sys.h"
#include "usart.h"
#include "lcd.h"
#include "key.h"
/* 包含UID加密头文件 */
#include "UID_Encryption.h"
#include "stdlib.h"


/** @breif  通过计算得到由用户自行指定的存储秘钥的起始地址：0x08020008, 计算公式用户可随意定义，只要返回的地址正确就行 */
static uint32_t *calculate_key_addr_0x08020008(uint32_t part1, uint32_t part2, uint32_t part3)
{
    /* 0x400 * */
    return (uint32_t*)(part1 * part2 - part3);
}
/** @breif  通过计算得到STM32F103的UID的其实地址：0x1FFFF7E8, 计算公式用户可随意定义，只要返回的地址正确就行 */
static uint32_t *calculate_uid_addr_0x1FFFF7E8(uint32_t part1, uint32_t part2, uint32_t part3)
{
    return (uint32_t*)(part1 * part2 + part3 * 4);
}

/** @breif  通过计算得到12字节长度的自定义ID: {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}
    自定义ID的值和计算公式用户可随意定义，只要返回的自定义ID存储的起始地址正确就行 */
static uint32_t *calculate_my_id(void)
{
    static uint8_t id[12], i;
    
    for(i = 0; i < 12; i++)
    {
        id[i] = i;
    }
    
    return (uint32_t*)id;
}
/**** 验证密钥所需的一些参数 */
#define KEY_LOCATION   calculate_key_addr_0x08020008(0x400, 0x20094, 0x4FF8)  //密钥在当前芯片中的存储地址
#define UID_LOCATION   calculate_uid_addr_0x1FFFF7E8(0x1000, 0x10000, 0x3FFFDFA)  //当前芯片UID所在地址
#define MYID_LOCATION  calculate_my_id()

static void printf_parameters(void)
{
    uint8_t *base = (uint8_t*)KEY_LOCATION, i;
    
    printf("key location:0x%08X, content:\r\n",(uint32_t)base);
    for(i = 0; i < 12; i++)
    {
        printf("%02X ", base[i]);
    }
    printf("\r\n");
    
    base = (uint8_t*)UID_LOCATION;
    printf("uid location:0x%08X, content:\r\n",(uint32_t)base);
    for(i = 0; i < 12; i++)
    {
        printf("%02X ", base[i]);
    }
    printf("\r\n");
    
    base = (uint8_t*)MYID_LOCATION;
    printf("my id content:\r\n");
    
    for(i = 0; i < 12; i++)
    {
        printf("%02X ", base[i]);
    }
    printf("\r\n");
}


/* 通过函数指针隐式调用UID加密验证接口UID_Encryption_Key_Check(),
    通过这种方式调用，UID_Encryption_Key_Check的入口地址不会在代码中多次出现，
    因为入口地址将在运算过程执行完毕直接出现在CPU寄存器中，
    那么反汇编就没法看到直接调用UID_Encryption_Key_Check()进行验证的操作 */

typedef char (*entry_t) (void*, void*, void*,eKeyLengthType keyLength, eEndiaType endiaType, eAlgorithmType AlgorithmNum);

/* 用来保存拆分的秘钥信息，可以保存到更隐蔽的或者动态的内存中 */
static struct
{
    entry_t value;
    uint32_t ramdom;
}entry_info;

void uid_encryption_certification_init(void)
{
    srand(1155665); /* 因为STM32F1无硬件随机数，所以使用伪随机数替代，伪随机数的种子可以设置为时间戳或其他等变化的值 */
    
    /* 将UID_Encryption_Key_Check()的函数指针通过运算拆分存储 */
    entry_info.ramdom   = rand();
    entry_info.value    = (entry_t)((uint32_t)UID_Encryption_Key_Check - (uint32_t)entry_info.ramdom);
}

/** 
 *  @breif  UID加密验证的回调
*/
__forceinline void uid_encryption_certification_callback(void);
void uid_encryption_certification_callback(void)
{
    entry_t entry = (entry_t)((uint32_t)entry_info.value + (uint32_t)entry_info.ramdom);
    
    /* 计算还原出UID_Encryption_Key_Check()的函数指针，然后再调用 */
    if((entry)( KEY_LOCATION,   //传入当前芯片FLASH中的密钥，此处输入的参数与烧录器配置应当完全一致
                UID_LOCATION,   //传入当前芯片UID
                MYID_LOCATION,  //传入用户自定义ID, 此处输入的参数与烧录器配置应当完全一致
                LENGTH_12,      //传入密钥长度， 此处输入的参数与烧录器配置应当完全一致
                LITTLE_ENDIA,   //传入端序选择， 此处输入的参数与烧录器配置应当完全一致
                ALGORITHM_2))   //传入算法选择， 此处输入的参数与烧录器配置应当完全一致
    {
        printf("\r\n密钥非法!\r\n"); 
        LCD_ShowString(30,40,200,24,24,(u8*)"Invalid Key !!!");
        LED0=0;
        while(1)
        {     
            delay_ms(100);
            LED0=!LED0;
            LED1=!LED1;
        }
    }
    printf("\r\n密钥合法!\r\n");
    
    entry_info.ramdom   = rand();
    entry_info.value    = (entry_t)((uint32_t)entry - (uint32_t)entry_info.ramdom);
}

/** 
 *  @breif  UID加密验证的回调
 *  @note   使用"__forceinline" 修饰本回调，以使本回调本直接内联到调用的代码中，
 *          提高代码耦合性，防止出现反汇编时发现重复调用某一个函数的情况
 *          可以在不影响代码功能的情况下，在某些不定期的中断、事件中进行多处调用进行验证
 *          来增加反汇编破解的难度
*/
__forceinline void uid_encryption_certification_callback(void);

/**
 *  @breif  外部中断线0中断服务函数
*/
void EXTI0_IRQHandler(void)
{
    /*  验证回调调用举例：产生中断的时候检查一下
    （在不影响性能的前提下，用户需要自行斟酌） */
    uid_encryption_certification_callback();
}


int main(void)
{ 
    u8 x = 0;
    u8 lcd_id[12];      //存放LCD ID字符串    
    delay_init();       //延时函数初始化      
    uart_init(115200);  //串口初始化为9600
    LED_Init();         //初始化与LED连接的硬件接口
    LCD_Init();
    KEY_Init();
    POINT_COLOR=RED; 
    sprintf((char*)lcd_id,"LCD ID:%04X",lcddev.id);//将LCD ID打印到lcd_id数组。
    
    /* 调试阶段打印参数检查 量产时去掉 */
    #warning "调试阶段打印参数检查 量产时去掉本行提示和下一行代码：\"printf_parameters();\""
    printf_parameters();
    
    /**** 验证密钥是否有效 start ****/
    uid_encryption_certification_init();
    /* 开机时验证一下 */
    uid_encryption_certification_callback();
    /**** 验证密钥是否有效 end ****/
    
    while(1)
    {
        if(KEY0 == 0)   /* 验证回调调用举例：KEY 0事件发生时检查一下 */
        {
            uid_encryption_certification_callback();
        }
        
        
        switch(x)
        {
            case 0:LCD_Clear(WHITE);break;
            case 1:LCD_Clear(BLACK);break;
            case 2:LCD_Clear(BLUE);break;
            case 3:LCD_Clear(RED);break;
            case 4:LCD_Clear(MAGENTA);break;
            case 5:LCD_Clear(GREEN);break;
            case 6:LCD_Clear(CYAN);break;

            case 7:LCD_Clear(YELLOW);break;
            case 8:LCD_Clear(BRRED);break;
            case 9:LCD_Clear(GRAY);break;
            case 10:LCD_Clear(LGRAY);break;
            case 11:LCD_Clear(BROWN);break;
        }
        POINT_COLOR=RED;
        LCD_ShowString(30,40,200,24,24,"Mini STM32 ^_^");
        LCD_ShowString(30,70,200,16,16,"TFTLCD TEST");
        LCD_ShowString(30,90,200,16,16,"ATOM@ALIENTEK");
         LCD_ShowString(30,110,200,16,16,lcd_id);        //显示LCD ID
        LCD_ShowString(30,130,200,12,12,"2014/3/7");
        x++;
        if(x==12)x=0;
        LED0=!LED0;     
        delay_ms(1000);    
    } 
}
