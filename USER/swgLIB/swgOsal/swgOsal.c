#include "swgOsal.h"
#include "swgMcu.h"

INTU 	cntIntDis=0;		//中断信号量
INT8U 	fSwgFlags[128]={0};	//先用这个做标志位，以后用位操作
INT8U 	fStopAll=0;			//系统停止标志，非常重要
char 	str[100];			//print缓存
char 	strIn[100];			//print缓存
INT8U 	bDat;				//通用的字节临时变量，不要在中断里用
INT16U 	wDat;				//通用的字临时变量，不要在中断里用

#if USE_LONG1MS
INTU swg1msLong=0;			//32位1ms计数器
INTU swgSysTime=0;			//可同步的系统时间，即，从系统启动后，运行的时间
#endif


//------------------------------------------------------------------------------
void swgInitSys()
{
	//swgInitCpuClk();
	swgInitLamp();
	swgInitDebug(); 	
	//swgInitUart1();
	//swgInitOsalClk();
}

//------------------------------------------------------------------------------
void swgStartOS(void)					//不再返回
{
	#if SHOWLOAD						//显示cpu负载情况与否
	static INT16U cntFree=0;			//空闲签到计数
	#endif
	
	static INT16U bk1ms=0;	

	static INT16U swg1ms10 = 0;
	static INT16U swg1ms50 = 0;
	static INT16U swg1ms100 = 0;
	static INT16U swg1ms500 = 0;	
	static INT16U swg1s = 0;	
	static INT16U swg10s = 0;	
	
	//系统开始
	swgInitOsalClk();

	//初始化时钟
	swg1ms = 0;	

	#if USE_LONG1MS
	swg1msLong = 0;
	#endif
	
	while (1)	
	{			
		if(swgNow1ms(bk1ms)==0)	
			continue;

		#if USE_LONG1MS
		if(swg1ms<bk1ms)				//溢出了
			swg1msLong+=0x10000;
		#endif		

		//绝对时间片对齐的。至少增加了1ms，负载重极端的情况可能远大于1ms
		//硬件CNT的好处体现在此。若中断方式，万一耗时应用中关了中断，1ms就会少几个
		bk1ms = swg1ms;
		
		#if SHOWLOAD	//负载重的情况下可以放到10ms中处理
		cntFree++;	//根据1ms是否漏掉来检测是否过载
		#endif

		swg1msProc();
		
		//bk方式，不会有任何累积误差
		if(swgNow1ms(swg1ms10)>=10){
			swg1ms10 += swgDelta1ms(10);
			swg10msProc();
		}
		if(swgNow1ms(swg1ms50)>=50){
			swg1ms50 += swgDelta1ms(50);

			swg50msProc();
		}	
		
		#if 1
		if(swgNow1ms(swg1ms100)>=100){
			swg1ms100 += swgDelta1ms(100);
			LAMP_TOG;
		
			swg100msProc();
			//swgActUnit();
		}
		
		if(swgNow1ms(swg1ms500)>=500)
		{
			swg1ms500 += swgDelta1ms(500);
			//swgPtn("500ms\n");

			
		}
		
		if(swgNow1ms(swg1s)>=1000)
		{
			swg1s += swgDelta1ms(1000);
		
			#if SHOWLOAD
			//根据情况可以显示CPU过载情况
			if(cntFree<=998)	//按理说应该是1000，否则就过载了（某函数执行超过了1ms）
				swgPrt("#####CPU LOAD>%d\n",1000-cntFree);	
			cntFree = 1;	//=0?
			#endif
			
			swg1sProc();
			
			if(((swg10s++)%10)==0){
				swg10sProc();
				//swgPrt("swg1s%d\n",swg10s);
				}
		}	

		if(swg1s%2000==0){
			
			}
		
	if(swgIsFlag(BIND_RESET)){
		swgClrFlag(BIND_RESET);
		break;
		}
	#endif

	}		
}

//------------------------------------------------------------------------------
BOOLEAN swgWaitXms(INT16U tms)
{
	static INT16U tmrDelay[MAX_PARALTASK]={0};

	swgBeginMultInTask;

	tmrDelay[curTaskNo]=swg1ms;
	swgWaitMultIn((swgNow1ms(tmrDelay[curTaskNo]))>=tms);

	swgEndMultInTask;
}

//------------------------------------------------------------------------------
INT8U fOnTask[MAX_PARALTASK]={0};
INT8U curTaskNo = 0;
INT8U appTaskNo(void)
{
	INT8U i;

	//轮询调度，找到第一个要执行的任务
	for(i=1;i<MAX_PARALTASK;i++)
	{
		if(fOnTask[i]==0)
		{
			//swgPrt("%d\n",i);
			fOnTask[i] = 1;
			return i;
		}
	}

	while(1)
	{
		swgPrt("wrg task no!\n");
		LAMP_TOG;
		swgDelay1ms(30);
	}

	return 0;
}

INT16U swgGetMyID(void)
{
	INT16U ret;

	ret = *((INT8U *)0x08001FFC);
	ret <<= 8;
	ret +=  *((INT8U *)0x08001FFD);

	return ret;
}

INT16U swgGetMyType(void)
{
	INT16U ret;

	ret = *((INT8U *)0x08001FFE);
	ret <<= 8;
	ret +=  *((INT8U *)0x08001FFF);

	return ret;
}

void ShowMyID()
{
	//0x1FFF F7E8

	INT8U *pID = (INT8U *)(0x1FFFF7E8);
	INT8U i;

	str[0] = 0;

	sprintf(str,"%04X-%d: ",swgGetMyType(),swgGetMyID ());
	for(i=0;i<12;i++)
		sprintf((char *)(str+strlen(str)),"%02X",*(pID+i));
	sprintf((char *)(str+strlen(str)),"\n");

	swgPtn(str);

	#if 0
	pID=(INT8U *)0x08001FF8;
	for(i=0;i<8;i++)
	{
		prt("%x ",*(pID+i));
	}
	prt("\n");
	#endif
}



