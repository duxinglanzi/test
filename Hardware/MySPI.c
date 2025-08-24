#include "stm32f10x.h"                  // Device header

/*封装置引脚高低电平的函数（无需在头文件中声明，属于私有函数）*/
//1、从机选择（输出引脚）
static void MySPI_W_CS(uint8_t BitValue)
{
    GPIO_WriteBit(GPIOA, GPIO_Pin_4, (BitAction)BitValue);
}       //写CS引脚的函数，BitValue为1时，CS引脚为高电平，BitValue为0时，CS引脚为低电平

//2、时钟引脚（输出引脚）
static void MySPI_W_SCK(uint8_t BitValue)
{
    GPIO_WriteBit(GPIOA, GPIO_Pin_5, (BitAction)BitValue);
}       //写SCK引脚的函数，BitValue为1时，SCK引脚为高电平，BitValue为0时，SCK引脚为低电平

//3、主输出从输入引脚（输出引脚）
static void MySPI_W_MOSI(uint8_t BitValue)
{
    GPIO_WriteBit(GPIOA, GPIO_Pin_7, (BitAction)BitValue);
}       //写MOSI引脚的函数，BitValue为1时，MOSI引脚为高电平，BitValue为0时，MOSI引脚为低电平

//4、主输入从输出引脚（输入引脚）
static uint8_t MySPI_R_MISO(void)
{
    return GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6);
}       //读MISO引脚的函数，返回值为1时，MISO引脚为高电平，返回值为0时，MISO引脚为低电平

/*static 的作用是：告诉编译器，这个函数只在当前这个 .c 文件中有效，文件外部是“看不见”它的。这就像是后厨的工具绝对不允许拿到大堂来一样，它能：
避免命名冲突：你可以在其他 .c 文件里定义一个同名 static 函数而不会产生链接错误。
强制封装：从语法层面保证了这个函数不会被外部文件意外调用。*/
//以下函数属于外部可调用函数，不加static关键字，因为它们需要被其他文件调用
/*初始化函数*/
void MySPI_Init(void)
{
    //初始化SPI通信引脚
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//开启GPIOA的时钟
    GPIO_InitTypeDef GPIO_InitStructure;
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; //PA4,PA5,PA7配置为推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_7;
 	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;   //PA6配置为上拉输入
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    //置初始化引脚之后的默认电平
    MySPI_W_CS(1);      //CS引脚为高电平，默认不选中从机
    MySPI_W_SCK(0);     //SCK引脚为低电平，SPI模式0,CPOL=0,CPHA=0

}

/*SPI的三个时序基本单元*/
//1、起始信号(直接置CS低电平)
void MySPI_Start(void)
{
    MySPI_W_CS(0);
}

//2、结束信号(直接置CS高电平)
void MySPI_Stop(void)
{
    MySPI_W_CS(1);
}

//核心部分
//3、交换一个字节(W25Q64芯片支持SPI模式0、模式3，一般选模式0)
uint8_t MySPI_SwapByte(uint8_t ByteSend)
{
	uint8_t i, ByteReceive = 0x00;

    for (i=0;i<8;i++)       //读取数据用&，写入用|操作，是底层编程中非常高效的技巧
    {
        //实现时序（软件SPI中直接当先CS下降沿，再移出数据，再SCK上升沿，再移入数据，再SCK下降沿，移出数据）
        MySPI_W_MOSI(ByteSend&(0x80>>i));//依次把指定位放到MOSI上，此函数非0即1，所以ByteSend&(0x80>>i)为1时，MOSI引脚为高电平，ByteSend&(0x80>>i)为0时，MOSI引脚为低电平
        MySPI_W_SCK(1);//SCK置高电平，产生上升沿，读取MISO的数据位
        if (MySPI_R_MISO()==1)//读取MISO的数据位,若为1，则ByteReceive的对应位也置1（从而依次将指定位存在ByteReceive中）
        {
            ByteReceive |= (0x80>>i);
        }
        MySPI_W_SCK(0);//SCK置低电平，产生下降沿，可结束或继续交换
    }       // (0x80 >> i) 是一个“动态位掩码”，它的作用是每次循环都定位到一个不同的数据位。
            //
            // 1. 初始掩码: 0x80 就是二进制的 1000 0000。
            // 2. 动态移动: 随着循环变量 i 从 0 增加到 7, 这个唯一的 '1' 会不断向右移动。
            //    - 当 i=0, 掩码是 1000 0000 (定位最高位 bit 7)
            //    - 当 i=1, 掩码是 0100 0000 (定位 bit 6)
            //    - ...
            //    - 当 i=7, 掩码是 0000 0001 (定位最低位 bit 0)
            //
            // 3. 双重用途:
            //    - 配合 `&` 操作: `ByteSend & 掩码` 可以“提取”出 ByteSend 中对应位的值，用于发送。
            //    - 配合 `|` 操作: `ByteReceive | 掩码` 可以在 ByteReceive 的对应位上“写入”一个 '1'，用于接收。

    return ByteReceive;
}

/*另一种交换字节的方法（不用掩码）*/
// 前一种方法是数据不动，用一个移动的“筛子”（掩码）去定位每一位。
// 这种方法是“筛子”（掩码0x80）不动，始终只看最高位，然后移动数据本身。
// 两种方法最终效果完全一样，可以根据个人喜好选择。
// uint8_t MySPI_SwapByte(uint8_t ByteSend) 
// {
// 	uint8_t i;

// 	for (i = 0; i < 8; i++)
// 	{
// 		// 1. 发送：用固定的掩码 0x80 提取 ByteSend 当前的最高位，并发送出去
// 		MySPI_W_MOSI(ByteSend & 0x80);

// 		// 2. 准备下一次发送：将 ByteSend 左移一位。
// 		//    这样，下一次循环时，原本的次高位就会被移到最高位，等待发送;最低位置0。
// 		ByteSend <<= 1;

// 		// 3. 时钟上升沿：拉高时钟，数据交换在这一刻发生
// 		MySPI_W_SCK(1);
		
// 		// 4. 接收：在时钟高电平期间，读取 MISO 线上的数据
// 		if (MySPI_R_MISO() == 1)
// 		{
// 			// 5. 组装接收数据：如果读到1，就把它加到 ByteSend 的最低位。
// 			//    因为 ByteSend 刚刚左移过，最低位一定是0，所以用'|'或操作可以安全地将该位置1。
// 			//    随着循环，接收到的位会依次从最低位被“推入”，并随着下一次左移，逐渐移动到高位。
// 			ByteSend |= 0x01;
// 		}

// 		// 6. 时钟下降沿：拉低时钟，为发送下一位做准备
// 		MySPI_W_SCK(0);
// 	}
// 	// 循环结束后，ByteSend 中保存的就是从MISO接收到的完整字节
// 	return ByteSend;
// }
