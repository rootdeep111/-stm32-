#ifndef __MYRTC_H
#define __MYRTC_H

extern uint16_t MyRTC_Time[];

void MyRTC_Init(void);
void MyRTC_SetTime(void);//初始化RTC：配置LSI时钟、设置RTC计数器、写入BKP_DR1=0xA5A5（备份域配置完成）
void MyRTC_ReadTime(void);

#endif

