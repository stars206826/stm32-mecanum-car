#include "stm32f10x.h"                  // Device header
#include "LED.h"
#include "Usart.h"
#include "Delay.h"

char dat1[]="AT+RST\r\n",\
	 dat2[]="AT+CWMODE=2\r\n",\
	 dat3[]="AT+CWSAP_DEF=\"小车-qmw\",\"12345678\",1,3\r\n",\
	 dat4[]="AT+CIPMUX=0\r\n",\
     dat5[]="AT+CIPSERVER=0\r\n",\
	 dat6[]="AT+CIPSTART=\"TCP\",\"192.168.4.2\",8080\r\n",\
	 dat7[]="AT+CIPMODE=1\r\n",\
     dat8[]="AT+CIPSEND\r\n",\
	 dat9[]="has been ready\r\n";

static uint8_t TCP_Connected = 0;  // 连接状态标志

void ESP8266_Init()
{
	Usart1_SendString(dat1);
	Delay_ms(300);
	Usart1_SendString(dat2);
	Delay_ms(50);
	Usart1_SendString(dat3);
	Delay_ms(50);
	Usart1_SendString(dat4);
	Delay_ms(50);
	Usart1_SendString(dat5);
	Delay_ms(50);
	
	TCP_Connected = 0;
	LED1_ON();
}

void ConnectTCP_Server()
{
	// 已连接则跳过
	if (TCP_Connected) return;
	
	Usart1_SendString(dat6);
	Delay_ms(200);
	Usart1_SendString(dat7);
	Delay_ms(50);
	Usart1_SendString(dat8);
	Delay_ms(50);
	Usart1_SendString(dat9);
	Delay_ms(50);
	
	TCP_Connected = 1;
}

// 断开连接时调用（可选）
void ESP8266_Disconnect()
{
	TCP_Connected = 0;
}

// 获取连接状态
uint8_t ESP8266_IsConnected()
{
	return TCP_Connected;
}
