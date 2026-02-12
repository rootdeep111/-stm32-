#ifndef __GY30_H
#define __GY30_H

//1~65536 lx

#define   Power_On  0x01
#define	  Continuously_H_Resolution_Mode  0X10  //以1LX分辨率开始测量。测量时间一般为120ms(手册推荐使用该命令)

#define   SlaveAddress   0x46 //定义器件在IIC总线中的从地址,根据ALT  ADDRESS地址引脚不同修改
                              //ALT  ADDRESS引脚接地时地址为0x46，接电源时地址为0xB8

/*引脚重定义*/
#define RCC_GY30         RCC_APB2Periph_GPIOC
#define PORT_GY30        GPIOC
#define GPIO_SDA         GPIO_Pin_15
#define GPIO_SCL         GPIO_Pin_14

//设置SDA输出模式
#define SDA_OUT()  {        \
					GPIO_InitTypeDef  GPIO_InitStructure; \
					GPIO_InitStructure.GPIO_Pin = GPIO_SDA; \
					GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; \
					GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; \
					GPIO_Init(PORT_GY30, &GPIO_InitStructure); \
					}
//设置SDA输入模式
#define SDA_IN()    {        \
					GPIO_InitTypeDef  GPIO_InitStructure; \
					GPIO_InitStructure.GPIO_Pin = GPIO_SDA; \
					GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; \
					GPIO_Init(PORT_GY30, &GPIO_InitStructure); \
					}

//获取SDA引脚的电平变化
#define SDA_GET()       GPIO_ReadInputDataBit(PORT_GY30, GPIO_SDA)
//SDA与SCL输出
#define SDA(x)          GPIO_WriteBit(PORT_GY30, GPIO_SDA, (x?Bit_SET:Bit_RESET) )//三目运算符
#define SCL(x)          GPIO_WriteBit(PORT_GY30, GPIO_SCL, (x?Bit_SET:Bit_RESET) )


/*函数定义*/
void GY30_GPIO_Init(void);
void IIC_Start(void);
void IIC_Stop(void);
void IIC_Send_Ack(unsigned char ack);
unsigned char I2C_WaitAck(void);
void Send_Byte(uint8_t dat);
unsigned char Read_Byte(void);

char Single_Write_BH1750(uint8_t REG_Address);
float Multiple_read_BH1750(void);	
void GY30_Init(void);
					
#endif

