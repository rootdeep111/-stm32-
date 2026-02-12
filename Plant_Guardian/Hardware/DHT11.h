#ifndef __DHT11_H
#define __DHT11_H

#define DHT11_GPIO_PORT    GPIOA        //重定义数据线引脚
#define DHT11_GPIO_Pin     GPIO_Pin_11
#define DHT11_RCC          RCC_APB2Periph_GPIOA

void DHT11_Rst(void);
void DHT11_Init(void);
uint8_t DHT11_Check(void);
uint8_t	DHT11_Receive_Bit(void);
uint8_t	DHT11_Receive_Byte(void);
uint8_t DHT11_Receive_Data(uint8_t* temp, uint8_t* humi ,uint8_t* temp2, uint8_t* humi2);

#endif

