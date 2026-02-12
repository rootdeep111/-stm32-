#include "stm32f10x.h"                  // Device header
#include "AD.h"
#include "Delay.h"

uint32_t SoilValue;
float Voltage;

void Soil_Init(void)
{
AD_Init();
}

uint32_t Soil_Average(uint8_t samples)
{
	for(int i = 0; i < samples; i++)
	{
	SoilValue += AD_GetValue();
	}
	SoilValue = SoilValue/samples;
	return SoilValue;
}

float Soil_humidity(void)
{
	Voltage = (4096-(float)Soil_Average(100))/4096*150 ;
	Delay_ms(500);
	return Voltage;
	
}
	


