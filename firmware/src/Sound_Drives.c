#include "config.h"

/* Entries of prime_freq[] without the terminating 0. */
#define FREQ_COUNT 18
uint8 freq_load[FREQ_COUNT][2];
uint16 __data sound_cnt_time = 0;
uint8 (*music_p)[2] = 0;
uint8 s_p=0;//音乐指针

void Sound_Freq_Init(void)	//在开机时计算出原始频率数据在当前晶振频率下定时器的装载值
{
	//原始频率数据
	/* Timer2 overflow rates; the buzzer pin toggles on each overflow, so the
	 * tone is half of the listed value. Values below FOSC/65536 (366) do not
	 * fit the 16-bit reload, which limits the low end to index 15 (392). */
	static __code uint16 prime_freq[FREQ_COUNT+1]=
	{
		0xffff,
		/*M*/523,587,659,698,784,880,988,
		/*H*/1046,1175,1318,1397,1568,1760,1967,
		/*L, indices 15-17*/392,440,494,
		0
	};
	uint16 load_vaule = 0;
	uint8 i = 0;
	do
	{
		load_vaule = (65536-(FOSC/prime_freq[i]));//初始化计时值
		freq_load[i][0] = load_vaule;
		freq_load[i][1] = load_vaule >>8;
	}while(prime_freq[++i]);
}

void Sound_Init(void)		//@24.000MHz
{
    AUXR |= 0x04;                   //定时器2为1T模式
//  AUXR &= ~0x04;                  //定时器2为12T模式
//  T2L = T1MS;                     //初始化计时值
//  T2H = T1MS >> 8;
//  AUXR |= 0x10;                   //定时器2开始计时
    IE2 |= 0x04;                    //开定时器2中断
    EA = 1;
	beep = 1;	//关闭蜂鸣器
	sound_cnt_time=0;
	TR2_OFF;
	Sound_Freq_Init();
}

/* Loads a tone into Timer2 and sound_cnt_time; s_tms is in units of 10 ms,
 * 0xff plays until stopped. Shifts instead of *10 keep it free of __mulint,
 * whose parameters are static and must not be shared with the Timer0 ISR. */
#define TONE_LOAD(freq, s_tms) do { \
		T2L = freq_load[freq][0]; \
		T2H = freq_load[freq][1]; \
		sound_cnt_time = (s_tms) == 0xff ? 0xffff \
			: ((uint16)(s_tms) << 3) + ((uint16)(s_tms) << 1); \
		TR2_NO; \
	} while(0)

/* Main-context only. Timer0 is masked while the tone and melody state change,
 * so a note loaded by Sound_Isr_Tick() cannot interleave with these writes. */
void Sound_Tone(__bit ON_OFF,uint8 freq,uint8 s_tms)  //freqx>367
{
	__bit et;
	if(ON_OFF)
	{
		et = ET0;
		ET0 = 0;
		TONE_LOAD(freq, s_tms);
		ET0 = et;
	}
}

void Play_Music(uint8 (*sound)[2])
{
	__bit et;
	if(sound_ON){
		et = ET0;
		ET0 = 0;
		s_p=0;
		sound_cnt_time = 0;
		music_p = sound;
		TR2_NO;
		ET0 = et;
	}
}

/* Timer0 ISR context only: counts down the current tone and loads the next
 * melody note. It calls no function shared with the main context, so it
 * cannot corrupt a Sound_Tone() call that it interrupts. */
void Sound_Isr_Tick(void)
{
	uint8 freq, len;
	if(!PIN_TR2) return;
	if(sound_cnt_time--) return;
	TR2_OFF;
	beep = 1;
	/* music_p is NULL after a single Sound_Tone() without Play_Music(). */
	if(!music_p) return;
	len = music_p[s_p][1];
	if(!len) return;
	if(sound_ON)
	{
		freq = music_p[s_p][0];
		TONE_LOAD(freq, len);
	}
	s_p++;
}

/* Stops the current tone and discards the melody, so that a later Sound_Tone()
 * does not resume it when its note expires. Timer2 is stopped first: the Timer0
 * ISR reads the melody state only while Timer2 runs, so the remaining writes
 * do not race with it. */
void Sound_Stop(void)
{
	TR2_OFF;
	music_p = 0;
	s_p = 0;
	sound_cnt_time = 0;
	beep = 1;
}
