//==============================================================================
//C文件
//与硬件无关的常用库函数
#include "swgPrt.h"

//==============================================================================
//内部符号预定义

//==============================================================================
//内部调用变量

//==============================================================================
//内部调用函数定义


//==============================================================================
//外部调用函数

//==============================================================================
//外部调用变量
void (*swgpPtb)(char c);	//通用，挂接指针后就用某个具体ptb
char (*swgpScb)(void);		//通用，挂接指针后就用某个具体gtb


//##############################################################################
//prt模块
//##############################################################################
//------------------------------------------------------------------------------
//------------------------------------------------------------------------------
void swgPtb(char c)			//输出一个字符
{
	(*swgpPtb)(c);
}


//------------------------------------------------------------------------------
void swgPtc(char c)			//输出一个字符
{
	if(c == '\n')			//如果是'n'先加一个'r'
	{
		(*swgpPtb)('\r');		
	}

	(*swgpPtb)(c);	
}

//------------------------------------------------------------------------------
void swgPts(char *str)
{
	char *p = str;
	
	while(*p)
	{
		(*swgpPtb)(*p);
		p++;
	}
}

//------------------------------------------------------------------------------
void swgPtn(char *str)
{
	char *p = str;
	
	while(*p)
	{
		swgPtc(*p);
		p++;
	}
}

char swgScb(void)				//扫描，非阻塞
{
	char dat;

	dat = (*swgpScb)();

	#if 0
	if(dat)
		swgPtb(dat);
	#endif
	
	return dat;
}

//------------------------------------------------------------------------------
char swgGtb(void)				//获取，阻塞，得有字符才返回
{
	char dat;

	while(1)
	{
		dat=swgScb();
		if(dat)
			return dat;
	}
}


//------------------------------------------------------------------------------
//读取一行的输入
/*标准终端设备中，特殊ASCII码定义，请勿修改*/
#define InBACKSP 	0x08      	//ASCII  <--  (退格键)
#define InDELETE 	0x7F       	//ASCII <DEL> (DEL 键)
#define InEOL 		'\r'     	//ASCII <CR>  (回车键)
#define InSKIP 		'\x1B'		//ESC //'\3'     	//ASCII control-C
#define InEOF 		'\x1A'    	//ASCII control-Z

#define OutDELETE 	"\x8 \x8" 	//VT100 backspace and clear
#define OutSKIP 	"^C\n"    	//^C and new line
#define OutEOF 		"^Z"      	//^Z and return EOF

#define EOF			(-1)
#define LINE_LENGTH	20

BOOLEAN swgGtn(void)			//结束后字符串在strIn中了，可用sscanf拆分
{
	static INT8U ptr=0;
	static char dat;

	swgBeginTask;

	while(1)
	{
		swgWait ( ((dat = swgScb()) != 0) );		//等待扫描一个有效字符
		
		#if 0
	    if(dat == InEOF && !ptr)            //==EOF==  Ctrl+Z 
	    {                                   //只有在未入其他字符时才有效
	        swgPtn(OutEOF);                 //终端显示EOF符
	        return false;                  	//返回 EOF（-1）
	    }
	    else if(dat == InSKIP)             	//==取消键 Ctrl+C ==
	    {
	        swgPtn(OutSKIP);               	//终端显示跳至下一行
	        //ptr = LINE_LENGTH + 1;    	//==0 结束符==
	        return true;
	    }
		else
		#endif
		
	    if(dat==InBACKSP)  					//==退格键==
	    {
	        if(ptr)                         //缓冲区有值
	        {
	            ptr--;                      //从缓冲区移除一个字符
	            swgPtn(OutDELETE);          	//同时显示也删掉一个字符
	        }
	    }
	    else if(dat == InEOL)        		//== '\r' 回车==，一行输入完毕
	    {				
			swgPtb('\r');
	        swgPtb(strIn[ptr++] = '\n');	//终端换行
	        strIn[ptr] = 0;              	//末尾添加结束符（NULL）
	        ptr = 0;                        //指针清空
	        return true;
	    }
	    else if(ptr < LINE_LENGTH)          //== 正常字符 ==
	    {
	        if(dat >= ' ')                  //删除 0x20以下字符
	        {
	            swgPtb(strIn[ptr++] = dat);	//存入缓冲区
	        }
	    }
	    else                                //缓冲区已满
	    {
	        swgPtb('\7');                	//== 0x07 蜂鸣符，PC回响一声
	    }
	}
	
	swgEndTask;

}

//------------------------------------------------------------------------------
void ptbX(char c) 		//用软串口输出一个字符
{
	INT8U i;

	swgEnterCrt;
	
	while (!IS_TXF);		//同步	
	TXF_OFF;				//清除先前的标志位
	//(1)至少多了一个bit,宁慢不快，主要是等待最后一位的问题，连续时一位也不会多

	//起始位
	while (!IS_TXF);		//同步
	TXP_LOW;
	TXF_OFF;				//清除标志位

	//8位数据
	for (i = 0; i < 8; i++)
	{
		while (!IS_TXF);	//同步

	#if 1
		if (c & BIT0)		//先传低位
			TXP_HIGH;		//不能加分号
		else
			TXP_LOW;		//不能加分号
	#endif
		
		c >>= 1;			//右移一位

		TXF_OFF;			//清除标志位
	}

	//终止位
	while (!IS_TXF);
	TXP_HIGH;				//结束位
	TXF_OFF;				//清除标志位

	//如果(1)处不等待，此处就要等待

	swgExitCrt;
}


//------------------------------------------------------------------------------
char gtbX(void)			//通过定时器得到一个字符
{
	static INT8U i=0;
	static INT8U c=0x00;
	static INT16U bkCnt;

	swgEnterCrt;			//进入临界区

	bkCnt = PT_CNT;
	while(((INT16U)(PT_CNT-bkCnt))<20);
	
	PT_CNT=0;				//定时器要先清零
	TXF_OFF;				//清除标志，等待第1位（低位）		

	c = 0;
	for (i = 0; i < 8; i++)
	{
		while (!IS_TXF);	//等待标志位
		TXF_OFF;

		c>>=1;
		if ((PT_PORT->IDR)&(PT_PIN))
			c|=BIT7;
	}
	while (!IS_TXF);		//等待标志位
	TXF_OFF;
	
	swgExitCrt; 			//退出临界区

	//swgPtbx(c);			//回传
	//ptb1(c);				//调试输出到串口1
	
	return c;
}

char scbX(void)
{	

	return 0;
}


void swgPrtwrg(INT8U x)
{
	while(1)
	{	
		swgPrt("wrg%d\n",x);
		swgDelay1ms(50);	
	}
}

void swgCalClk1(void)
{
	#if 0
	while (1)
	{
		//起始位
		while (!IS_TXF);	//同步
		TXF_OFF;			//清除标志位
		TXP_LOW;

		//起始位
		while (!IS_TXF);	//同步
		TXF_OFF;			//清除标志位
		TXP_HIGH;
	}
	#endif
}

void swgCalClk10(void)
{
	while(1)
	{
		ptbX(0x00);		//如果带校验的话正好10位，否则9位宽度		
	}
}

void swgTestSoftPrt(void)
{
	swgInitUartX();

	swgCalClk1();
	while (1)
	{
		LAMP_TOG;
		swgPtn("0123456789ABCDEF\n");
		swgDelay1ms(200);		
	}
}

//##############################################################################


//==============================================================================
//内部调用函数

//==============================================================================
//end of the file


//------------------------------------------------------------------------------  
#if 0
//重定向打印函数
int fputc(int ch, FILE *f) {
    // 等待直到USART1的发送数据寄存器空
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) {
        // 等待发送缓冲区为空
    }
    // 发送字符到USART1
    USART_SendData(USART1, (uint8_t)ch);
    return ch;  // 返回发送的字符
}

char str_test[100];
int x=sprintf(str_test,"hello%dhello",5);
swgPrt("x=%d\n",x);
printf("hello\n");
while(1);


#endif

