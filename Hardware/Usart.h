#ifndef _USART_H_
#define _USART_H_

#include <stdio.h>
#include "stm32f10x.h"

#define PKT_MAX_PAYLOAD 32

typedef struct {
    uint8_t cmd;
    uint8_t len;
    uint8_t data[PKT_MAX_PAYLOAD];
} RxPacket_t;

void Usart1_Init(void);
void Usart1_SendByte(uint8_t Byte);
void Usart1_SendArray(uint8_t *Array, uint16_t Length);
void Usart1_SendString(char *String);
void Usart1_SendNum(uint32_t Number, uint8_t Length);
void WiFi_SendString(char *String);

// Legacy byte-based interface
uint8_t Usart1_GetRxFlag(void);
uint8_t Usart1_GetRxData(void);

// New packet-based interface
uint8_t Usart1_GetPacketFlag(void);
RxPacket_t Usart1_GetPacket(void);
void Usart1_SendPacket(uint8_t cmd, uint8_t *data, uint8_t len);

#endif
