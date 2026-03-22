#include "at32m412_416_conf.h"
#include "stdio.h"

// ==================== XWD1003 引脚定义 ====================
#define XWD_RST_PORT    GPIOA
#define XWD_DIN_PORT    GPIOA
#define XWD_DOUT_PORT   GPIOA

#define XWD_RST_PIN     GPIO_PINS_0
#define XWD_DIN_PIN     GPIO_PINS_1
#define XWD_DOUT_PIN    GPIO_PINS_2

// 解决 system_clock_config 隐式声明警告
void system_clock_config(void);

// ==================== 简单 delay ====================
static void delay_ms(uint32_t ms)
{
    uint32_t i;
    for(i = 0; i < ms * 8000; i++) { }
}

// ==================== XWD GPIO 初始化（严格按 BSP 指南写法） ====================
static void xwd_gpio_init(void)
{
    gpio_init_type gpio_init_struct;

    crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);

    // 输出引脚（RST + DIN）
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_pins         = XWD_RST_PIN | XWD_DIN_PIN;
    gpio_init_struct.gpio_mode         = GPIO_MODE_OUTPUT;
    gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;
    gpio_init_struct.gpio_out_type     = GPIO_OUTPUT_PUSH_PULL;
    gpio_init_struct.gpio_pull         = GPIO_PULL_NONE;
    gpio_init(XWD_RST_PORT, &gpio_init_struct);

    // 输入引脚（DOUT）
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_pins = XWD_DOUT_PIN;
    gpio_init_struct.gpio_mode = GPIO_MODE_INPUT;
    gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
    gpio_init(XWD_DOUT_PORT, &gpio_init_struct);

    // 初始状态：接收模式
    gpio_bits_set(XWD_RST_PORT, XWD_RST_PIN);
    gpio_bits_reset(XWD_DIN_PORT, XWD_DIN_PIN);
}

// ==================== 发送函数（不变） ====================
static void xwd_send_bit(uint8_t bit)
{
    gpio_bits_reset(XWD_RST_PORT, XWD_RST_PIN);        // RST=0 发送
    if(bit)
        gpio_bits_set(XWD_DIN_PORT, XWD_DIN_PIN);
    else
        gpio_bits_reset(XWD_DIN_PORT, XWD_DIN_PIN);

    delay_ms(5);

    gpio_bits_set(XWD_RST_PORT, XWD_RST_PIN);          // RST=1 接收
}

static void xwd_send_byte(uint8_t byte)
{
    uint8_t i;
    for(i = 0; i < 8; i++)
    {
        xwd_send_bit((byte >> i) & 0x01);
    }
}

// ==================== main ====================
int main(void)
{
    uint32_t n = 1;                     // 必须放最前面

    system_clock_config();
    xwd_gpio_init();

    while(1)
    {
        printf("hello world %d\r\n", n);

        xwd_send_byte((uint8_t)n);

        if(gpio_input_data_bit_read(XWD_DOUT_PORT, XWD_DOUT_PIN))
            printf("received high from other side\r\n");
        else
            printf("received low from other side\r\n");

        n++;
        if(n > 999) n = 1;

        delay_ms(1000);
    }
}
