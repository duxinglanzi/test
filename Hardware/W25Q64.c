#include "stm32f10x.h"                  // Device header
#include "MySPI.h"                      //包含底层SPI的初始化函数
#include "W25Q64_Ins.h"                 //包含W25Q64的指令集宏定义

/*作为SPI上层的W25Q64模块*/

//页地址从xxxx00到xxxxFF，最后两个十六进制数是页内地址，前四位是页地址，

//事前等待必须写在写入和读写操作里，因为写入和读写操作需要等待BUSY为0，效率更高，
//事后等待则不用，只需要写在写入操作里，

/*写使能函数*/
void W25Q64_WriteEnable(void)
{
    //1、开始传输
    MySPI_Start();
    //2、交换发送一个字节（芯片规定SPI起始后第一个字节都是指令码）
    MySPI_SwapByte(W25Q64_WRITE_ENABLE);    //交换发送写使能的指令（这一步主要是发送数据，而不是接收）
    //3、结束传输
    MySPI_Stop();
}

//连续读出状态寄存器，实现等待BUSY的功能
//主要是用来判断芯片是不是忙状态（读取寄存器最低位BUSY，1指芯片在忙，0指芯片空闲）
/*等待BUSY为0函数*/
void W25Q64_WaitBusy(void)
{
    uint32_t TimeOut;
    //1、开始传输
    MySPI_Start();
    //2、发送指令
    MySPI_SwapByte(W25Q64_READ_STATUS_REGISTER_1);
    TimeOut=100000;
    while((MySPI_SwapByte(W25Q64_DUMMY_BYTE)&0x01)==0x01)  //返回值是状态寄存器1，用掩码取出最低位
    {
        TimeOut--;
        if (TimeOut==0)
        {
            break;
        }
    }
    //BUSY=1时进入while死循环，继续等待
    //3、结束传输
    MySPI_Stop();
}

/*写状态寄存器函数*/
void W25Q64_WriteSR(uint8_t sr)
{
    W25Q64_WriteEnable();
    MySPI_Start();
    MySPI_SwapByte(W25Q64_WRITE_STATUS_REGISTER);
    MySPI_SwapByte(sr);
    MySPI_Stop();
	W25Q64_WaitBusy();
}

/*W25Q64芯片初始化*/
void W25Q64_Init(void)
{
    //先把底层SPI初始化好，上层才能正常工作
    MySPI_Init();
	//解除软件写保护，确保芯片处于可写入状态
	W25Q64_WriteSR(0x00);
}

//开始实现业务代码，即拼接完整时序（需参考手册）
/*先使用SPI读取ID号，以此验证底层SPI协议是否有问题*/
//读取ID号分为厂商ID和设备ID
void W25Q64_ReadID(uint8_t *MID,uint16_t*DID)    //通过指针实现两个返回值
{   //有两个输出参数，一个输出8位的厂商ID，一个输出16位的设备ID
    //1、开始传输
    MySPI_Start();
    //2、先交换发送一个字节0x9F，发送读ID号指令（返回值是交换接收的，此时返回值无意义，所以无需接收）
    MySPI_SwapByte(W25Q64_JEDEC_ID);   //抛玉引砖（JEDEC_ID代表读ID号的指令）
    //3、从机开始交换发送ID号
    * MID=MySPI_SwapByte(W25Q64_DUMMY_BYTE);   //抛砖引玉（FF仅仅只是为了规范，其实发送的数据随意，重要的是接收交换来的数据）
    * DID=MySPI_SwapByte(W25Q64_DUMMY_BYTE);   //把读取到的厂商ID和设备ID高8位分别存入MID和DID指向的变量中
    * DID<<=8;   //把先读取到的设备ID高8位左移8位，为低8位腾出空间
    * DID|=MySPI_SwapByte(W25Q64_DUMMY_BYTE);   //把后读取到的设备ID低8位DID指向的变量中（注意要使用或等于操作才行）
    //注意：虽然这里连续调用了两个一样的函数，但是由于通信是有时序的，不同时间调用，其意义不同
    //4、结束传输
    MySPI_Stop();
}

/*读取状态寄存器函数*/
uint8_t W25Q64_ReadSR(void)
{
	uint8_t byte;
	MySPI_Start();
	MySPI_SwapByte(W25Q64_READ_STATUS_REGISTER_1);
	byte = MySPI_SwapByte(W25Q64_DUMMY_BYTE);
	MySPI_Stop();
	return byte;
}

/*页编程函数*/
//页编程是写入数据的最小单位，页大小为256字节，一次写入数据的范围是0~256字节，所以Count定义为16位的
//页编程函数需要等待BUSY为0，所以需要先调用W25Q64_WaitBusy()函数
//页编程函数需要写使能，所以需要先调用W25Q64_WriteEnable()函数
//页编程函数需要指定地址和数据，所以需要传入地址和数据
//页编程函数需要指定数据长度，所以需要传入数据长度
void W25Q64_PageProgram(uint32_t Address,uint8_t *DataArray,uint16_t Count)
{
	W25Q64_WriteEnable();
	
    uint16_t i;
    //1、开始传输
    MySPI_Start();
    //2、发送指令
    MySPI_SwapByte(W25Q64_PAGE_PROGRAM);
    //3、发送地址（高位先行）
    MySPI_SwapByte(Address>>16);//二进制右移16位剩下最高位字节（十六进制里移4位，如0x123456>>0x12）
    MySPI_SwapByte(Address>>8);//交换字节函数只能接收8位数据，高位舍弃实际发送中间的字节
    MySPI_SwapByte(Address);//发送最低8位
    //C语言中类型截断是把大整数类型赋值或传递给小整数类型，规则：只保留低位，丢弃所有高位
    //4、发送要写入的数据
    for (i=0;i<Count;i++)
    {
        MySPI_SwapByte(DataArray[i]);
    }
    //5、结束传输
    MySPI_Stop();
	
	W25Q64_WaitBusy();
}

/*扇区擦除函数*/
//写之前先先擦除扇区（每个扇区的地址都是从xxx000到xxxFFF）
//W25Q64_SectorErase(0x000000);//表示第0个地址，最好还是将其对齐扇区的起始地址（只要最后三位地址是000，他就一定是扇区起始地址）
//上式后三位是扇区内的地址，他们都是在一个扇区内的，所以后三位无论如何变化，擦除的都是同一个扇区
//但一般指定扇区起始地址，意义更明确
void W25Q64_SectorErase(uint32_t Address)
{
	W25Q64_WriteEnable();
	
    MySPI_Start();
    MySPI_SwapByte(W25Q64_SECTOR_ERASE_4KB);
    MySPI_SwapByte(Address>>16);
    MySPI_SwapByte(Address>>8);
    MySPI_SwapByte(Address);
    MySPI_Stop();
	
	W25Q64_WaitBusy();
}

/*读取数据函数*/
//读取没有256字节限制，可以跨页，可以一直连续读,所以Count定义为32位的
void W25Q64_ReadData(uint32_t Address,uint8_t *DataArray,uint32_t Count)
{
    uint32_t i;
    //1、开始传输
    MySPI_Start();
    //2、发送指令
    MySPI_SwapByte(W25Q64_READ_DATA);
    //3、发送地址（高位先行）
    MySPI_SwapByte(Address>>16);
    MySPI_SwapByte(Address>>8);
    MySPI_SwapByte(Address);
    //4、开始交换接收需要读取的数据(存储芯片内部地址指针自动自增，依次返回指定地址开始，往后线性区域地址下的数据)
    for (i=0;i<Count;i++)
    {
        DataArray[i]=MySPI_SwapByte(W25Q64_DUMMY_BYTE);
    }
    //5、结束传输
    MySPI_Stop();
}
