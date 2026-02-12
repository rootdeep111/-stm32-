#include "stm32f10x.h"                  // Device header
#include "GY30.h"
#include "Delay.h"

/*引脚初始化*/
void GY30_GPIO_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_GY30, ENABLE);
	
/*初始化GY30：执行RCC_BackupResetCmd(ENABLE) → 复位备份域！
  结果：RTC的配置（时钟源、计数器、BKP标志位）全被清空 → RTC找不到时钟源，停止走时*/
//	  RCC_BackupResetCmd(ENABLE);
//    RCC_BackupResetCmd(DISABLE);
//    RCC->BDCR &= ~RCC_BDCR_LSEON; // 确保 LSE 关闭
	
	GPIO_InitTypeDef  GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Pin = GPIO_SDA|GPIO_SCL;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(PORT_GY30, &GPIO_InitStructure);
	
	GPIO_SetBits(PORT_GY30, GPIO_SDA|GPIO_SCL);
}

void IIC_Start(void)
{
        SDA_OUT();
        
        SDA(1);		//先提前拉高SDA
        Delay_us(2);
        SCL(1);		//拉高SCL
        Delay_us(2);
        
        SDA(0);     //拉低SDA，产生下降沿
        Delay_us(2);
        SCL(0);		//重新拉低SCL
        Delay_us(2);
                       
}

void IIC_Stop(void)
{
        SDA_OUT();
        SCL(0);		//重新拉低SCL
        SDA(0);		//先提前拉低SDA
        
        SCL(1);		//拉高SCL
        Delay_us(2);
		SDA(1);		//拉高SDA，产生上升沿
        Delay_us(2);
        
}

void IIC_Send_Ack(unsigned char ack)
{
        SDA_OUT();
        SCL(0);
        SDA(0);
        Delay_us(2);
        if(!ack) SDA(0);
        else     SDA(1);
        SCL(1);
        Delay_us(2);
        SCL(0);
        SDA(1);		 // 关键：释放 SDA 总线
}

 // 函 数 说 明：等待从机应答
 // 函 数 返 回：0有应答  1超时无应答
unsigned char I2C_WaitAck(void)
{
        
	char ack = 0;
	unsigned char ack_flag = 100;
	SCL(0);
	SDA(1);
	SDA_IN();
	Delay_us(2);
	SCL(1);
    Delay_us(2);

	while( (SDA_GET()==1) && ( ack_flag ) )
	{
			ack_flag--;
			Delay_us(5);
	}
	
	if( ack_flag <= 0 )
	{
			IIC_Stop();
			return 1;
	}
	else
	{
			SCL(0);
			SDA_OUT();
	}
	return ack;
}

void Send_Byte(uint8_t dat)
{
	int i = 0;
	SDA_OUT();
	SCL(0);//拉低时钟开始数据传输
	
	for( i = 0; i < 8; i++ )
	{
		SDA( dat & 0x80 );
		Delay_us(2);
		SCL(1);
		Delay_us(5);
		SCL(0);
		Delay_us(5);
		dat<<=1;
	}        
}

unsigned char Read_Byte(void)
{
	unsigned char i,receive=0;
	SDA_IN();//SDA设置为输入
    for(i=0;i<8;i++ )
	{
		SCL(0);
		Delay_us(2);
		SCL(1);
		Delay_us(2);
		receive<<=1;
		if( SDA_GET() )
		{        
			receive|=1;   
		}
		Delay_us(2); 
    }                                         
	SCL(0); 
	return receive;
}

//函 数 说 明：向BH1750写入命令
//函 数 形 参：REG_Address=写入的命令
//函 数 返 回：0写入成功  1=器件地址错误（识别不到模块） 2=命令错误
char Single_Write_BH1750(uint8_t REG_Address)
{
    IIC_Start();                        //起始信号
    Send_Byte(SlaveAddress);            //发送设备地址+写信号
    if( I2C_WaitAck() != 0 )return 1;
    Send_Byte(REG_Address);             //内部寄存器地址
    if( I2C_WaitAck() != 0 )return 2;
    IIC_Stop();                         //发送停止信号
    return 0;
} 


//函 数 说 明：读取BH1750内部数据
//函 数 返 回：光照度 单位:lx
float Multiple_read_BH1750(void)
{     
   uint16_t dis_data=0;
   uint8_t dat_buff[2];        
    
   IIC_Start();                            //起始信号
   Send_Byte(SlaveAddress+1);              //发送设备地址+读信号
   I2C_WaitAck();
        
   dat_buff[0] = Read_Byte();              //读取高8位
   IIC_Send_Ack(0);                        //回应ACK
   dat_buff[1] = Read_Byte();              //读取低8位
   IIC_Send_Ack(1);                        //回应NOACK
   IIC_Stop();                             //停止信号
    
   //合成数据，即光照数据
   dis_data=( dat_buff[0] << 8 ) + dat_buff[1];             
   return ((float)dis_data/1.2f);
}

// 函 数 说 明：初始化BH1750
void GY30_Init(void)
{
   GY30_GPIO_Init(); 
   Single_Write_BH1750(Power_On);//上电  Power On（0x01）：启动模块，让其等待测量命令
}




