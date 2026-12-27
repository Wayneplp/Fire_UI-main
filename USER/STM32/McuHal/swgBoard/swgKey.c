#include "swgKEY.h"


#if 1	//key
INT32U KeyVal = 0;

INT32U RowVal = 0x00000001;
//INT32U KeyVal = 0x00000000;
INT32U KeyTimes=0;
INT8U fBkBlink = 0;

enum
{
	STKEY_IDLE,
	STKEY_DETDN,
	STKEY_CNT,
	STKEY_DETUP
};
INT8U stKey=STKEY_IDLE;

#define IS_KEYDN	(RowVal != (BIT1+BIT4+BIT5+BIT6))

#define KEY_L	(BIT1+BIT5+BIT6)
#define KEY_R	(BIT1+BIT4+BIT6)
#define KEY_STOP	(BIT1+BIT4+BIT5)
#define KEY_RESET	(BIT4+BIT5+BIT6)



BOOLEAN checkKey()
{	
	//读入
    RowVal = ((GPIOA->IDR)&(BIT1+BIT4+BIT5+BIT6));

	switch(stKey)
	{
		case STKEY_IDLE:				//待机状态
			if(IS_KEYDN)
			{
				KeyTimes = 0;
				stKey = STKEY_DETDN;	//延时20ms之后再测，计数清零
				return false;
			}
			
			//没有按键，直接忽略
			break;

		case STKEY_DETDN:				//20ms之后再确认按下
			if(++KeyTimes>=20)	
			{
				if(IS_KEYDN)			//20ms之后仍是低
				{
					KeyTimes = 0;
					KeyVal = RowVal;	//此时记录按键
					//BELL_ON;			//开始响					
					//fBkBlink = fBlink;	//记录开始是否闪烁
					stKey = STKEY_CNT;	//计数清零，进入按键计时状态
					return false;
				}

				//误动作，回到IDLE
				stKey = STKEY_IDLE;
			}

			//继续等待20ms
			break;

		case STKEY_CNT:
		{
			if(!IS_KEYDN)				//如果按键弹起,只有这一个出口
			{
				KeyTimes = 0;			
				stKey = STKEY_DETUP;	//20ms之后才认为结束，需要计数清零
				return false;				
			}

			#if 0
			//按键仍是按着状态,且大于1s，继续循环
			if(++KeyTimes>=1000)
			{
				//utPrt("long key down=%x\n",RowVal);
				if(KeyVal == KEY_MENU)
				{
					BELL_OFF;													
					KeyTimes = 0;					//立刻就赋值为0
					stKey = STKEY_DETUP;
					KeyVal = KEY_MENU_LONG;			//换为长键
					//osalSetEvent (EVENT_KEY);	
					utSetKeyEvt();
					return false;
				}
				else if((KeyVal == KEY_UP) || (KeyVal == KEY_DOWN))
				{		
					#if 0
					if((MenuState == P1) || (MenuState == P2))
					{
						fUpDown = 1;
						if(KeyTimes%50 == 0)	//100ms弄一次
						{
							BELL_TOG;
							if(fBlink)
								BlinkOff();		
							//osalSetEvent (EVENT_KEY);	
							utSetInputEvt (INPUT_KEY);
						}
					}
					#endif
				}

				//其它先不管，等待按键结束退出
				return false;
			}
			#endif

			//继续等待
		}
		break;

		case STKEY_DETUP:
		{
			if(++KeyTimes >= 20)	//延时20ms再检测
			{
				if(IS_KEYDN)		//如果还是按键，继续等高
				{
					KeyTimes = 0;
					return false;
				}
				
				//完全结束
				KeyTimes = 0;
				stKey = STKEY_IDLE;


				if(KeyVal==KEY_L)
				{
			
				}		
				else if(KeyVal==KEY_R)
				{
					
				}
				else if(KeyVal==KEY_STOP)
				{
										
				}
				else if(KeyVal==KEY_RESET)	//归零
				{

				}
				
				//BELL_OFF;

				return false;
			}	

			//继续等待20ms
		}
		break;

		default:	//其它未知状态
		{
			while(1)
			{
				//LAMP_TOG;
				//BELL_TOG;
				swgDelay1ms(50);
			}
		}
		//break;
	}

	return false;
}
#endif

