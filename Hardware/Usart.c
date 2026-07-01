#include "stm32f10x.h"                  // Device header
#include "Usart.h"

#pragma import(__use_no_semihosting)   // 关闭ARM的半主机模式

#include <stdio.h>

struct __FILE
{
	int handle; /* Add whatever you need here */ 
};

FILE __stdout;
FILE __stdin;

int fputc(int ch, FILE *f) 
{
	Usart1_SendByte(ch);
	return ch;
}

void _sys_exit(int x) 
{
	x = x; /* endless loop */
}

// Legacy global variables
volatile char Rx_Data;
volatile uint8_t Rx_Flag;

// Packet parser internal states
typedef enum {
    STATE_IDLE = 0,
    STATE_HEADER2,
    STATE_CMD,
    STATE_LEN,
    STATE_DATA,
    STATE_CHECKSUM,
    STATE_TAIL
} ParseState_t;

static volatile ParseState_t s_parse_state = STATE_IDLE;
static RxPacket_t s_rx_packet;
static volatile uint8_t s_packet_ready = 0;
static uint8_t s_data_idx = 0;
static uint8_t s_checksum = 0;

void Usart1_Init()
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	// Tx GPIO Config
	GPIO_InitTypeDef	GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	// Rx GPIO Config
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);	
	
	USART_InitTypeDef	USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx|USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART1,&USART_InitStructure);
	
	USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);
	
	NVIC_InitTypeDef	NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(USART1,ENABLE);
}

void Usart1_SendByte(uint8_t Byte)
{
	USART_SendData(USART1,Byte);
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE) == RESET);
}

void Usart1_SendArray(uint8_t *Array,uint16_t Length)
{
	uint16_t i;
	for (i = 0; i < Length; i++)
	{
		Usart1_SendByte(Array[i]);
	}
}

void Usart1_SendString(char *String)
{
	uint8_t i;
	for(i = 0; String[i] != '\0';i++)
	{
		Usart1_SendByte(String[i]);
	}
}

// 通过WiFi发送字符串给客户端（服务器模式）
void WiFi_SendString(char *String)
{
	uint8_t len = 0;
	char cmd[30];
	
	// 计算字符串长度
	while(String[len] != '\0') len++;
	
	// 发送AT+CIPSEND命令
	sprintf(cmd, "AT+CIPSEND=0,%d\r\n", len);
	Usart1_SendString(cmd);
	
	// 等待>提示符（简单延时）
	{
		volatile uint32_t i;
		for(i = 0; i < 50000; i++);
	}
	
	// 发送实际数据
	Usart1_SendString(String);
}

// 数值转换
uint32_t Usart1_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

void Usart1_SendNum(uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		Usart1_SendByte(Number / Usart1_Pow(10, Length - i - 1) % 10 + '0');
	}
}

// Legacy byte-based retrieval
uint8_t Usart1_GetRxFlag()
{
	if (Rx_Flag == 1)
	{
		Rx_Flag = 0;
		return 1;
	}
	return 0;
}

uint8_t Usart1_GetRxData()
{
	return Rx_Data;
}

// New packet-based retrieval
uint8_t Usart1_GetPacketFlag(void)
{
    return s_packet_ready;
}

RxPacket_t Usart1_GetPacket(void)
{
    RxPacket_t pkt;
    USART_ITConfig(USART1, USART_IT_RXNE, DISABLE);
    pkt = s_rx_packet;
    s_packet_ready = 0;
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    return pkt;
}

void Usart1_SendPacket(uint8_t cmd, uint8_t *data, uint8_t len)
{
    uint8_t checksum = cmd + len;
    Usart1_SendByte(0xAA);
    Usart1_SendByte(0x55);
    Usart1_SendByte(cmd);
    Usart1_SendByte(len);
    for (uint8_t i = 0; i < len; i++)
    {
        Usart1_SendByte(data[i]);
        checksum += data[i];
    }
    Usart1_SendByte(checksum);
    Usart1_SendByte(0xFF);
}

void USART1_IRQHandler()
{
	if (USART_GetFlagStatus(USART1,USART_FLAG_RXNE) == SET)
	{
		uint8_t rx_byte = USART_ReceiveData(USART1);
		USART_ClearITPendingBit(USART1,USART_FLAG_RXNE);
        
        switch (s_parse_state)
        {
            case STATE_IDLE:
                if (rx_byte == 0xAA)
                {
                    s_parse_state = STATE_HEADER2;
                }
                else
                {
                    // Fallback to legacy single-character commands
                    if (rx_byte == '0' || rx_byte == '1' || rx_byte == '2' || rx_byte == '3' ||
                        rx_byte == '4' || rx_byte == '5' || rx_byte == '6' || rx_byte == '7' || 
                        rx_byte == '8' || rx_byte == '9' || rx_byte == '*' || rx_byte == '#' ||
                        rx_byte == 'M' || rx_byte == 'F' || rx_byte == 'A' || rx_byte == 'T' ||
                        rx_byte == 'S')
                    {
                        Rx_Data = rx_byte;
                        Rx_Flag = 1;
                    }
                }
                break;
                
            case STATE_HEADER2:
                if (rx_byte == 0x55)
                {
                    s_parse_state = STATE_CMD;
                }
                else
                {
                    s_parse_state = STATE_IDLE;
                }
                break;
                
            case STATE_CMD:
                s_rx_packet.cmd = rx_byte;
                s_checksum = rx_byte;
                s_parse_state = STATE_LEN;
                break;
                
            case STATE_LEN:
                if (rx_byte <= PKT_MAX_PAYLOAD)
                {
                    s_rx_packet.len = rx_byte;
                    s_checksum += rx_byte;
                    s_data_idx = 0;
                    if (s_rx_packet.len > 0)
                    {
                        s_parse_state = STATE_DATA;
                    }
                    else
                    {
                        s_parse_state = STATE_CHECKSUM;
                    }
                }
                else
                {
                    s_parse_state = STATE_IDLE;
                }
                break;
                
            case STATE_DATA:
                s_rx_packet.data[s_data_idx++] = rx_byte;
                s_checksum += rx_byte;
                if (s_data_idx >= s_rx_packet.len)
                {
                    s_parse_state = STATE_CHECKSUM;
                }
                break;
                
            case STATE_CHECKSUM:
                if (rx_byte == s_checksum)
                {
                    s_parse_state = STATE_TAIL;
                }
                else
                {
                    s_parse_state = STATE_IDLE;
                }
                break;
                
            case STATE_TAIL:
                if (rx_byte == 0xFF)
                {
                    s_packet_ready = 1;
                }
                s_parse_state = STATE_IDLE;
                break;
                
            default:
                s_parse_state = STATE_IDLE;
                break;
        }
	}
}
