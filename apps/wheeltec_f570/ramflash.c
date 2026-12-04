/*                            _ooOoo_
                            o8888888o
                             88" . "88
                             (| -_- |)
                              O\ = /O
                          ____/`---'\____
                        .   ' \\| |// `.
                         / \\||| : |||// \
                       / _||||| -:- |||||- \
                         | | \\\ - /// | |
                       | \_| ''\---/'' | |
                        \ .-\__ `-` ___/-. /
                     ___`. .' /--.--\ `. . __
                  ."" '< `.___\_<|>_/___.' >'"".
                 | | : `- \`.;`\ _ /`;.`/ - ` : | |
                   \ \ `-. \_ __\ /__ _/ .-` / /
           ======`-.____`-.___\_____/___.-`____.-'======
                              `=---='

           .............................................
                    佛祖保佑             永无BUG
            佛曰:
                    写字楼里写字间,写字间里程序员;
                    程序人员写程序,又拿程序换酒钱.
                    酒醒只在网上坐,酒醉还来网下眠;
                    酒醉酒醒日复日,网上网下年复年.
                    但愿老死电脑间,不愿鞠躬老板前;
                    奔驰宝马贵者趣,公交自行程序员.
                    别人笑我忒疯癫,我笑自己命太贱;
                    不见满街漂亮妹,哪个归得程序员?
*/

/* Copyright (C) 2026 YangLing */

#pragma GCC optimize ("no-var-tracking")

#include "stm32f4xx_hal.h"

#include "irq.h"
#include "ramflash.h"

#define	SR_ERR_MSK		(FLASH_SR_OPERR | FLASH_SR_WRPERR \
						| FLASH_SR_PGAERR | FLASH_SR_PGPERR \
						| FLASH_SR_PGSERR)

#define	SYSRESETREQ		((0x5FAu << SCB_AIRCR_VECTKEY_Pos) \
						| SCB_AIRCR_SYSRESETREQ_Msk)

__attribute__((section(".data"), noinline, aligned(4)))
void ramflash_selfwrite(const unsigned int *img, unsigned int bytes, unsigned int app_off)
{
	volatile unsigned int	*keyr = (volatile unsigned int *)&FLASH->KEYR;
	volatile unsigned int	*cr = (volatile unsigned int *)&FLASH->CR;
	volatile unsigned int	*sr = (volatile unsigned int *)&FLASH->SR;
	unsigned int	words = ((bytes + 3u) & ~3u) >> 2;
	unsigned int	base = FLASH_BASE + app_off;
	unsigned int	addr = base;
	unsigned int	end = base + (words << 2);
	unsigned int	rdy = 1u;
	unsigned int	w;

	irq_lock();

	keyr[0] = FLASH_KEY1;
	keyr[0] = FLASH_KEY2;

	while ((0u != rdy) && (end > addr))
	{
		unsigned int	off = addr - FLASH_BASE;
		unsigned int	snb;
		unsigned int	ssz;

		if (0x10000u > off)
		{
			snb = off >> 14;
			ssz = 0x4000u;
		}
		else if (0x20000u > off)
		{
			snb = 4u;
			ssz = 0x10000u;
		}
		else
		{
			snb = 5u + ((off - 0x20000u) >> 17);
			ssz = 0x20000u;
		}

		*cr = (*cr & ~(FLASH_CR_PSIZE_Msk | FLASH_CR_SNB_Msk
				| FLASH_CR_SER))
			| FLASH_CR_PSIZE_1 | (snb << FLASH_CR_SNB_Pos)
			| FLASH_CR_SER | FLASH_CR_STRT;

		while (0u != (*sr & FLASH_SR_BSY))
		{
		}

		if (0u != (*sr & SR_ERR_MSK))
		{
			rdy = 0u;
		}

		addr += ssz;
	}

	*cr &= ~(unsigned int)FLASH_CR_SER;

	if (0u != rdy)
	{
		*cr = (*cr & ~(unsigned int)FLASH_CR_PG) | FLASH_CR_PSIZE_1
			| FLASH_CR_PG;

		for (w = 0u; (0u != rdy) && (words > w); w++)
		{
			*(volatile unsigned int *)(base + (w << 2)) = img[w];

			while (0u != (*sr & FLASH_SR_BSY))
			{
			}

			if (0u != (*sr & SR_ERR_MSK))
			{
				rdy = 0u;
			}
		}

		*cr &= ~(unsigned int)FLASH_CR_PG;
	}

	*cr |= FLASH_CR_LOCK;
	SCB->AIRCR = SYSRESETREQ;

	for (;;)
	{
	}
}

