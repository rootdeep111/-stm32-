#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "DHT11.h"

/*DHT11初始化*/
void DHT11_Init(void)
{
	RCC_APB2PeriphClockCmd(DHT11_RCC, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode= GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin=  DHT11_GPIO_Pin;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	
	GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure); //配置数据传输线为推挽输出
	
	GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_Pin); // 拉高总线
	
	Delay_ms(1000);                                     //DHT11上电后要等待 1S 以越过不稳定状态在此期间不能发送任何指令
	
}



/*DHT11复位*/
void DHT11_Rst(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode= GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin=  DHT11_GPIO_Pin;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	
	GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure); 
	
	GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_Pin);
	Delay_ms(20);
	GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_Pin); //低电平延时25ms随后拉高数据线给出读取信号
	
	//Delay_us(85);//调试实验发现，如果给出读取信号之后没有立刻将数据线设置成输入模式，即交给DHT11。则可能会错过响应信号，经实验，这个极限时间是85us。
	//之前我把配置输入模式放在了下一个函数，这就导致运行时间过长，以至于错过了响应时间。
	
	GPIO_InitStructure.GPIO_Mode=  GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin=   DHT11_GPIO_Pin;
	GPIO_InitStructure.GPIO_Speed= GPIO_Speed_50MHz;
	GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure); //配置数据传输线为上拉输入，数据线交给DHT11
}


/*DHT11响应确认*/
uint8_t DHT11_Check(void)       
{
//	uint8_t count_L;
//	uint8_t count_H;
//	count_L=0;
//	count_H=0;
	
	DHT11_Rst();    //发出读取信号
	
	//Delay_us(20);//直接用delay等待响应
	
	while(GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_Pin));//等待响应————即等待数据线被从机拉低
	if(!GPIO_ReadInputDataBit(DHT11_GPIO_PORT,DHT11_GPIO_Pin))   //不计时了，拉低就说明有响应了
	{
		while(!GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_Pin));//低电平计时
//		{
//			count_L++;
//			if(count_L>250)											 //超时返回0退出
//			{
//				return 001;
//			}
//			Delay_us(1);
//		}
		while(GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_Pin));//高电平计时
//		{
//			count_H++;
//			if(count_H>250)											//超时返回0退出
//			{
//				return 002;
//			}
//			Delay_us(1);
//			
//		}
//     	if((count_L>=30)&&(count_H>=30))
//	   {
			return 1;                                                //正常返回1退出
//     }
		//return 1;
//	}
	}
	return 0;
	
}



/*接收一个bit*/
uint8_t	DHT11_Receive_Bit(void)
{
	uint8_t count=0;
	uint8_t count2=0;
	
	while(!GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_Pin))
	{
		Delay_us(1);
		count2++;
		if(count2>100)//防卡死计时
			return 0;
	};//等待低电平结束
	
	while(GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_Pin))   //高电平计时
	{
		count++;
		Delay_us(1);
	}
	if(count<25)
	{
		return 0;
	}
	else
		return 1;
	
}


/*接收一个字节*/
uint8_t	DHT11_Receive_Byte(void)
{
	uint8_t i,Data=0;
	
	for(i=0;i<8;i++)
	{
		Data<<=1;
		Data |=DHT11_Receive_Bit();
	}
	return Data;
}



/*接收一个数据包*/
uint8_t DHT11_Receive_Data(uint8_t* temp, uint8_t* temp2, uint8_t* humi ,uint8_t* humi2)
{
	uint8_t i;
	uint8_t buf[5];
	
	
	if(DHT11_Check())   								//先确认响应
	{
		for(i=0;i<5;i++)
		{
			buf[i]=DHT11_Receive_Byte();
		}
		if(buf[4]==(buf[3]+buf[2]+buf[1]+buf[0]))				//判断校验位
		{
			*(humi)=buf[0];
			*(humi2)=buf[1];
			*(temp)=buf[2];
			*(temp2)=buf[3];
			return 1;										//接收正常返回1
		}
		else
			return 0xFF;									//校验位异常返回0xFF
	}
		else 
			return 0x00;									//响应异常返回0x00

}


