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

#if defined(CONFIG_DSHOT_TIM1) || defined(CONFIG_DSHOT_TIM2) || defined(CONFIG_DSHOT_TIM3) \
	|| defined(CONFIG_DSHOT_TIM4) || defined(CONFIG_DSHOT_TIM5) || defined(CONFIG_DSHOT_TIM8)
#include <stdint.h>
#include <errno.h>
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_rcc.h"
#include "stm32f4xx_ll_tim.h"
#include "pal/dshot.h"
#include "drv/dma.h"
#include "irq.h"

#define	DSHOT_BURST_LANES		4u
#define	DSHOT_BUF_TAIL			4u
#define	DSHOT_BUF_SLOTS			(DSHOT_FRAME_BITS + DSHOT_BUF_TAIL)

enum tim_bus
{
	TIM_BUS_APB1,
	TIM_BUS_APB2,
};

struct tim_dshot_dat
{
	uint16_t					buf[DSHOT_BUF_SLOTS * DSHOT_BURST_LANES];
	uint32_t					period;
	uint32_t					pulse0;
	uint32_t					pulse1;
	uint8_t						n_lanes;
	uint8_t						inited;
	uint8_t						ran;
};

struct tim_dshot_ctx
{
	TIM_TypeDef				*	regs;
	struct tim_dshot_dat	*	dat;
	uint32_t					rcc_en;
	const struct dma_chan	*	dma;
	uint8_t						bus;
	uint8_t						adv;
	uint8_t						nchan;
};

static uint32_t rate_hz(enum dshot_rate rate)
{
	switch (rate)
	{
	case DSHOT_RATE_150:
		return 150000u;
	case DSHOT_RATE_300:
		return 300000u;
	case DSHOT_RATE_600:
		return 600000u;
	}

	return 0u;
}

static uint32_t tim_clk_hz(const struct tim_dshot_ctx *x)
{
	LL_RCC_ClocksTypeDef	rcc_clock;

	LL_RCC_GetSystemClocksFreq(&rcc_clock);

	if (TIM_BUS_APB2 == x->bus)
	{
		if (rcc_clock.PCLK2_Frequency == rcc_clock.HCLK_Frequency)
		{
			return rcc_clock.PCLK2_Frequency;
		}

		return 2u * rcc_clock.PCLK2_Frequency;
	}

	if (rcc_clock.PCLK1_Frequency == rcc_clock.HCLK_Frequency)
	{
		return rcc_clock.PCLK1_Frequency;
	}

	return 2u * rcc_clock.PCLK1_Frequency;
}

static const uint32_t ll_chan[4] =
{
	LL_TIM_CHANNEL_CH1, LL_TIM_CHANNEL_CH2,
	LL_TIM_CHANNEL_CH3, LL_TIM_CHANNEL_CH4,
};

static void oc_setup(TIM_TypeDef *regs, uint32_t n)
{
	for (uint32_t ch = 0u; ch < n; ch++)
	{
		LL_TIM_OC_SetMode(regs, ll_chan[ch], LL_TIM_OCMODE_PWM1);
		LL_TIM_OC_SetPolarity(regs, ll_chan[ch], LL_TIM_OCPOLARITY_HIGH);
		LL_TIM_OC_EnablePreload(regs, ll_chan[ch]);
		LL_TIM_CC_EnableChannel(regs, ll_chan[ch]);

		switch (ch)
		{
		case 0u:
			LL_TIM_OC_SetCompareCH1(regs, 0u);
			break;
		case 1u:
			LL_TIM_OC_SetCompareCH2(regs, 0u);
			break;
		case 2u:
			LL_TIM_OC_SetCompareCH3(regs, 0u);
			break;
		default:
			LL_TIM_OC_SetCompareCH4(regs, 0u);
			break;
		}
	}
}

static void lane_zero(struct tim_dshot_dat *dat, uint32_t lane)
{
	for (uint32_t i = 0u; i < DSHOT_BUF_SLOTS; i++)
	{
		dat->buf[lane + i * DSHOT_BURST_LANES] = 0u;
	}
}

static void dma_done(const struct dma_chan *c, enum dma_event_type ev, void *ud)
{
	const struct dshot_dev		*d = ud;
	const struct tim_dshot_ctx	*x = d->ctx;

	(void)c;

	if ((DMA_EV_DONE == ev) || (DMA_EV_ERROR == ev))
	{
		LL_TIM_DisableDMAReq_UPDATE(x->regs);
	}
}

static int f4_dshot_init(const struct dshot_dev *d, const struct dshot_cfg *c)
{
	const struct tim_dshot_ctx	*x = d->ctx;
	uint32_t					rate;
	uint32_t					period;

	if ((NULL == x->regs) || (NULL == x->dma))
	{
		return -ENODEV;
	}

	if ((0u == c->n_motors) || (c->n_motors > x->nchan)
		|| (c->n_motors > DSHOT_BURST_LANES))
	{
		return -EINVAL;
	}

	rate = rate_hz(c->rate);
	if (0u == rate)
	{
		return -EINVAL;
	}

	period = tim_clk_hz(x) / rate;
	if ((DSHOT_FRAME_BITS > period) || (0xFFFFu < (period - 1u)))
	{
		return -EINVAL;
	}

	x->dat->period = period;
	x->dat->pulse0 = (period * 3u) / 8u;
	x->dat->pulse1 = (period * 3u) / 4u;
	x->dat->n_lanes = (uint8_t)c->n_motors;
	x->dat->inited = 0u;

	for (uint32_t i = 0u; i < DSHOT_BUF_SLOTS * DSHOT_BURST_LANES; i++)
	{
		x->dat->buf[i] = 0u;
	}

	if (TIM_BUS_APB2 == x->bus)
	{
		LL_APB2_GRP1_EnableClock(x->rcc_en);
	}
	else
	{
		LL_APB1_GRP1_EnableClock(x->rcc_en);
	}

	LL_TIM_DisableDMAReq_UPDATE(x->regs);
	if (x->dat->ran)
	{
		dma_stop(x->dma);
	}

	LL_TIM_DisableCounter(x->regs);
	LL_TIM_SetPrescaler(x->regs, 0u);
	LL_TIM_SetAutoReload(x->regs, period - 1u);
	oc_setup(x->regs, c->n_motors);

	if (0u != x->adv)
	{
		LL_TIM_EnableAllOutputs(x->regs);
	}

	x->regs->DCR = LL_TIM_DMABURST_BASEADDR_CCR1 | LL_TIM_DMABURST_LENGTH_4TRANSFERS;
	LL_TIM_GenerateEvent_UPDATE(x->regs);
	LL_TIM_SetCounter(x->regs, 0u);
	LL_TIM_EnableCounter(x->regs);
	x->dat->inited = 1u;

	return 0;
}

static int f4_dshot_write(const struct dshot_dev *d, const uint16_t *v, uint32_t n)
{
	const struct tim_dshot_ctx	*x = d->ctx;
	struct dma_xfer				xf;

	if (!x->dat->inited)
	{
		return -EPERM;
	}

	if ((0u == n) || (n > x->dat->n_lanes))
	{
		return -EINVAL;
	}

	if (dma_busy(x->dma))
	{
		return -EBUSY;
	}

	for (uint32_t i = 0u; i < n; i++)
	{
		uint16_t	frame = dshot_frame(v[i], 0u);

		dshot_fill(&x->dat->buf[i], DSHOT_BURST_LANES, frame,
			x->dat->pulse0, x->dat->pulse1, DSHOT_BUF_TAIL);
	}

	for (uint32_t i = n; i < x->dat->n_lanes; i++)
	{
		lane_zero(x->dat, i);
	}

	xf.buf = (uint8_t *)x->dat->buf;
	xf.len = DSHOT_BUF_SLOTS * DSHOT_BURST_LANES;
	xf.mode = DMA_MODE_SINGLE;
	xf.cb = dma_done;
	xf.ud = (void *)d;

	dma_start(x->dma, &xf);
	LL_TIM_EnableDMAReq_UPDATE(x->regs);
	x->dat->ran = 1u;

	return 0;
}

static int f4_dshot_stop(const struct dshot_dev *d)
{
	const struct tim_dshot_ctx	*x = d->ctx;

	if (!x->dat->inited)
	{
		return -EPERM;
	}

	LL_TIM_DisableDMAReq_UPDATE(x->regs);
	dma_stop(x->dma);

	for (uint32_t ch = 0u; ch < x->dat->n_lanes; ch++)
	{
		(&x->regs->CCR1)[ch] = 0u;
	}

	return 0;
}

static const struct dshot_ops tim_dshot_ops =
{
	.init	= f4_dshot_init,
	.write	= f4_dshot_write,
	.stop	= f4_dshot_stop,
};

#if defined(TIM1) && defined(CONFIG_DSHOT_TIM1)
DMA2_STREAM_OWN(5, 6, &TIM1->DMAR, DMA_DIR_MEM_TO_PERIPH, DMA_WIDTH_U16, IRQ_PRIO_DSHOT_TIM1);
static struct tim_dshot_dat tim1_dat;
static const struct tim_dshot_ctx tim1_ctx =
{
	.regs	= TIM1,
	.dat	= &tim1_dat,
	.rcc_en	= LL_APB2_GRP1_PERIPH_TIM1,
	.dma	= &dma2_s5,
	.bus	= TIM_BUS_APB2,
	.adv	= 1u,
	.nchan	= 4u,
};
const struct dshot_dev tim1 =
{
	.ops	= &tim_dshot_ops,
	.ctx	= &tim1_ctx,
	.name	= "tim1",
};
#endif	//	TIM1

#if defined(TIM2) && defined(CONFIG_DSHOT_TIM2)
DMA1_STREAM_OWN(7, 3, &TIM2->DMAR, DMA_DIR_MEM_TO_PERIPH, DMA_WIDTH_U16, IRQ_PRIO_DSHOT_TIM2);
static struct tim_dshot_dat tim2_dat;
static const struct tim_dshot_ctx tim2_ctx =
{
	.regs	= TIM2,
	.dat	= &tim2_dat,
	.rcc_en	= LL_APB1_GRP1_PERIPH_TIM2,
	.dma	= &dma1_s7,
	.bus	= TIM_BUS_APB1,
	.adv	= 0u,
	.nchan	= 4u,
};
const struct dshot_dev tim2 =
{
	.ops	= &tim_dshot_ops,
	.ctx	= &tim2_ctx,
	.name	= "tim2",
};
#endif	//	TIM2

#if defined(TIM3) && defined(CONFIG_DSHOT_TIM3)
DMA1_STREAM_OWN(2, 5, &TIM3->DMAR, DMA_DIR_MEM_TO_PERIPH, DMA_WIDTH_U16, IRQ_PRIO_DSHOT_TIM3);
static struct tim_dshot_dat tim3_dat;
static const struct tim_dshot_ctx tim3_ctx =
{
	.regs	= TIM3,
	.dat	= &tim3_dat,
	.rcc_en	= LL_APB1_GRP1_PERIPH_TIM3,
	.dma	= &dma1_s2,
	.bus	= TIM_BUS_APB1,
	.adv	= 0u,
	.nchan	= 4u,
};
const struct dshot_dev tim3 =
{
	.ops	= &tim_dshot_ops,
	.ctx	= &tim3_ctx,
	.name	= "tim3",
};
#endif	//	TIM3

#if defined(TIM4) && defined(CONFIG_DSHOT_TIM4)
DMA1_STREAM_OWN(6, 2, &TIM4->DMAR, DMA_DIR_MEM_TO_PERIPH, DMA_WIDTH_U16, IRQ_PRIO_DSHOT_TIM4);
static struct tim_dshot_dat tim4_dat;
static const struct tim_dshot_ctx tim4_ctx =
{
	.regs	= TIM4,
	.dat	= &tim4_dat,
	.rcc_en	= LL_APB1_GRP1_PERIPH_TIM4,
	.dma	= &dma1_s6,
	.bus	= TIM_BUS_APB1,
	.adv	= 0u,
	.nchan	= 4u,
};
const struct dshot_dev tim4 =
{
	.ops	= &tim_dshot_ops,
	.ctx	= &tim4_ctx,
	.name	= "tim4",
};
#endif	//	TIM4

#if defined(TIM5) && defined(CONFIG_DSHOT_TIM5)
DMA1_STREAM_OWN(0, 6, &TIM5->DMAR, DMA_DIR_MEM_TO_PERIPH, DMA_WIDTH_U16, IRQ_PRIO_DSHOT_TIM5);
static struct tim_dshot_dat tim5_dat;
static const struct tim_dshot_ctx tim5_ctx =
{
	.regs	= TIM5,
	.dat	= &tim5_dat,
	.rcc_en	= LL_APB1_GRP1_PERIPH_TIM5,
	.dma	= &dma1_s0,
	.bus	= TIM_BUS_APB1,
	.adv	= 0u,
	.nchan	= 4u,
};
const struct dshot_dev tim5 =
{
	.ops	= &tim_dshot_ops,
	.ctx	= &tim5_ctx,
	.name	= "tim5",
};
#endif	//	TIM5

#if defined(TIM8) && defined(CONFIG_DSHOT_TIM8)
DMA2_STREAM_OWN(1, 7, &TIM8->DMAR, DMA_DIR_MEM_TO_PERIPH, DMA_WIDTH_U16, IRQ_PRIO_DSHOT_TIM8);
static struct tim_dshot_dat tim8_dat;
static const struct tim_dshot_ctx tim8_ctx =
{
	.regs	= TIM8,
	.dat	= &tim8_dat,
	.rcc_en	= LL_APB2_GRP1_PERIPH_TIM8,
	.dma	= &dma2_s1,
	.bus	= TIM_BUS_APB2,
	.adv	= 1u,
	.nchan	= 4u,
};
const struct dshot_dev tim8 =
{
	.ops	= &tim_dshot_ops,
	.ctx	= &tim8_ctx,
	.name	= "tim8",
};
#endif	//	TIM8

#endif
