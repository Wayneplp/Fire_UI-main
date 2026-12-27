#ifndef _swgOsalNew_H
#define _swgOsalNew_H

#include "swgGlobals.h"
//##############################################################################
//此系统为上海大学高守玮老师编写的swgOS操作系统，只在课题组内部使用，不得外传
//##############################################################################


#if 1
//##############################################################################
//定义最多的多任务总数
//##############################################################################
#define MAX_PARALTASK	50
//##############################################################################


#if 1	//编译时检测宏定义变量具体数值错误用的
#define _STR(s)     #s
#define STR(s)      _STR(s)         	//转换宏
//#error STR(KEY_NUM0)					//用error显示当前变量数值	
#endif

//==============================================================================
//外部频繁使用的系统变量
extern INTU 	cntIntDis;				//中断信号量
extern INT8U 	fStopAll;				//任务停止标志
extern char 	chr;					//一个字符
extern char 	str[];					//prt用str
extern char 	strIn[];				//gtn用str
extern INT8U 	bDat;					//一个字节
extern INT16U 	wDat;					//一个字
extern INT8U 	fSwgFlags[128];			//标志位					0表示阻塞，1表示就绪

#if USE_LONG1MS
extern INT32U swg1msLong;				//32位的系统时钟，每ms更新一次
extern INT32U swgSysTime;				//可同步的系统时间，即，从系统启动后，运行的时间
#endif

#define swg1ms			(TIM4->CNT)

//==============================================================================
//外部频繁使用的宏定义和函数
//==============================================================================
extern INTU stInt;
#define swgEnInt	{__ASM volatile("cpsie i");cntIntDis=0;}			//使能中断,cntIntDis表示中断被禁止的次数
#define swgDisInt	{__ASM volatile("cpsid i");cntIntDis=1;} 			//禁止中断,cntIntDis表示中断被禁止的次数

#define swgEnterCrt	{__ASM volatile("cpsid i");cntIntDis++;}			//进入临界区
//#define swgExitCrt	{if((--cntIntDis)==0) __ASM volatile("cpsie i");}	//退出临界区，根据先前情况决定是否要打开中断
#define swgExitCrt	{if((--cntIntDis)==0) {__asm volatile("cpsie i");__asm volatile("nop");}}	//?????nop??????2024.9.9


#define swgSetFlag(x)		{fSwgFlags[x] = 1;}
#define swgClrFlag(x)		{fSwgFlags[x] = 0;}
#define swgIsFlag(x)		(fSwgFlags[x])
//受fStopAll控制的wait flag
#define swgWaitFlag(x)		{{if(fStopAll) {st=0; return true;} } swgWait(swgIsFlag(x));swgClrFlag(x);}		//这里fStopALL用于任务停止，一旦设置为1，所有等待的任务的状态都被设置为初始状态0
//不受fStopAll控制的wait flag，一般用于后台驻留线程。如后台串口命令线程等等，发ESC键就相当于fStopAll
#define swgWaitFlagX(x)		{swgWait(swgIsFlag(x));swgClrFlag(x);}

#define swgDelayXms(x) 		{swgWait(swgWaitXms(x))}


#if 0
//按道理F2XX的120MHz应该是这个,后续有时间找原因 2024.05.10
#define swgNow1ms(x)		(((INT16U)(swg1ms-x))>>1)			//这样最大不超过32768ms也就是32s
#define swgDelta1ms(x)	(((INT16U)(x))<<1)
#else
//实际情况是这个，估计因为PCLK2为60M
#define swgNow1ms(x)		((INT16U)(swg1ms-x))			//这样最大不超过65535ms也就是65s
#define swgDelta1ms(x)		((INT16U)(x))
#endif


#if USE_LONG1MS
#define swgNowSysHour		((swg1msLong-swgSysTime)/3600000)			//时	
#define swgNowSysMinute		((swg1msLong-swgSysTime)/60000)				//分
#define swgNowSysSecond		(((swg1msLong-swgSysTime)%60000)/1000)		//秒
#define swgNowSysMilSec		(((swg1msLong-swgSysTime)%1000))			//毫秒
#define swgNowSysStSecond	(((swg1msLong-swgSysTime))/1000)			//从最开始的总秒
#endif
//==============================================================================


#define STLINE	((INT16U)(__LINE__))									//__LINE__是预宏定义，会被替换为当前行

#if 1	
//==============================================================================
//例1：阻塞型的任务用法
#if 0
BOOLEAN swgTempltBlkedTask()
{
	//本任务要用到的变量在此声明，会被阻塞的变量要是static的
	static struct
	{
		INT8U i;
		INT16U dat[3];
	}swgv;

	//swgBeginVarTask;	//启动有用户自定义静态变量的任务
	swgBeginTask;		//开始普通阻塞任务

	for(swgv.i=0; swgv.i<5; swgv.i++)
		swgWait(Task1());

	swgWait(swgIsFlag(F_Task1Wait1));
	swgClrFlag(F_Task1Wait1);
	
	swgEndTask;
}
#endif
//借助switch和宏定义实现了任务调度，分为开始任务，（插入开启任务），等待任务执行，结束任务
//==============================================================================
#define STLINE	((INT16U)(__LINE__))

//需要静态变量的开始任务
#define	swgBeginVarTask			\
	static INT16U st=0; 		\
								\
	switch(st)					\
	{							\
		case 0: 				\
			memset((INT8U *)(&swgv),0,sizeof(swgv));

//正常的开始任务
#define	swgBeginTask			\
	static INT16U st=0; 		\
								\
	switch(st)					\
	{							\
		case 0: 				

//等待的是过程(比如为了延时)。不会阻塞		
#define swgWait(proc)			\
			st = STLINE;		\
								\
		case STLINE: 			\
			if(!(proc)) 		\
				return false;	\
								\
			if(fStopAll)		\
			{					\
				st = 0;			\
				return true;	\
			}

//此定义等待的是条件标志，有可能永远不满足，所以先判断总中止标志
#define swgWaitCond(proc)		\
			st = STLINE;		\
								\
		case STLINE: 			\
			if(fStopAll)		\
			{					\
				st = 0;			\
				return true;	\
			}					\
								\
			if(!(proc)) 		\
				return false;	

//驻留任务，不判断fStopAll，比如驻留的串口类DOS command行输入
#define swgWaitX(proc)			\
			st = STLINE;		\
								\
		case STLINE: 			\
			if(!(proc)) 		\
				return false;	


#define swgEndTask				\
			st = 0;				\
			return true;		\
	}							\
	return false;	
//==============================================================================
#endif


#if 1	
//==============================================================================
//例2：会被多个任务同时调用的子任务（子函数，如设置IO）用法，有重入性的
#if 0
BOOLEAN swgMultInTask()
{
	swgBeginMultInTask;
	swgWaitMultIn(swgIsFlag(F_Task1Wait1));
	swgClrFlag(F_Task1Wait1);
	swgEndMultInTask;
}
#endif

//==============================================================================
#define	swgBeginMultInTask					\
	static INT16U st[MAX_PARALTASK]={0}; 	\
											\
	switch(st[curTaskNo])					\
	{										\
		case 0: 							

//普通的等待，是过程(比如为了延时)。不会阻塞
#define swgWaitMultIn(proc)					\
			st[curTaskNo] = STLINE;			\
											\
		case STLINE: 						\
			if(!(proc)) 					\
			{								\
				return false;				\
			}								\
											\
			if(fStopAll)					\
			{								\
				st[curTaskNo] = 0;			\
				return true;				\
			}								

//此定义等待的是条件标志，有可能永远不满足

#define swgWaitMultInCond(proc)				\
			st[curTaskNo] = STLINE; 		\
											\
		case STLINE:						\
			if(fStopAll)					\
			{								\
				st[curTaskNo] = 0;			\
				return true;				\
			}								\
											\
			if(!(proc)) 					\
			{								\
				return false;				\
			}																					

#define swgEndMultInTask					\
			st[curTaskNo] = 0;				\
			return true;					\
	}										\
	return false;	
//==============================================================================
#endif


#if 1	
//==============================================================================
#if 0
//例3：并行任务用法
BOOLEAN swgTempltParalTask()
{
	swgBeginParalTask;

	//只有在所有并行任务都完成(都返回true)时，本函数才结束
	swgParalTask (Task1());
	swgParalTask (Task2());
	swgParalTask (Task3());

	swgEndMultiTask;	
}
#endif

//==============================================================================
#define swgBeginParalTask						\
	static INT8U fParalOk = 0;					\
	static INT8U fExeTask[MAX_PARALTASK]={0};	\
	INT8U ind=(INT8U)(-1);						\
	INT8U taskIn=curTaskNo;						\
	INT8U i;

#define swgParalTask(proc)						\
{												\
	curTaskNo = fExeTask[++ind];				\
	if(ind>=MAX_PARALTASK)						\
	{											\
		while(1)								\
		{										\
			swgPtn("$$$$$wrg Paral\n");			\
			LAMP_TOG;							\
			swgDelay1ms(50);					\
		}										\
	}											\
	if(curTaskNo)								\
	{											\
		if(proc)								\
		{										\
			fOnTask[curTaskNo] = 0;				\
			fExeTask[ind] = 0;					\
		}										\
	}											\
	else if(!fParalOk)							\
	{											\
		fExeTask[ind]=appTaskNo(); 				\
	}											\
}

#define swgEndParalTask							\
	if(ind!=(INT8U)(-1))						\
	{											\
		curTaskNo = taskIn;						\
		fParalOk = 1;							\
		for(i=0;i<=ind;i++)						\
			if(fExeTask[i])						\
				return false;					\
												\
		for(i=0;i<=ind;i++)						\
			fExeTask[i] = 0;					\
	}											\
												\
	fParalOk = 0;								\
	return true;
//==============================================================================
#endif

//#define swgBreakTask 

#if 1
//例4：提前退出
#define swgBreakTask							\
{												\
	st = 0;										\
	return true;								\
}
#endif

//------------------------------------------------------------------------------
void swgInitSys(void);			//使整个os系统初始化
void swgStartOS(void);			//开始将CPU控制权交给操作系统，不会再返回

void swg1msProc(void);			//回调函数
void swg10msProc(void);			//回调函数
void swg100msProc(void);		//回调函数
void swg1sProc(void);			//回调函数

extern INT8U fOnTask[MAX_PARALTASK];
extern INT8U curTaskNo;
INT8U appTaskNo(void);
void ShowMyID(void);
BOOLEAN swgWaitXms(INT16U tms);
//------------------------------------------------------------------------------


#if 0	
//==============================================================================
//阻塞型的任务
//希望做出1-X的递增的CASE，目前未实现
#if 0
BOOLEAN utBlkedTask()
{
	swgBeginTask;
	swgWait(swgIsFlag(F_Task1Wait1));
	swgClrFlag(F_Task1Wait1);
	swgEndTask;
}
#endif
//==============================================================================
#define _FIRST_LINE(x)	((INT16U)(__LINE__-x))
#define FIRST_LINE	(_FIRST_LINE(0))	
#define STLINE1	((INT16U)(__LINE__))

#define	swgBeginTask1						\
	static INT16U st=0; 					\
											\
	switch(st)								\
	{										\
		case 0: 				

#define swgWait1(proc)						\
			st = (STLINE1-FIRST_LINE);		\
											\
		case (STLINE1-FIRST_LINE): 			\
			if(!(proc)) 					\
			{								\
				return false;				\
			}			

#define swgEndTask1							\
			st = 0;							\
			return true;					\
	}										\
	return false;	
//==============================================================================
#endif
#endif

void swgOsalTimerUpdate(void); 
void swgStartOS(void);

#endif

