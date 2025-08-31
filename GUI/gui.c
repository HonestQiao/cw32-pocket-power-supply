#include "gui.h"

#include "FS2711.h"
#include "gpio.h"
#include "key.h"
#include "lcd.h"
#include "temperature.h"
#include "volt_curr.h"
#include "vc.h"
#include "adc.h"
const unsigned char temp_symbol[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x1f, 0x92, 0x20, 0x4c, 0x40, 0x20, 0x00, 0x20, 0x00, /* 0 '℃'*/
    0x20, 0x00, 0x20, 0x00, 0x20, 0x00, 0x60, 0x00, 0xc0, 0x60, 0x00, 0x1f, 0x00, 0x00, 0x00, 0x00};
struct pps_param_t
{
    /* data */
    uint16_t volt;
    uint16_t curr;
    uint16_t id;
    uint16_t max_volt;
    uint16_t min_volt;
    uint16_t max_curr;
    uint16_t volt_interval;
    uint16_t curr_interval;
    uint16_t set_mode;
    uint16_t set_type;
};
struct pdf_param_t
{
    uint16_t set_mode;
    uint16_t set_type;
    uint16_t max_curr;
    uint16_t curr;
};
struct runTimes_param_t
{
    uint8_t start;
    uint32_t old_times;
    uint32_t now_times;
    uint32_t run_times;
};

uint16_t screen_mode = 0;
uint8_t refresh_flag = 1;
uint8_t pdo_id = 0;

struct pps_param_t now_pps;
struct pdf_param_t now_pdf;
struct runTimes_param_t out_runTimes;
struct runTimes_param_t runtimes_log[10];
uint8_t log_index = 0;
uint8_t overcurr_type = 0;
void sel_menu_item(uint8_t item, uint8_t sel_id)
{
    switch (item)
    {
    case 0:
        LCD_ShowString(42, 8, "PD Power MODE", (sel_id == 0) ? WHITE : LCD_RGB888_to_RGB565(0x767676), BLACK, 24, 0);
        break;
    case 1:
        LCD_ShowString(72, 52, "PDO Data", (sel_id == 1) ? WHITE : LCD_RGB888_to_RGB565(0x767676), BLACK, 24, 0);
        break;
    case 2:
        LCD_ShowString(18, 96, "Charging Standard", (sel_id == 2) ? WHITE : LCD_RGB888_to_RGB565(0x767676), BLACK, 24, 0);
        break;

    default:
        break;
    }
}
void screen_main(void)
{
    static uint8_t sel_id = 0;
    static uint8_t old_sel_id = 0;
    uint8_t ctr_key = key_get_event();

    if (refresh_flag)
    {
        LCD_Fill(0, 0, LCD_W, LCD_H, BLACK); // 清屏
        refresh_flag = 0;
        LCD_ShowString(42, 8, "PD Power MODE", (sel_id == 0) ? WHITE : LCD_RGB888_to_RGB565(0x767676), BLACK, 24, 0);
        LCD_ShowString(72, 52, "PDO Data", (sel_id == 1) ? WHITE : LCD_RGB888_to_RGB565(0x767676), BLACK, 24, 0);
        LCD_ShowString(18, 96, "Charging Standard", (sel_id == 2) ? WHITE : LCD_RGB888_to_RGB565(0x767676), BLACK, 24, 0);
    }

    if (old_sel_id != sel_id)
    {
        sel_menu_item(sel_id,sel_id);
        sel_menu_item(old_sel_id,sel_id);
        old_sel_id = sel_id;
    }

    switch(ctr_key)
    {
        case KEY_UP:
            if(sel_id)
            {
                sel_id--;
            }
            else
            {
                sel_id = 2;
            }
            break;
        case KEY_DOW:
            sel_id++;
            if(sel_id > 2)
            {
                sel_id = 0;
            }
            break;
        case KEY_LEFT:
            refresh_flag = 0;
            break;
        case KEY_RIGHT:
            refresh_flag = 0;
            break;
        case KEY_OK:
            // 进入
            screen_mode  = sel_id + 1;
            refresh_flag = 1;
            break;

        default:
            refresh_flag = 0;
            break;
    }
}
void screen_pd_mode(void)
{
    static uint8_t old_pdo_type = 0;
    uint8_t ctr_key = key_get_event();
    char    buf[20];
    
    if(refresh_flag)
    {
        LCD_Fill(0, 0, LCD_W, LCD_H, BLACK); // 清屏
        old_pdo_type = FS2711_PDO_List.pdo_type[pdo_id];
    }
    if(FS2711_PDO_List.pdo_type[pdo_id] == 0)
    {
        if(old_pdo_type == 1)
        {
            old_pdo_type = 0;
            LCD_Fill(24, 34, LCD_W,58, BLACK); // 清屏
        }
        LCD_ShowString(10, 8, "PD Fixed", LCD_RGB888_to_RGB565(0xf53333), LCD_RGB888_to_RGB565(0xf4d407), 24, 0);
        sprintf(buf, "%.2d.%.2dV", FS2711_PDO_List.pdo_max_volt[pdo_id] / 1000, FS2711_PDO_List.pdo_max_volt[pdo_id] / 10 % 100); // 5000mv
        // LCD_ShowString(64, 34, buf, WHITE, BLACK, 24, 0);
        LCD_ShowString_User(72, 34, buf, WHITE, BLACK, USER_FONT_2, 0);

        sprintf(buf, "%.2d.%.2dA", FS2711_PDO_List.pdo_max_curr[pdo_id] / 1000, FS2711_PDO_List.pdo_max_curr[pdo_id] / 10 % 100); // 5000mv
        // LCD_ShowString(64, 70, buf, WHITE, BLACK, 24, 0);
        LCD_ShowString_User(72, 70, buf, WHITE, BLACK, USER_FONT_2, 0);

    }
    else
    {
        if (old_pdo_type == 0)
        {
            old_pdo_type = 1;
            LCD_Fill(10, 8, 120,34, BLACK); // 清屏
        }
        LCD_ShowString(10, 8, "PPS", LCD_RGB888_to_RGB565(0x6929e1), LCD_RGB888_to_RGB565(0x1bf407), 24, 0);
        sprintf(buf, "%.2d.%.2d~%.2d.%.2dV", FS2711_PDO_List.pdo_min_volt[pdo_id] / 1000, FS2711_PDO_List.pdo_min_volt[pdo_id] / 10 % 100, FS2711_PDO_List.pdo_max_volt[pdo_id] / 1000, FS2711_PDO_List.pdo_max_volt[pdo_id] / 10 % 100); // 5000mv
        // LCD_ShowString(9, 34, buf, WHITE, BLACK, 24, 0);
        LCD_ShowString_User(24, 34, buf, WHITE, BLACK, USER_FONT_2, 0);
        sprintf(buf, "%.2d.%.2dA", FS2711_PDO_List.pdo_max_curr[pdo_id] / 1000, FS2711_PDO_List.pdo_max_curr[pdo_id] / 10 % 100); // 5000mv
        // LCD_ShowString(64, 70, buf, WHITE, BLACK, 24, 0);
        LCD_ShowString_User(72, 70, buf, WHITE, BLACK, USER_FONT_2, 0);
    }
    switch(ctr_key)
    {
        case KEY_UP:
            if(pdo_id)
            {
                pdo_id--;
            }
            else
            {
                pdo_id = FS2711_PDO_List.pdo_num - 1;
            }
            // refresh_flag = 1;
            break;
        case KEY_DOW:
            pdo_id++;
            if(pdo_id >= FS2711_PDO_List.pdo_num)
            {
                pdo_id = 0;
            }
            // refresh_flag = 1;
            break;
        case KEY_LEFT:
            screen_mode  = 0;
            refresh_flag = 1;
            break;
        case KEY_RIGHT:
            break;
        case KEY_OK:
            // 进入
            screen_mode  = 0x11;
            refresh_flag = 1;
            LCD_Fill(0, 0, LCD_W, LCD_H, BLACK); // 清屏
            // 120-12*8/2, 67 - 12
            LCD_ShowString(72, 55, "Wait ...", WHITE, BLACK, 24, 0);
            //
            if(FS2711_PDO_List.pdo_type[pdo_id] == 0)
            {
                now_pdf.curr     = FS2711_PDO_List.pdo_max_curr[pdo_id];
                now_pdf.max_curr = FS2711_PDO_List.pdo_max_curr[pdo_id];
                now_pps.set_type = 0;
                FS2711_Open_PD(pdo_id);
            }
            else
            {
                now_pps.id            = pdo_id;
                now_pps.volt          = 6000;
                now_pps.curr          = 1000;
                now_pps.max_volt      = FS2711_PDO_List.pdo_max_volt[pdo_id];
                now_pps.min_volt      = FS2711_PDO_List.pdo_min_volt[pdo_id];
                now_pps.max_curr      = FS2711_PDO_List.pdo_max_curr[pdo_id];
                now_pps.volt_interval = 100;
                now_pps.curr_interval = 100;
                now_pps.set_type      = 0; // 先设置电压
                FS2711_Open_PPS(now_pps.id, now_pps.volt, now_pps.volt, now_pps.curr);
            }
            set_overcurr_value(FS2711_PDO_List.pdo_max_curr[pdo_id] + 100);//默认限最大流
            vc_set_overcurr_value(FS2711_PDO_List.pdo_max_curr[pdo_id]);//默认限最大流
            // FS2711_Open_PPS(uint8_t PDOID, uint16_t start_volt, uint16_t end_volt, uint16_t max_curr)
            SysTickDelay(500);
            break;

        default:
            refresh_flag = 0;
            break;
    }
}
void pdf_add_val(void)
{
    uint16_t add_interval = 0;
    switch(now_pdf.set_type)
    {
        case 0:
            add_interval = 1000;
            break;
        case 1:
            add_interval = 100;
            break;
        default:
            break;
    }
    now_pdf.curr += add_interval;
    if(now_pdf.curr > now_pdf.max_curr)
    {
        now_pdf.curr = now_pdf.max_curr;
    }
}
void pdf_dec_val(void)
{
    uint16_t add_interval = 0;
    switch(now_pdf.set_type)
    {
        case 0:
            add_interval = 1000;
            break;
        case 1:
            add_interval = 100;
            break;
        default:
            break;
    }
    if(now_pdf.curr > add_interval)
    {
        now_pdf.curr -= add_interval;
    }
    else
    {
        now_pdf.curr = 0;
    }
}
void pps_add_val(void)
{
    uint16_t add_interval = 0;
    switch(now_pps.set_type)
    {
        case 0:
            add_interval = 10000;
            break;
        case 1:
            add_interval = 1000;
            break;
        case 2:
            add_interval = 100;
            break;
        case 3:
            add_interval = 1000;
            break;
        case 4:
            add_interval = 100;
            break;
        default:
            break;
    }
    if(now_pps.set_type < 3)
    {
        now_pps.volt += add_interval;
        if(now_pps.volt > now_pps.max_volt)
        {
            now_pps.volt = now_pps.max_volt;
        }
    }
    else
    {
        now_pps.curr += add_interval;
        if(now_pps.curr > now_pps.max_curr)
        {
            now_pps.curr = now_pps.max_curr;
        }
    }
}
void pps_dec_val(void)
{
    uint16_t add_interval = 0;
    switch(now_pps.set_type)
    {
        case 0:
            add_interval = 10000;
            break;
        case 1:
            add_interval = 1000;
            break;
        case 2:
            add_interval = 100;
            break;
        case 3:
            add_interval = 1000;
            break;
        case 4:
            add_interval = 100;
            break;
        default:
            break;
    }
    if(now_pps.set_type < 3)
    {
        if((now_pps.volt - add_interval) > now_pps.min_volt)
        {
            now_pps.volt -= add_interval;
        }
        else
        {
            now_pps.volt = now_pps.min_volt;
        }
    }
    else
    {
        if(now_pps.curr > add_interval)
        {
            now_pps.curr -= add_interval;
        }
        else
        {
            now_pps.curr = 0;
        }
    }
}
    float mcu_temp;
void screen_power_state_0x11(void)
{
    uint8_t ctr_key;
    uint32_t hour, minute, second;
    uint16_t vbus, curr, pw;
    uint16_t over_volt, over_curr;
    float ntc;

    char buf[20];
    ctr_key = key_get_event();
    vbus = get_vbus_value();
    curr = get_curr_value();
    pw = curr * vbus / 1000;
    ntc = (float)get_ntc_value() / 10;
    mcu_temp = get_mcu_ts_value();

    if(refresh_flag)
    {
        LCD_Fill(0, 0, LCD_W, LCD_H, BLACK); // 清屏
        // 划线
        LCD_DrawLine(0, 20, 240, 20, WHITE);
        LCD_DrawLine(132, 0, 132, 135, WHITE);
        LCD_ShowChar_User(10, 27, 'V', LCD_RGB888_to_RGB565(0xfd7d04), BLACK, USER_FONT_1, 0);
        LCD_ShowChar_User(10, 61, 'A', LCD_RGB888_to_RGB565(0xee04f6), BLACK, USER_FONT_1, 0);
        LCD_ShowChar_User(10, 97, 'W', LCD_RGB888_to_RGB565(0x3ce025), BLACK, USER_FONT_1, 0);
        LCD_ShowString(145, 113, "MCU", LCD_RGB888_to_RGB565(0x105ef5), BLACK, FONT_1, 0);
        LCD_ShowString(145, 95, "Temp", LCD_RGB888_to_RGB565(0x3ce025), BLACK, FONT_1, 0);
        LCD_ShowChinese16x16(150, 0, "输出", WHITE, BLACK, 16, 0);
        if (FS2711_PDO_List.pdo_type[pdo_id] == PD_TYPE_FIXED)
        {
            LCD_ShowString(10, 0, "PD F", LCD_RGB888_to_RGB565(0x3aeff4), BLACK, FONT_1, 0);
            LCD_ShowString(145, 60, "Max U", LCD_RGB888_to_RGB565(0xfd7d04), BLACK, FONT_1, 0);
            LCD_ShowString(145, 77, "Max C", LCD_RGB888_to_RGB565(0xee04f6), BLACK, FONT_1, 0);

            sprintf(buf, "%dV", FS2711_PDO_List.pdo_max_volt[pdo_id] / 1000); //
            LCD_ShowString(47, 0, buf, LCD_RGB888_to_RGB565(0x3ce025), BLACK, FONT_1, 0);
            sprintf(buf, "%d.%.2dA", FS2711_PDO_List.pdo_max_curr[pdo_id] / 1000, FS2711_PDO_List.pdo_max_curr[pdo_id] / 10 % 100); //
            LCD_ShowString(76, 0, buf, LCD_RGB888_to_RGB565(0x3ce025), BLACK, FONT_1, 0);
            sprintf(buf, "%.2d.%.2dV", FS2711_PDO_List.pdo_max_volt[pdo_id] / 1000, FS2711_PDO_List.pdo_max_volt[pdo_id] / 10 % 100); // 5000mv
            LCD_ShowString(191, 60, buf, WHITE, BLACK, FONT_1, 0);
        }
        else
        {
            LCD_ShowString(7, 0, "PPS", LCD_RGB888_to_RGB565(0x3ce025), BLACK, FONT_1, 0);
            LCD_ShowString(145, 60, "Set U", LCD_RGB888_to_RGB565(0xfd7d04), BLACK, FONT_1, 0);
            LCD_ShowString(145, 77, "Max C", LCD_RGB888_to_RGB565(0xee04f6), BLACK, FONT_1, 0);

            sprintf(buf, "%d.%d~%dV", now_pps.min_volt / 1000, now_pps.min_volt / 100 % 10, now_pps.max_volt / 1000); //
            LCD_ShowString(32, 0, buf, LCD_RGB888_to_RGB565(0x3ce025), BLACK, FONT_1, 0);
            sprintf(buf, "%d.%.2dA", now_pps.max_curr / 1000, now_pps.max_curr / 10 % 100); //
            LCD_ShowString(91, 0, buf, LCD_RGB888_to_RGB565(0x3ce025), BLACK, FONT_1, 0);
        }
        LCD_ShowChar(231, 60, 'V', WHITE, BLACK, FONT_1, 0);
        LCD_ShowChar(231, 77, 'A', WHITE, BLACK, FONT_1, 0);

        LCD_Show_array(223, 95, 16, 16, WHITE, BLACK, temp_symbol);
        LCD_Show_array(223, 113, 16, 16, WHITE, BLACK, temp_symbol);
    }
    if(FS2711_PDO_List.pdo_type[pdo_id] == PD_TYPE_FIXED)
    {
        if(now_pdf.set_mode)
        {
            LCD_ShowIntNum(191, 77, 0, 1, WHITE, BLACK, FONT_1);
            LCD_ShowIntNum(199, 77, now_pdf.curr / 1000 % 10, 1, (now_pdf.set_type == 0) ? RED : WHITE, BLACK, FONT_1); // 3
            LCD_ShowChar(207, 77, '.', WHITE, BLACK, FONT_1, 0);
            LCD_ShowIntNum(215, 77, now_pdf.curr / 100 % 10, 1, (now_pdf.set_type == 1) ? RED : WHITE, BLACK, FONT_1); // 4
            LCD_ShowIntNum(223, 77, now_pdf.curr / 10, 1, WHITE, BLACK, FONT_1);

        }
        else
        {
            sprintf(buf, "%.2d.%.2dA", now_pdf.curr / 1000, now_pdf.curr / 10 % 100); // 5000mv
            LCD_ShowString(191, 77, buf, WHITE, BLACK, FONT_1, 0);
        }
        over_volt = FS2711_PDO_List.pdo_max_volt[pdo_id];
        over_curr = now_pdf.curr;
    }
    else
    {
        if (now_pps.set_mode)
        {
            LCD_ShowIntNum(191, 60, now_pps.volt / 10000 % 10, 1, (now_pps.set_type == 0) ? RED : WHITE, BLACK, FONT_1); // 0
            LCD_ShowIntNum(199, 60, now_pps.volt / 1000 % 10, 1, (now_pps.set_type == 1) ? RED : WHITE, BLACK, FONT_1);  // 1
            LCD_ShowChar(207, 60, '.', WHITE, BLACK, FONT_1, 0);
            LCD_ShowIntNum(215, 60, now_pps.volt / 100 % 10, 1, (now_pps.set_type == 2) ? RED : WHITE, BLACK, FONT_1); // 2
            LCD_ShowIntNum(223, 60, now_pps.volt / 10, 1, WHITE, BLACK, FONT_1);


            LCD_ShowIntNum(191, 77, 0, 1, WHITE, BLACK, FONT_1);
            LCD_ShowIntNum(199, 77, now_pps.curr / 1000 % 10, 1, (now_pps.set_type == 3) ? RED : WHITE, BLACK, FONT_1); // 3
            LCD_ShowChar(207, 77, '.', WHITE, BLACK, FONT_1, 0);
            LCD_ShowIntNum(215, 77, now_pps.curr / 100 % 10, 1, (now_pps.set_type == 4) ? RED : WHITE, BLACK, FONT_1); // 4
            LCD_ShowIntNum(223, 77, now_pps.curr / 10, 1, WHITE, BLACK, FONT_1);
        }
        else
        {
            sprintf(buf, "%.2d.%.2d", now_pps.volt / 1000, now_pps.volt / 10 % 100); // 5000mv
            LCD_ShowString(191, 60, buf, WHITE, BLACK, FONT_1, 0);
            sprintf(buf, "%.2d.%.2d", now_pps.curr / 1000, now_pps.curr / 10 % 100); // 5000mv
            LCD_ShowString(191, 77, buf, WHITE, BLACK, FONT_1, 0);
        }
        over_volt = now_pps.volt;
        over_curr = now_pps.curr;
    }
    // 判断过流和过压,允许超100ma/mv
    if(((vbus > (over_volt + 200)) || (curr > (over_curr + 100))))
    {
        close_mos_out();
        overcurr_type = 1;
    }

    // 显示电流电压功率值
    sprintf(buf, "%.2d.%.3d", vbus / 1000, vbus % 1000); // 5000mv
    LCD_ShowString(47, 27, buf, WHITE, BLACK, 24, 0);
    sprintf(buf, "%.2d.%.3d", curr / 1000, curr % 1000); // 5000mv
    LCD_ShowString(47, 61, buf, WHITE, BLACK, 24, 0);
    sprintf(buf, "%.2d.%.3d", pw / 1000, pw % 1000); // mw
    LCD_ShowString(47, 97, buf, WHITE, BLACK, 24, 0);

    // LCD_ShowString(150, 0, "OUT", WHITE, BLACK, FONT_1, 0);
    if(get_mos_out_state() == 1)
    {
        LCD_ShowString(191, 0, "ON ", WHITE, GREEN, FONT_1, 0);
    }
    else
    {
        LCD_ShowString(191, 0, "OFF", WHITE, RED, FONT_1, 0);
    }

    if(out_runTimes.start)
    {
        out_runTimes.now_times = GetTick();
        out_runTimes.run_times += out_runTimes.now_times - out_runTimes.old_times;

        if(out_runTimes.run_times == 0)
        {
            runtimes_log[log_index].now_times = out_runTimes.now_times;
            runtimes_log[log_index++].old_times = out_runTimes.old_times;
            log_index = log_index%10;
        }
        out_runTimes.old_times = out_runTimes.now_times;

    }

    if(overcurr_type != 0)
    {
        //过流停止计时
        overcurr_type = 0;
        out_runTimes.start = 0;
    }
    second = out_runTimes.run_times / 1000;
    minute = second / 60 % 60;
    hour = second / 3600 % 99;
    second = second % 60;
    sprintf(buf, "%.2d:%.2d:%.2d",hour,minute,second); //
    LCD_ShowString(140, 27, buf, LCD_RGB888_to_RGB565(0xffde00), BLACK, 24, 0);
    // 显示ntc温度

    sprintf(buf, "%.1f", ntc); // 5000mv
    LCD_ShowString(191, 95, buf, WHITE, BLACK, FONT_1, 0);
    // 显示MCU内部温度

    sprintf(buf, "%2.1f", mcu_temp); // 5000mv
    LCD_ShowString(191, 113, buf, WHITE, BLACK, FONT_1, 0);


    switch(ctr_key)
    {
        case KEY_UP:
            if(FS2711_PDO_List.pdo_type[pdo_id] == PD_TYPE_PPS)
            {
                if(now_pps.set_mode == 1)
                {
                    pps_add_val();
                }
            }
            else
            {
                if(now_pdf.set_mode == 1)
                {
                    pdf_add_val();
                }
            }
            break;
        case KEY_DOW:
            if(FS2711_PDO_List.pdo_type[pdo_id] == PD_TYPE_PPS)
            {
                if(now_pps.set_mode == 1)
                {
                    pps_dec_val();
                }
            }
            else
            {
                if(now_pdf.set_mode == 1)
                {
                    pdf_dec_val();
                }
            }
            break;
        case KEY_LEFT:
            screen_mode      = 0x01;
            refresh_flag     = 1;
            now_pps.set_mode = 0;
            now_pdf.set_mode = 0;
            close_mos_out();
            out_runTimes.start = 0;
            out_runTimes.run_times = 0;
            break;
        case KEY_RIGHT:
            // 进入pps设置
            if(FS2711_PDO_List.pdo_type[pdo_id] == PD_TYPE_PPS)
            {
                // 进入设置模式，可以修改电压的十位，个位，小数点后一位，电压的个位，小数点后一位
                if(now_pps.set_mode == 1)
                {
                    // 已经进入设置界面
                    now_pps.set_type++;
                    if(now_pps.set_type >= 5)
                    {
                        now_pps.set_type = 0;
                    }
                }
                else
                {
                    // 第一次进入设置
                    now_pps.set_mode = 1;
                    now_pps.set_type = 0;
                }
            }
            else
            {
                if(now_pdf.set_mode == 1)
                {
                    now_pdf.set_type++;
                    if(now_pdf.set_type >= 2)
                    {
                        now_pdf.set_type = 0;
                    }
                }
                else
                {
                    now_pdf.set_mode = 1;
                    now_pdf.set_type = 0;
                }
            }
            close_mos_out();
            out_runTimes.start = 0;
            break;
        case KEY_OK:
            // 进入
            if(FS2711_PDO_List.pdo_type[pdo_id] == PD_TYPE_PPS)
            {
                FS2711_Open_PPS(now_pps.id, now_pps.volt, now_pps.volt, now_pps.curr);
            }
            if(get_mos_out_state())
            {
                close_mos_out();
                out_runTimes.start = 0;
            }
            else
            {
                open_mos_out();
                if (out_runTimes.start == 0)
                {
                    out_runTimes.start = 1;
                    out_runTimes.run_times = 0;
                    out_runTimes.old_times = GetTick();
                }
                set_overcurr_value(over_curr + 100);
                vc_set_overcurr_value(over_curr + 100);
            }
            now_pps.set_mode = 0;
            now_pdf.set_mode = 0;
            break;

        default:
            refresh_flag = 0;
            break;
    }
}
void screen_pd_data(void)
{
    uint8_t i = 0;
    uint8_t pps_num, fixed_num;

    char    buf[40];
    uint8_t ctr_key = key_get_event();
    pps_num         = 0;
    fixed_num       = 0;
    if(refresh_flag)
    {
        LCD_Fill(0, 0, LCD_W, LCD_H, BLACK); // 清屏

        LCD_ShowString(10, 12, "PD Fixed", LCD_RGB888_to_RGB565(0xf53333), LCD_RGB888_to_RGB565(0xf4d407), 16, 0);
        // 第一排做多显示三个
        // 第二排最多显示两个
        LCD_ShowString(10, 88, "PPS", LCD_RGB888_to_RGB565(0x6929e1), LCD_RGB888_to_RGB565(0x1bf407), 16, 0);
        // 显示电压数据范围
        // 没有数据就显示UnSupported
        for(i = 0; i < FS2711_PDO_List.pdo_num; i++)
        {
            if(FS2711_PDO_List.pdo_type[i] == PD_TYPE_FIXED)
            {
                sprintf(buf, "%dV %d.%.2dA",
                        FS2711_PDO_List.pdo_max_volt[i] / 1000,
                        FS2711_PDO_List.pdo_max_curr[i] / 1000,
                        FS2711_PDO_List.pdo_max_curr[i] / 10 % 100);
                if(fixed_num < 3)
                {
                    LCD_ShowString(10 + fixed_num * 72, 37, buf, WHITE, BLACK, 16, 0); // 1 7 84 161
                }
                else
                {
                    LCD_ShowString(10 + (fixed_num - 3) * 80, 57, buf, WHITE, BLACK, 16, 0); // 2 7 107
                }
                fixed_num++;
            }
            else
            {
                sprintf(buf, "%d.%dV~%d.%dV %d.%.2dA",
                        FS2711_PDO_List.pdo_min_volt[i] / 1000,
                        FS2711_PDO_List.pdo_min_volt[i] / 100 % 10,
                        FS2711_PDO_List.pdo_max_volt[i] / 1000,
                        FS2711_PDO_List.pdo_max_volt[i] / 100 % 10,
                        FS2711_PDO_List.pdo_max_curr[i] / 1000,
                        FS2711_PDO_List.pdo_max_curr[i] / 10 % 100);
                LCD_ShowString(10, 111, buf, WHITE, BLACK, 16, 0);
                pps_num++;
            }
        }
        if(pps_num == 0)
        {
            LCD_ShowString(10, 111, "UnSupported", LCD_RGB888_to_RGB565(0xf53333), BLACK, 16, 0);
        }
    }

    switch(ctr_key)
    {
        case KEY_UP:
            // refresh_flag = 1;

            break;
        case KEY_DOW:
            // refresh_flag = 1;
            break;
        case KEY_LEFT:
            screen_mode  = 0x00;
            refresh_flag = 1;
            break;
        case KEY_RIGHT:
            break;
        case KEY_OK:
            // 进入
            // screen_mode = 0x111;
            // refresh_flag = 1;
            break;

        default:
            refresh_flag = 0;
            break;
    }
}
/**
 * Charging Standard
 */
void screen_ChargingStandard_mode(void)
{
    uint8_t ctr_key = key_get_event();

    if(refresh_flag)
    {
        LCD_Fill(0, 0, LCD_W, LCD_H, BLACK); // 清屏
        // 划线
        //  FS2711_other_protocol();
        LCD_ShowChinese32x32(56, 51, "暂未开放", WHITE, BLACK, 32, 0);
    }
    uint16_t dis_qc2_flag = get_QC2_volt_flag();
    uint16_t dis_qc3_flag = get_QC3_volt_flag();
    // 扫描其他协议,出pdo以外的
    //  LCD_ShowString(0, 0, "QC2:5V9V12V", GREEN, BLACK, 24, 0);
    //  LCD_ShowString(0, 0, "9V", GREEN, BLACK, 24, 0);
    switch(ctr_key)
    {
        case KEY_UP:
            break;
        case KEY_DOW:

            break;
        case KEY_LEFT:
            screen_mode  = 0x00;
            refresh_flag = 1;
            break;
        case KEY_RIGHT:
            break;
        case KEY_OK:
            break;

        default:
            refresh_flag = 0;
            break;
    }
}
void screen_run(void)
{
    switch(screen_mode)
    {
        case 0:
            /* code */
            screen_main();
            break;
        case 1:
            /* code */
            screen_pd_mode();
            break;
        case 2:
            /* code */
            screen_pd_data();
            break;
        case 3:
            /* code */
            screen_ChargingStandard_mode();
            break;
        case 0x11:
            /* code */
            screen_power_state_0x11();
            break;
        default:
            screen_main();
            break;
    }
}
