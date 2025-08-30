#include "lcd_init.h"

#define LCD_BUF_SIZE 1024
uint8_t  lcd_buf[LCD_BUF_SIZE];
uint16_t lcd_buf_idx;

extern void SysTickDelay(uint32_t Delay);

void LCD_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct; // 命名结构体

    SYSCTRL_AHBPeriphClk_Enable(SYSCTRL_AHB_PERIPH_GPIOA | SYSCTRL_AHB_PERIPH_GPIOB, ENABLE);
    SYSCTRL_APBPeriphClk_Enable1(SYSCTRL_APB1_PERIPH_SPI1, ENABLE);

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.IT   = GPIO_IT_NONE;
    GPIO_InitStruct.Pins = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_Init(CW_GPIOA, &GPIO_InitStruct);

    PA04_AFx_SPI1NCS();
    PA05_AFx_SPI1SCK();
    // PA06_AFx_SPI1MISO();
    PA07_AFx_SPI1MOSI();

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.IT   = GPIO_IT_NONE;
    GPIO_InitStruct.Pins = GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_Init(CW_GPIOB, &GPIO_InitStruct);

    SPI_InitTypeDef SPI_InitStructure = {0};

    SPI_InitStructure.SPI_Direction         = SPI_Direction_1Line_TxOnly; // 双线全双工
    SPI_InitStructure.SPI_Mode              = SPI_Mode_Master;            // 主机模式
    SPI_InitStructure.SPI_DataSize          = SPI_DataSize_8b;            // 帧数据长度为8bit
    SPI_InitStructure.SPI_CPOL              = SPI_CPOL_High;              // 时钟空闲电平为低
    SPI_InitStructure.SPI_CPHA              = SPI_CPHA_2Edge;             // 第一个边沿采样
    SPI_InitStructure.SPI_NSS               = SPI_NSS_Soft;               // 片选信号由SSI寄存器控制
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_2;    // 波特率为PCLK的8分频
    SPI_InitStructure.SPI_FirstBit          = SPI_FirstBit_MSB;           // 最高有效位 MSB 收发在前
    SPI_InitStructure.SPI_Speed             = SPI_Speed_High;             // 高速SPI
    SPI_Init(CW_SPI, &SPI_InitStructure);

    SPI_Cmd(CW_SPI, ENABLE);
}

/**
 * @brief
 *
 * @param dat
 */
void __spi_wtite_8bit(u8 dat)
{
    while((CW_SPI->ISR & SPI_FLAG_TXE) == RESET)
        ;
    CW_SPI->DR = dat;
}
/**
 * @brief
 *
 * @param dat
 */
void __spi_wtite_16bit(u16 dat)
{
    while((CW_SPI->ISR & SPI_FLAG_TXE) == RESET)
        ; // 等待发送缓存为空
    CW_SPI->DR = dat >> 8;
    while((CW_SPI->ISR & SPI_FLAG_TXE) == RESET)
        ;
    CW_SPI->DR = dat;
}

void LCD_WR_DATA8_N(u8 *dat, u16 len)
{
    LCD_CS_Clr();
    while(len--)
    {
        __spi_wtite_8bit(*dat++);
    }
    while(SPI_GetFlagStatus(CW_SPI, SPI_FLAG_BUSY) == SET)
        ;
    LCD_CS_Set();
}
void LCD_WR_DATA16_N(u16 dat, int len)
{
    LCD_CS_Clr();
    while(len--)
    {
        while((CW_SPI->ISR & SPI_FLAG_TXE) == RESET)
            ; // 等待发送缓存为空
        CW_SPI->DR = dat >> 8;
        while((CW_SPI->ISR & SPI_FLAG_TXE) == RESET)
            ;
        CW_SPI->DR = dat;
    }
    while(SPI_GetFlagStatus(CW_SPI, SPI_FLAG_BUSY) == SET)
        ; // 等待总线空闲才能拉高cs
    LCD_CS_Set();
}
/******************************************************************************
      函数说明：LCD写入数据
      入口数据：dat 写入的数据
      返回值：  无
******************************************************************************/
void LCD_WR_DATA8(u8 dat)
{
    LCD_CS_Clr();
    __spi_wtite_8bit(dat);
    while(SPI_GetFlagStatus(CW_SPI, SPI_FLAG_BUSY) == SET)
        ;
    LCD_CS_Set();
}

/******************************************************************************
      函数说明：LCD写入数据
      入口数据：dat 写入的数据
      返回值：  无
******************************************************************************/
void LCD_WR_DATA(u16 dat)
{
    LCD_CS_Clr();
    // __spi_wtite_8bit(dat>>8);
    // __spi_wtite_8bit(dat);
    __spi_wtite_16bit(dat);
    while(SPI_GetFlagStatus(CW_SPI, SPI_FLAG_BUSY) == SET)
        ;
    LCD_CS_Set();
}

/******************************************************************************
      函数说明：LCD写入命令
      入口数据：dat 写入的命令
      返回值：  无
******************************************************************************/
void LCD_WR_REG(u8 dat)
{
    LCD_DC_Clr(); // 写命令
    LCD_CS_Clr();
    __spi_wtite_8bit(dat);
    while(SPI_GetFlagStatus(CW_SPI, SPI_FLAG_BUSY) == SET)
        ;
    LCD_CS_Set();
    LCD_DC_Set(); // 写数据
}

/******************************************************************************
      函数说明：设置起始和结束地址
      入口数据：x1,x2 设置列的起始和结束地址
                y1,y2 设置行的起始和结束地址
      返回值：  无
******************************************************************************/
void LCD_Address_Set(u16 x1, u16 y1, u16 x2, u16 y2)
{
    if(USE_HORIZONTAL == 0)
    {
        LCD_WR_REG(0x2a); // 列地址设置
        LCD_WR_DATA(x1 + 52);
        LCD_WR_DATA(x2 + 52);
        LCD_WR_REG(0x2b); // 行地址设置
        LCD_WR_DATA(y1 + 40);
        LCD_WR_DATA(y2 + 40);
        LCD_WR_REG(0x2c); // 储存器写
    }
    else if(USE_HORIZONTAL == 1)
    {
        LCD_WR_REG(0x2a); // 列地址设置
        LCD_WR_DATA(x1 + 53);
        LCD_WR_DATA(x2 + 53);
        LCD_WR_REG(0x2b); // 行地址设置
        LCD_WR_DATA(y1 + 40);
        LCD_WR_DATA(y2 + 40);
        LCD_WR_REG(0x2c); // 储存器写
    }
    else if(USE_HORIZONTAL == 2)
    {
        LCD_WR_REG(0x2a); // 列地址设置
        LCD_WR_DATA(x1 + 40);
        LCD_WR_DATA(x2 + 40);
        LCD_WR_REG(0x2b); // 行地址设置
        LCD_WR_DATA(y1 + 53);
        LCD_WR_DATA(y2 + 53);
        LCD_WR_REG(0x2c); // 储存器写
    }
    else
    {
        LCD_WR_REG(0x2a); // 列地址设置
        LCD_WR_DATA(x1 + 40);
        LCD_WR_DATA(x2 + 40);
        LCD_WR_REG(0x2b); // 行地址设置
        LCD_WR_DATA(y1 + 52);
        LCD_WR_DATA(y2 + 52);
        LCD_WR_REG(0x2c); // 储存器写
    }
}

void LCD_Init(void)
{

    LCD_GPIO_Init(); // 初始化GPIO

    LCD_RES_Clr(); // 复位
    SysTickDelay(100);
    LCD_RES_Set();
    SysTickDelay(100);

    LCD_BLK_Set(); // 打开背光
    SysTickDelay(100);

    LCD_WR_REG(0x11);  // Sleep exit
    SysTickDelay(120); // Delay 120ms
    LCD_WR_REG(0x36);  // MX, MY, RGB mode
    if(USE_HORIZONTAL == 0)
        LCD_WR_DATA8(0x00);
    else if(USE_HORIZONTAL == 1)
        LCD_WR_DATA8(0xC0);
    else if(USE_HORIZONTAL == 2)
        LCD_WR_DATA8(0x70);
    else
        LCD_WR_DATA8(0xA0);

    LCD_WR_REG(0x3A);
    LCD_WR_DATA8(0x05);

    LCD_WR_REG(0xB2);
    LCD_WR_DATA8(0x0C);
    LCD_WR_DATA8(0x0C);
    LCD_WR_DATA8(0x00);
    LCD_WR_DATA8(0x33);
    LCD_WR_DATA8(0x33);

    LCD_WR_REG(0xB7);
    LCD_WR_DATA8(0x35);

    LCD_WR_REG(0xBB);
    LCD_WR_DATA8(0x19);

    LCD_WR_REG(0xC0);
    LCD_WR_DATA8(0x2C);

    LCD_WR_REG(0xC2);
    LCD_WR_DATA8(0x01);

    LCD_WR_REG(0xC3);
    LCD_WR_DATA8(0x12);

    LCD_WR_REG(0xC4);
    LCD_WR_DATA8(0x20);

    LCD_WR_REG(0xC6);
    LCD_WR_DATA8(0x0F);

    LCD_WR_REG(0xD0);
    LCD_WR_DATA8(0xA4);
    LCD_WR_DATA8(0xA1);

    LCD_WR_REG(0xE0);
    LCD_WR_DATA8(0xD0);
    LCD_WR_DATA8(0x04);
    LCD_WR_DATA8(0x0D);
    LCD_WR_DATA8(0x11);
    LCD_WR_DATA8(0x13);
    LCD_WR_DATA8(0x2B);
    LCD_WR_DATA8(0x3F);
    LCD_WR_DATA8(0x54);
    LCD_WR_DATA8(0x4C);
    LCD_WR_DATA8(0x18);
    LCD_WR_DATA8(0x0D);
    LCD_WR_DATA8(0x0B);
    LCD_WR_DATA8(0x1F);
    LCD_WR_DATA8(0x23);

    LCD_WR_REG(0xE1);
    LCD_WR_DATA8(0xD0);
    LCD_WR_DATA8(0x04);
    LCD_WR_DATA8(0x0C);
    LCD_WR_DATA8(0x11);
    LCD_WR_DATA8(0x13);
    LCD_WR_DATA8(0x2C);
    LCD_WR_DATA8(0x3F);
    LCD_WR_DATA8(0x44);
    LCD_WR_DATA8(0x51);
    LCD_WR_DATA8(0x2F);
    LCD_WR_DATA8(0x1F);
    LCD_WR_DATA8(0x1F);
    LCD_WR_DATA8(0x20);
    LCD_WR_DATA8(0x23);

    LCD_WR_REG(0x21);

    LCD_WR_REG(0x29); // Display on
}
/**
 * @brief 
 * 
 * @param buff 
 * @param buff_size 
 */
void LCD_WreitBuff(uint8_t *buff, uint16_t buff_size)
{
    while(buff_size)
    {
        /* code */
        lcd_buf[lcd_buf_idx++] = buff[1];
        lcd_buf[lcd_buf_idx++] = buff[0];
        if (lcd_buf_idx == LCD_BUF_SIZE)
        {
            LCD_WR_DATA8_N(lcd_buf, lcd_buf_idx);
            lcd_buf_idx = 0;
        }
        buff+=2;
        buff_size -= 2;
    }
}
/**
 * @brief 
 * 
 */
void LCD_FlushBuff(void)
{
    if(lcd_buf_idx > 0)
    {
        LCD_WR_DATA8_N(lcd_buf, lcd_buf_idx);
        lcd_buf_idx = 0;
    }
}
