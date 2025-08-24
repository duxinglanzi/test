#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "W25Q64.h"

//Flash掉电不丢失数据

uint8_t MID;		//用于接收厂商ID和设备ID号
uint16_t DID;

uint8_t ArrayWrite[]={0x01,0x02,0x03,0x04};	//定义写入的数组(测试用)
uint8_t ArrayRead[4];	//定义读取的数组(测试用)

int main(void)
{
	/*硬件初始化*/
	OLED_Init();		//OLED初始化
	W25Q64_Init();		//W25Q64初始化

	/*显示初始化*/
	OLED_ShowString(1,1,"MID:   DID:   ");	//显示厂商ID和设备ID
	OLED_ShowString(2,1,"W:");	//显示写入数据
	OLED_ShowString(3,1,"R:");	//显示读取数据

	/*获取ID号*/
	W25Q64_ReadID(&MID,&DID);	//取地址将数据传入函数中，函数里将数据存入指针指向的变量中

	/*OLED显示ID号*/
	OLED_ShowHexNum(1,5,MID,2);	//显示厂商ID
	OLED_ShowHexNum(1,12,DID,4);	//显示设备ID

	/*写入测试*/
	W25Q64_SectorErase(0x000000);
	W25Q64_PageProgram(0x000000,ArrayWrite,4);
	
	W25Q64_ReadData(0x000000,ArrayRead,4);

	/*OLED显示接收和发送数据*/
	OLED_ShowHexNum(2,3,ArrayWrite[0],2);
	OLED_ShowHexNum(2,6,ArrayWrite[1],2);
	OLED_ShowHexNum(2,9,ArrayWrite[2],2);
	OLED_ShowHexNum(2,12,ArrayWrite[3],2);
	OLED_ShowHexNum(3,3,ArrayRead[0],2);
	OLED_ShowHexNum(3,6,ArrayRead[1],2);
	OLED_ShowHexNum(3,9,ArrayRead[2],2);
	OLED_ShowHexNum(3,12,ArrayRead[3],2);




//fjuqinf
	while (1)
	{
		
	}
}
