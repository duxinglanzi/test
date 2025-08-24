#ifndef __MYSPI_H
#define __MYSPI_H

//封装、接口干净、降低耦合
void MySPI_Init(void);
void MySPI_Start(void);
void MySPI_Stop(void);
uint8_t MySPI_SwapByte(uint8_t ByteSend);

#endif
