#include "stm32f10x.h"                  // Device header

#include "string.h"
#include <math.h>
#include <stdlib.h>

#include "Delay.h"
#include "MyRTC.h"

#include "LED.h"
#include "bump.h"

#include "OLED.h"
#include "Serial.h"
#include "Serial2.h"

#include "GY30.h"
#include "Soil.h"
#include "DHT11.h"

uint8_t temp=0;
uint8_t humi=0;
uint8_t temp2=0;
uint8_t humi2=0;
float light;
float Soil_humi;

void voice_control(void);
void blue_control(void);

uint8_t Auto_flag=1;
uint32_t manual_time=0;
uint32_t current_time=5;

int main(void)
{
	MyRTC_Init();		
	
	LED_Init();
	Bump_Init();
	
	OLED_Init();
	Serial_Init();
	Serial2_Init();
	
	GY30_Init();
	Soil_Init();
	DHT11_Init();
	
	
	OLED_ShowString(1,1,"lx");
	OLED_ShowString(1,9,"soil:");
	OLED_ShowChar(1,16,'%');
	OLED_ShowString(2, 1, "te:");
	OLED_ShowString(2, 8, "hu:");
	OLED_ShowString(2, 15, "%");
	OLED_ShowString(3, 1, "Rx:");
	OLED_ShowString(4, 1, "Tx:");
	
	Single_Write_BH1750(Continuously_H_Resolution_Mode);
	Soil_humi=Soil_humidity();
	DHT11_Receive_Data(& temp, &temp2, &humi, &humi2);
	Delay_ms(120);
	light = Multiple_read_BH1750();      
	
	
	while (1)
	{
	
		blue_control();
		voice_control();
		
		Single_Write_BH1750(Continuously_H_Resolution_Mode);
		Soil_humi=Soil_humidity();
		DHT11_Receive_Data(& temp, &temp2, &humi, &humi2);
		

		OLED_ShowNum(2,4,temp,3);
		OLED_ShowNum(2,11,humi,3);
		OLED_ShowNum(1,14,Soil_humi,2);
		Delay_ms(100);
		light = Multiple_read_BH1750();      //读出数据
        OLED_ShowNum(1,3,light,5);
		
		blue_control();
		voice_control();
		
		MyRTC_ReadTime();
		current_time=MyRTC_Time[4]*60+MyRTC_Time[5];
		if(current_time>=manual_time)
		{
			if((current_time-manual_time)>=60)
			{
				Auto_flag=1;
			}
		}
		else if(current_time<manual_time)
		{
			if((current_time+60*60-manual_time)>=60)
			{
				Auto_flag=1;
			}
		}
		

		blue_control();
		voice_control();
		
		if((Auto_flag==1)&&(manual_time!=0))
		{
			manual_time=0;
			Serial2_Printf("%d\r\n",70000);	
		}
			
		
		if(Auto_flag==1)
		{
			if(Soil_humi<=20)
			{
				Bump_ON();
			}
			if(Soil_humi>=60)
			{
				Bump_OFF();
			}
			if(light<=1000)
			{
				LED1_ON();
				LED2_ON();
			}
			if(light>1000)
			{
				LED1_OFF();
				LED2_OFF();
			}
		}
		else ;
	}
}




void voice_control(void)
{
	if (Serial_RxFlag2 == 1)		//如果接收到数据包
		{
			OLED_ShowString(3, 1,"Rx:             ");
			OLED_ShowString(3, 5, Serial_RxPacket2);				//OLED清除指定位置，并显示接收到的数据包
			
			/*将收到的数据包与预设的指令对比，以此决定将要执行的操作*/
			
			
			//补光灯
			if (strcmp(Serial_RxPacket2, "led_on") == 0)			//如果收到LED_ON指令
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				LED1_ON();
				LED2_ON();											//点亮LED
				Serial2_SendString("LED_ON_OK\r\n");				//串口回传一个字符串LED_ON_OK
				OLED_ShowString(4, 4, "Tx:         ");
				OLED_ShowString(4, 4, "LED_ON_OK");				//OLED清除指定位置，并显示LED_ON_OK
			}
			else if (strcmp(Serial_RxPacket2, "led_off") == 0)	//如果收到LED_OFF指令
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				LED1_OFF();
				LED2_OFF();										//熄灭LED
				Serial2_SendString("LED_OFF_OK\r\n");			//串口回传一个字符串LED_OFF_OK
				OLED_ShowString(4, 4,"Tx:         ");
				OLED_ShowString(4, 4, "LED_OFF_OK");			//OLED清除指定位置，并显示LED_OFF_OK
			}
			
			
			
			//水泵
			else if (strcmp(Serial_RxPacket2, "bump_on") == 0)	
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				Bump_ON();				
				Serial2_SendString("bump_on_OK\r\n");			
				OLED_ShowString(4, 4, "Tx:         ");
				OLED_ShowString(4, 4, "bump_on_OK");			
			}
			
			else if (strcmp(Serial_RxPacket2, "bump_off") == 0)	
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				Bump_OFF();									
				Serial2_SendString("bump_off_OK\r\n");			
				OLED_ShowString(4, 4, "Tx:         ");
				OLED_ShowString(4, 4, "bump_off_OK");			
			}
			
			
			//温度
			else if (strcmp(Serial_RxPacket2, "temperature") == 0)	
			{
				Serial2_Printf("%d\r\n",temp);	
				Delay_ms(1000);
				Serial2_Printf("%d\r\n",temp);		
			}
			
			
			//湿度
			else if (strcmp(Serial_RxPacket2, "humidity") == 0)	
			{
				Serial2_Printf( "%.0f",Soil_humi);	
				Delay_ms(1000);
				Serial2_Printf( "%.0f",Soil_humi);			
			}
			
			
			//光照
			else if (strcmp(Serial_RxPacket2, "light") == 0)	
			{
				Serial2_Printf( "%.0f",light);
				Delay_ms(1000);
				Serial2_Printf( "%.0f",light);			
			}
			
			
			
			else						//上述所有条件均不满足，即收到了未知指令
			{
				Serial2_SendString("ERROR_COMMAND\r\n");			//串口回传一个字符串ERROR_COMMAND
				OLED_ShowString(4, 4, "                ");
				OLED_ShowString(4, 4, "ERROR_COMMAND");			//OLED清除指定位置，并显示ERROR_COMMAND
			}
			
			Serial_RxFlag2 = 0;			//处理完成后，需要将接收数据包标志位清零，否则将无法接收后续数据包
		}
}



void blue_control(void)
{
	
	if (Serial_RxFlag == 1)
	{
		OLED_ShowString(3, 1,"Rx:             ");
		OLED_ShowString(3, 4, Serial_RxPacket);
		
		//strtok strcmp atoi/atof
		
		char *Tag = strtok(Serial_RxPacket, ",");//分割字符串，取出“，”前面内容
		
		if (strcmp(Tag, "key") == 0)			//判断是否相等（按键）
		{
			char *Name = strtok(NULL, ",");		//取第二段
			char *Action = strtok(NULL, ",");   //第三段
			
			//补光灯
			if (strcmp(Name, "OLED") == 0 && strcmp(Action, "up") == 0)
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				printf("OLED_ON\r\n");
				LED1_ON();
				LED2_ON();
			}
			else if (strcmp(Name, "OLED") == 0 && strcmp(Action, "down") == 0)
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				printf("LED_OFF\r\n");
				LED1_OFF();
				LED2_OFF();
			}
			
			//水泵
			else if (strcmp(Name, "BUMP") == 0 && strcmp(Action, "up") == 0)
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				printf("BUMP_ON\r\n");
				Bump_ON();
			}
			else if (strcmp(Name, "BUMP") == 0 && strcmp(Action, "down") == 0)
			{
				Auto_flag=0;
				MyRTC_ReadTime();
				manual_time=MyRTC_Time[4]*60+MyRTC_Time[5];
				printf("BUMP_OFF\r\n");
				Bump_OFF();
			}
			
			
			//温度
			else if (strcmp(Name, "TEMP") == 0 && strcmp(Action, "up") == 0)
			{
				printf("[display,0,0,TEMP:%03d,18]",temp);
				printf("[display,90,0,摄氏度]");
			}
			else if (strcmp(Name, "TEMP") == 0 && strcmp(Action, "down") == 0)
			{
				printf("[display,0,0,                 ]");
			}
			
			
			//土壤湿度
			else if (strcmp(Name, "HUMI") == 0 && strcmp(Action, "up") == 0)
			{
				printf("[display,0,30,HUMI:%.0f,18]",Soil_humi);
				printf("[display,80,30,/100]");
			}
			else if (strcmp(Name, "HUMI") == 0 && strcmp(Action, "down") == 0)
			{
				printf("[display,0,30,                 ]");
			}
			
			
			//光照强度
			else if (strcmp(Name, "LIGHT") == 0 && strcmp(Action, "up") == 0)
			{
				printf("[display,0,60,LIGHT:%.0f,18]",light);
				printf("[display,90,60,LX");
			}
			else if (strcmp(Name, "LIGHT") == 0 && strcmp(Action, "down") == 0)
			{
				printf("[display,0,60,                 ]");
			}
			
			
			//强转自动
			else if (strcmp(Name, "AUTO") == 0 && strcmp(Action, "up") == 0)
			{
				Auto_flag=1;
				printf("Auto_flag=1\r\n");
			}
			else if (strcmp(Name, "AUTO") == 0 && strcmp(Action, "down") == 0)
			{
				Auto_flag=0;
				printf("Auto_flag=0\r\n");
			}
			
		}
		else ;
		
	
		Serial_RxFlag = 0;
	}
}


