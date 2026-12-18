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

#if defined(CONFIG_USBH_OTG_FS) || defined(CONFIG_USBH_OTG_HS)

#include <stddef.h>
#include <errno.h>

#include "stm32f4xx_hal.h"
#include "stm32f4xx_ll_bus.h"
#include "usbh_core.h"
#include "usbh_hid.h"
#include "usbh_conf.h"

#include "irq.h"
#include "pal/pin.h"

#include "pal/usbh.h"
#include "tick.h"

struct usbh_identity
{
	uint8_t						host_id;
	uint8_t						channels;
	uint8_t						speed;
	void						(*clk_en)(uint32_t);
	uint32_t					clk;
	IRQn_Type					irqn;
	uint8_t						prio;
	USB_OTG_GlobalTypeDef		*regs;
};

struct usbh_ctx
{
	USBH_HandleTypeDef			host;
	HCD_HandleTypeDef			hcd;
	const struct usbh_identity	*id;
	enum usbh_state				state;
};

static struct usbh_ctx *f4_usbh_ctx_of(USBH_HandleTypeDef *phost)
{
	return (struct usbh_ctx *)((char *)phost - offsetof(struct usbh_ctx, host));
}

static USBH_StatusTypeDef f4_usbh_hal_status(HAL_StatusTypeDef st)
{
	USBH_StatusTypeDef r;

	switch (st)
	{
	case HAL_OK:
		r = USBH_OK;
		break;
	case HAL_BUSY:
		r = USBH_BUSY;
		break;
	default:
		r = USBH_FAIL;
		break;
	}
	return r;
}

USBH_StatusTypeDef USBH_LL_Init(USBH_HandleTypeDef *phost)
{
	struct usbh_ctx *ctx = f4_usbh_ctx_of(phost);
	const struct usbh_identity *id = ctx->id;

	id->clk_en(id->clk);
	NVIC_SetPriority(id->irqn, id->prio);
	NVIC_EnableIRQ(id->irqn);

	ctx->hcd.pData = phost;
	phost->pData = &ctx->hcd;
	ctx->hcd.Instance = id->regs;
	ctx->hcd.Init.Host_channels = id->channels;
	ctx->hcd.Init.speed = id->speed;
	ctx->hcd.Init.dma_enable = DISABLE;
	ctx->hcd.Init.phy_itface = HCD_PHY_EMBEDDED;
	ctx->hcd.Init.Sof_enable = ENABLE;
	ctx->hcd.Init.vbus_sensing_enable = DISABLE;
	(void)HAL_HCD_Init(&ctx->hcd);
	USBH_LL_SetTimer(phost, 0U);
	return USBH_OK;
}

USBH_StatusTypeDef USBH_LL_DeInit(USBH_HandleTypeDef *phost)
{
	struct usbh_ctx *ctx = f4_usbh_ctx_of(phost);

	NVIC_DisableIRQ(ctx->id->irqn);
	return f4_usbh_hal_status(HAL_HCD_DeInit(phost->pData));
}

USBH_StatusTypeDef USBH_LL_Start(USBH_HandleTypeDef *phost)
{
	return f4_usbh_hal_status(HAL_HCD_Start(phost->pData));
}

USBH_StatusTypeDef USBH_LL_Stop(USBH_HandleTypeDef *phost)
{
	return f4_usbh_hal_status(HAL_HCD_Stop(phost->pData));
}

USBH_SpeedTypeDef USBH_LL_GetSpeed(USBH_HandleTypeDef *phost)
{
	USBH_SpeedTypeDef speed;

	switch (HAL_HCD_GetCurrentSpeed(phost->pData))
	{
	case 0u:
		speed = USBH_SPEED_HIGH;
		break;
	case 1u:
		speed = USBH_SPEED_FULL;
		break;
	case 2u:
		speed = USBH_SPEED_LOW;
		break;
	default:
		speed = USBH_SPEED_FULL;
		break;
	}
	return speed;
}

USBH_StatusTypeDef USBH_LL_ResetPort(USBH_HandleTypeDef *phost)
{
	return f4_usbh_hal_status(HAL_HCD_ResetPort(phost->pData));
}

uint32_t USBH_LL_GetLastXferSize(USBH_HandleTypeDef *phost, uint8_t pipe)
{
	return HAL_HCD_HC_GetXferCount(phost->pData, pipe);
}

USBH_StatusTypeDef USBH_LL_OpenPipe(USBH_HandleTypeDef *phost, uint8_t pipe_num,
	uint8_t epnum, uint8_t dev_address, uint8_t speed, uint8_t ep_type,
	uint16_t mps)
{
	return f4_usbh_hal_status(HAL_HCD_HC_Init(phost->pData, pipe_num, epnum,
		dev_address, speed, ep_type, mps));
}

USBH_StatusTypeDef USBH_LL_ClosePipe(USBH_HandleTypeDef *phost, uint8_t pipe)
{
	return f4_usbh_hal_status(HAL_HCD_HC_Halt(phost->pData, pipe));
}

USBH_StatusTypeDef USBH_LL_SubmitURB(USBH_HandleTypeDef *phost, uint8_t pipe,
	uint8_t direction, uint8_t ep_type, uint8_t token, uint8_t *pbuff,
	uint16_t length, uint8_t do_ping)
{
	return f4_usbh_hal_status(HAL_HCD_HC_SubmitRequest(phost->pData, pipe,
		direction, ep_type, token, pbuff, length, do_ping));
}

USBH_URBStateTypeDef USBH_LL_GetURBState(USBH_HandleTypeDef *phost, uint8_t pipe)
{
	return (USBH_URBStateTypeDef)HAL_HCD_HC_GetURBState(phost->pData, pipe);
}

USBH_StatusTypeDef USBH_LL_DriverVBUS(USBH_HandleTypeDef *phost, uint8_t state)
{
	(void)phost;
	(void)state;
	USBH_Delay(200U);
	return USBH_OK;
}

__attribute__((weak)) void USBH_Delay(uint32_t ms)
{
	delay_ms(ms);
}

USBH_StatusTypeDef USBH_LL_SetToggle(USBH_HandleTypeDef *phost, uint8_t pipe,
	uint8_t toggle)
{
	HCD_HandleTypeDef *hcd = phost->pData;

	if (hcd->hc[pipe].ep_is_in)
	{
		hcd->hc[pipe].toggle_in = toggle;
	}
	else
	{
		hcd->hc[pipe].toggle_out = toggle;
	}
	return USBH_OK;
}

uint8_t USBH_LL_GetToggle(USBH_HandleTypeDef *phost, uint8_t pipe)
{
	HCD_HandleTypeDef *hcd = phost->pData;
	uint8_t toggle;

	if (hcd->hc[pipe].ep_is_in)
	{
		toggle = hcd->hc[pipe].toggle_in;
	}
	else
	{
		toggle = hcd->hc[pipe].toggle_out;
	}
	return toggle;
}

void HAL_HCD_SOF_Callback(HCD_HandleTypeDef *hhcd)
{
	USBH_LL_IncTimer(hhcd->pData);
}

void HAL_HCD_Connect_Callback(HCD_HandleTypeDef *hhcd)
{
	USBH_LL_Connect(hhcd->pData);
}

void HAL_HCD_Disconnect_Callback(HCD_HandleTypeDef *hhcd)
{
	USBH_LL_Disconnect(hhcd->pData);
}

void HAL_HCD_PortEnabled_Callback(HCD_HandleTypeDef *hhcd)
{
	USBH_LL_PortEnabled(hhcd->pData);
}

void HAL_HCD_PortDisabled_Callback(HCD_HandleTypeDef *hhcd)
{
	USBH_LL_PortDisabled(hhcd->pData);
}

void HAL_HCD_HC_NotifyURBChange_Callback(HCD_HandleTypeDef *hhcd,
	uint8_t chnum, HCD_URBStateTypeDef urb_state)
{
	(void)hhcd;
	(void)chnum;
	(void)urb_state;
}

static void f4_usbh_poll(const struct usbh_bus *b)
{
	USBH_Process(&b->ctx->host);
}

static void f4_usbh_user_process(USBH_HandleTypeDef *phost, uint8_t id)
{
	struct usbh_ctx *ctx = f4_usbh_ctx_of(phost);

	switch (id)
	{
	case HOST_USER_CONNECTION:
	case HOST_USER_SELECT_CONFIGURATION:
	case HOST_USER_CLASS_SELECTED:
		ctx->state = USBH_STATE_ENUMERATING;
		break;
	case HOST_USER_CLASS_ACTIVE:
		ctx->state = USBH_STATE_ACTIVE;
		break;
	case HOST_USER_DISCONNECTION:
		ctx->state = USBH_STATE_DOWN;
		break;
	default:
		ctx->state = USBH_STATE_ERROR;
		break;
	}
}

static enum usbh_state f4_usbh_state_get(const struct usbh_bus *b)
{
	return b->ctx->state;
}

static struct usbh_host *f4_usbh_host_handle(const struct usbh_bus *b)
{
	return (struct usbh_host *)&b->ctx->host;
}

static int f4_usbh_init(const struct usbh_bus *b, const struct usbh_pins *pins)
{
	b->ctx->id = b->id;
	pin_configure(pins->dm);
	pin_configure(pins->dp);
	if (USBH_OK != USBH_Init(&b->ctx->host, f4_usbh_user_process, b->ctx->id->host_id))
	{
		return -EIO;
	}
	return 0;
}

static void f4_usbh_start(const struct usbh_bus *b)
{
	USBH_Start(&b->ctx->host);
}

static const struct usbh_ops usbh_ops =
{
	.init		= f4_usbh_init,
	.start		= f4_usbh_start,
	.poll		= f4_usbh_poll,
	.state_get	= f4_usbh_state_get,
	.host_handle= f4_usbh_host_handle,
};

#if defined(USB_OTG_FS) && defined(CONFIG_USBH_OTG_FS)
static const struct usbh_identity usb_otg_fs_identity =
{
	.host_id	= HOST_FS,
	.channels	= 8U,
	.speed		= HCD_SPEED_FULL,
	.clk_en		= LL_AHB2_GRP1_EnableClock,
	.clk		= LL_AHB2_GRP1_PERIPH_OTGFS,
	.irqn		= OTG_FS_IRQn,
	.prio		= IRQ_PRIO_USB_OTG_FS,
	.regs		= USB_OTG_FS,
};
static struct usbh_ctx usb_otg_fs_ctx;
const struct usbh_bus usb_otg_fs =
{
	.ops		= &usbh_ops,
	.ctx		= &usb_otg_fs_ctx,
	.id			= &usb_otg_fs_identity,
	.name		= "usb_otg_fs",
};

void OTG_FS_IRQHandler(void)
{
	HAL_HCD_IRQHandler(&usb_otg_fs_ctx.hcd);
}
#endif

#if defined(USB_OTG_HS) && defined(CONFIG_USBH_OTG_HS)
static const struct usbh_identity usb_otg_hs_identity =
{
	.host_id	= HOST_HS,
	.channels	= 12U,
	.speed		= HCD_SPEED_FULL,
	.clk_en		= LL_AHB1_GRP1_EnableClock,
	.clk		= LL_AHB1_GRP1_PERIPH_OTGHS,
	.irqn		= OTG_HS_IRQn,
	.prio		= IRQ_PRIO_USB_OTG_HS,
	.regs		= USB_OTG_HS,
};
static struct usbh_ctx usb_otg_hs_ctx;
const struct usbh_bus usb_otg_hs =
{
	.ops		= &usbh_ops,
	.ctx		= &usb_otg_hs_ctx,
	.id			= &usb_otg_hs_identity,
	.name		= "usb_otg_hs",
};

void OTG_HS_IRQHandler(void)
{
	HAL_HCD_IRQHandler(&usb_otg_hs_ctx.hcd);
}
#endif

#endif
