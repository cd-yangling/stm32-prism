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

/* 从轮趣科技官方源码 bsp_ps2.c 移植 */

#if defined(CONFIG_USBH_OTG_FS) || defined(CONFIG_USBH_OTG_HS)

#include <stdint.h>
#include <stdio.h>
#include "usbh_core.h"
#include "usbh_hid.h"

#include "lib/gadget/util.h"
#include "lib/gadget/hexdump.h"
#include "lib/gamepad_decode.h"

#include "tick.h"
#include "pal/usbh.h"

#include "dev/rc/gamepad_usb.h"

enum gamepad_usb_mode
{
	GAMEPAD_USB_MODE_NONE = 0,
	GAMEPAD_USB_MODE_PC,
	GAMEPAD_USB_MODE_ANDROID,
};

static enum gamepad_usb_mode gamepad_mode;

static struct gamepad_usb_snapshot snap =
{
	.dat = {127u, 127u, 127u, 127u, 0u},
};
static const struct gamepad_usb_dat gamepad_dat_default =
{
	127u,
	127u,
	127u,
	127u,
	0u,
};

static uint8_t gamepad_report_data[64];
static HID_HandleTypeDef gamepad_hid_handle;

static const struct
{
	uint16_t vid;
	uint16_t pid;
	enum gamepad_usb_mode mode;
} gamepad_vid_pid[] =
{
	{0x0079u, 0x0126u, GAMEPAD_USB_MODE_PC},
	{0x045eu, 0x028eu, GAMEPAD_USB_MODE_ANDROID},
};

static USBH_StatusTypeDef gamepad_iface_init(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef gamepad_iface_deinit(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef gamepad_class_request(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef gamepad_process(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef gamepad_sof_process(USBH_HandleTypeDef *phost);
static void gamepad_parse_hid_desc(HID_DescTypeDef *desc, uint8_t *buf);
static USBH_StatusTypeDef gamepad_init(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef gamepad_decode(USBH_HandleTypeDef *phost);

static USBH_ClassTypeDef gamepad_hid_pc =
{
	.Name = "HID",
	.ClassCode = 0x03U,
	.Init = gamepad_iface_init,
	.DeInit = gamepad_iface_deinit,
	.Requests = gamepad_class_request,
	.BgndProcess = gamepad_process,
	.SOFProcess = gamepad_sof_process,
	.pData = 0,
};

static USBH_ClassTypeDef gamepad_hid_android =
{
	.Name = "HID",
	.ClassCode = 0xffU,
	.Init = gamepad_iface_init,
	.DeInit = gamepad_iface_deinit,
	.Requests = gamepad_class_request,
	.BgndProcess = gamepad_process,
	.SOFProcess = gamepad_sof_process,
	.pData = 0,
};

static USBH_StatusTypeDef gamepad_iface_init(USBH_HandleTypeDef *phost)
{
	USBH_StatusTypeDef status;
	HID_HandleTypeDef *hid;
	uint16_t ep_mps;
	uint8_t max_ep;
	uint8_t num = 0U;
	uint8_t interface;
	uint8_t i;

	interface = USBH_FindInterface(phost, 0xFFU, 0xFFU, 0xFFU);

	if ((0xFFU == interface) || (USBH_MAX_NUM_INTERFACES <= interface))
	{
		USBH_DbgLog("Cannot find the interface");
		return USBH_FAIL;
	}

	status = USBH_SelectInterface(phost, interface);

	if (USBH_OK != status)
	{
		return USBH_FAIL;
	}

	phost->pActiveClass->pData = &gamepad_hid_handle;
	hid = phost->pActiveClass->pData;

	(void)USBH_memset(hid, 0, sizeof(HID_HandleTypeDef));

	hid->state = USBH_HID_ERROR;
	gamepad_mode = GAMEPAD_USB_MODE_NONE;
	snap.attached = 0u;

	for (i = 0u; ARRAY_SIZE(gamepad_vid_pid) > i; i++)
	{
		if ((gamepad_vid_pid[i].pid == phost->device.DevDesc.idProduct)
			&& (gamepad_vid_pid[i].vid == phost->device.DevDesc.idVendor))
		{
			gamepad_mode = gamepad_vid_pid[i].mode;
			snap.attached = 1u;
			hid->Init = gamepad_init;
			break;
		}
	}

	if (GAMEPAD_USB_MODE_NONE == gamepad_mode)
	{
		USBH_UsrLog("Protocol not supported.");
		return USBH_FAIL;
	}

	hid->state = USBH_HID_INIT;
	hid->ctl_state = USBH_HID_REQ_INIT;
	hid->ep_addr = phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[0].bEndpointAddress;
	hid->length = phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[0].wMaxPacketSize;
	hid->poll = phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[0].bInterval;

	if (HID_MIN_POLL > hid->poll)
	{
		hid->poll = HID_MIN_POLL;
	}

	max_ep = ((phost->device.CfgDesc.Itf_Desc[interface].bNumEndpoints <= USBH_MAX_NUM_ENDPOINTS)
		? phost->device.CfgDesc.Itf_Desc[interface].bNumEndpoints : USBH_MAX_NUM_ENDPOINTS);

	for (num = 0U; max_ep > num; num++)
	{
		if (0U != (phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[num].bEndpointAddress & 0x80U))
		{
			hid->InEp = phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[num].bEndpointAddress;
			hid->InPipe = USBH_AllocPipe(phost, hid->InEp);
			ep_mps = phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[num].wMaxPacketSize;

			(void)USBH_OpenPipe(phost, hid->InPipe, hid->InEp, phost->device.address,
				phost->device.speed, USB_EP_TYPE_INTR, ep_mps);

			(void)USBH_LL_SetToggle(phost, hid->InPipe, 0U);
		}
		else
		{
			hid->OutEp = phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[num].bEndpointAddress;
			hid->OutPipe = USBH_AllocPipe(phost, hid->OutEp);
			ep_mps = phost->device.CfgDesc.Itf_Desc[interface].Ep_Desc[num].wMaxPacketSize;

			(void)USBH_OpenPipe(phost, hid->OutPipe, hid->OutEp, phost->device.address,
				phost->device.speed, USB_EP_TYPE_INTR, ep_mps);

			(void)USBH_LL_SetToggle(phost, hid->OutPipe, 0U);
		}
	}

	return USBH_OK;
}

static USBH_StatusTypeDef gamepad_iface_deinit(USBH_HandleTypeDef *phost)
{
	HID_HandleTypeDef *hid = phost->pActiveClass->pData;

	if (0x00U != hid->InPipe)
	{
		(void)USBH_ClosePipe(phost, hid->InPipe);
		(void)USBH_FreePipe(phost, hid->InPipe);
		hid->InPipe = 0U;
	}

	if (0x00U != hid->OutPipe)
	{
		(void)USBH_ClosePipe(phost, hid->OutPipe);
		(void)USBH_FreePipe(phost, hid->OutPipe);
		hid->OutPipe = 0U;
	}

	if (NULL != phost->pActiveClass->pData)
	{
		USBH_free(phost->pActiveClass->pData);
		phost->pActiveClass->pData = 0U;
	}

	snap.dat = gamepad_dat_default;
	gamepad_mode = GAMEPAD_USB_MODE_NONE;
	snap.attached = 0u;

	return USBH_OK;
}

static USBH_StatusTypeDef gamepad_class_request(USBH_HandleTypeDef *phost)
{
	USBH_StatusTypeDef status = USBH_BUSY;
	USBH_StatusTypeDef class_req_status = USBH_BUSY;
	HID_HandleTypeDef *hid = phost->pActiveClass->pData;

	switch (hid->ctl_state)
	{
	case USBH_HID_REQ_INIT:
	case USBH_HID_REQ_GET_HID_DESC:

		gamepad_parse_hid_desc(&hid->HID_Desc, phost->device.CfgDesc_Raw);

		hid->ctl_state = USBH_HID_REQ_GET_REPORT_DESC;

		break;

	case USBH_HID_REQ_GET_REPORT_DESC:

		class_req_status = USBH_HID_GetHIDReportDescriptor(phost, hid->HID_Desc.wItemLength);

		if (USBH_OK == class_req_status)
		{
			hid->ctl_state = USBH_HID_REQ_SET_IDLE;
		}
		else if (USBH_NOT_SUPPORTED == class_req_status)
		{
			USBH_ErrLog("Control error: HID: Device Get Report Descriptor request failed");
			status = USBH_FAIL;
		}
		else
		{
		}

		break;

	case USBH_HID_REQ_SET_IDLE:

		class_req_status = USBH_HID_SetIdle(phost, 0U, 0U);

		if (USBH_OK == class_req_status)
		{
			hid->ctl_state = USBH_HID_REQ_SET_PROTOCOL;
		}
		else
		{
			if (USBH_NOT_SUPPORTED == class_req_status)
			{
				hid->ctl_state = USBH_HID_REQ_SET_PROTOCOL;
			}
		}

		break;

	case USBH_HID_REQ_SET_PROTOCOL:

		class_req_status = USBH_HID_SetProtocol(phost, 0U);

		if (USBH_OK == class_req_status)
		{
			hid->ctl_state = USBH_HID_REQ_IDLE;

			phost->pUser(phost, HOST_USER_CLASS_ACTIVE);
			status = USBH_OK;
		}
		else if (USBH_NOT_SUPPORTED == class_req_status)
		{
			USBH_ErrLog("Control error: HID: Device Set protocol request failed");
			status = USBH_FAIL;
		}
		else
		{
		}

		break;

	case USBH_HID_REQ_IDLE:
	default:
		break;
	}

	return status;
}

static USBH_StatusTypeDef gamepad_process(USBH_HandleTypeDef *phost)
{
	USBH_StatusTypeDef status = USBH_OK;
	HID_HandleTypeDef *hid = phost->pActiveClass->pData;
	uint32_t xfer_size;

	switch (hid->state)
	{
	case USBH_HID_INIT:

		status = hid->Init(phost);

		if (USBH_OK == status)
		{
			hid->state = USBH_HID_IDLE;
		}
		else
		{
			USBH_ErrLog("HID Class Init failed");
			hid->state = USBH_HID_ERROR;
			status = USBH_FAIL;
		}

		break;

	case USBH_HID_IDLE:

		status = USBH_HID_GetReport(phost, 0x01U, 0U, hid->pData, (uint8_t)hid->length);

		if (USBH_OK == status)
		{
			hid->state = USBH_HID_SYNC;
		}
		else if (USBH_BUSY == status)
		{
			hid->state = USBH_HID_IDLE;
			status = USBH_OK;
		}
		else if (USBH_NOT_SUPPORTED == status)
		{
			hid->state = USBH_HID_SYNC;
			status = USBH_OK;
		}
		else
		{
			hid->state = USBH_HID_ERROR;
			status = USBH_FAIL;
		}

		break;

	case USBH_HID_SYNC:

		if (0U != (phost->Timer & 1U))
		{
			hid->state = USBH_HID_GET_DATA;
		}

		break;

	case USBH_HID_GET_DATA:

		(void)USBH_InterruptReceiveData(phost, hid->pData,
			(uint8_t)hid->length, hid->InPipe);

		hid->state = USBH_HID_POLL;
		hid->timer = phost->Timer;
		hid->DataReady = 0U;

		break;

	case USBH_HID_POLL:

		if (USBH_URB_DONE == USBH_LL_GetURBState(phost, hid->InPipe))
		{
			xfer_size = USBH_LL_GetLastXferSize(phost, hid->InPipe);

			if ((0U == hid->DataReady) && (0U != xfer_size) && (NULL != hid->fifo.buf))
			{
				(void)USBH_HID_FifoWrite(&hid->fifo, hid->pData, hid->length);
				hid->DataReady = 1U;
				USBH_HID_EventCallback(phost);
			}
		}
		else
		{
			if (USBH_URB_STALL == USBH_LL_GetURBState(phost, hid->InPipe))
			{
				if (USBH_OK == USBH_ClrFeature(phost, hid->ep_addr))
				{
					hid->state = USBH_HID_GET_DATA;
				}
			}
		}

		break;

	default:
		break;
	}

	return status;
}

static USBH_StatusTypeDef gamepad_sof_process(USBH_HandleTypeDef *phost)
{
	HID_HandleTypeDef *hid = phost->pActiveClass->pData;

	if (USBH_HID_POLL == hid->state)
	{
		if (hid->poll <= (phost->Timer - hid->timer))
		{
			hid->state = USBH_HID_GET_DATA;
		}
	}

	return USBH_OK;
}

static void gamepad_parse_hid_desc(HID_DescTypeDef *desc, uint8_t *buf)
{
	USBH_DescHeader_t *pdesc = (USBH_DescHeader_t *)buf;
	uint16_t cfg_desc_len;
	uint16_t ptr;

	cfg_desc_len = LE16(buf + 2U);

	if (cfg_desc_len > USB_CONFIGURATION_DESC_SIZE)
	{
		ptr = USB_LEN_CFG_DESC;

		while (ptr < cfg_desc_len)
		{
			pdesc = USBH_GetNextDesc((uint8_t *)pdesc, &ptr);

			if (USB_DESC_TYPE_HID == pdesc->bDescriptorType)
			{
				desc->bLength = *(uint8_t *)((uint8_t *)pdesc + 0U);
				desc->bDescriptorType = *(uint8_t *)((uint8_t *)pdesc + 1U);
				desc->bcdHID = LE16((uint8_t *)pdesc + 2U);
				desc->bCountryCode = *(uint8_t *)((uint8_t *)pdesc + 4U);
				desc->bNumDescriptors = *(uint8_t *)((uint8_t *)pdesc + 5U);
				desc->bReportDescriptorType = *(uint8_t *)((uint8_t *)pdesc + 6U);
				desc->wItemLength = LE16((uint8_t *)pdesc + 7U);
				break;
			}
		}
	}
}

static USBH_StatusTypeDef gamepad_init(USBH_HandleTypeDef *phost)
{
	HID_HandleTypeDef *hid = phost->pActiveClass->pData;

	if (hid->length > (uint16_t)sizeof(gamepad_report_data))
	{
		hid->length = (uint16_t)sizeof(gamepad_report_data);
	}

	hid->pData = gamepad_report_data;

	if ((HID_QUEUE_SIZE * sizeof(gamepad_report_data)) > sizeof(phost->device.Data))
	{
		return USBH_FAIL;
	}

	USBH_HID_FifoInit(&hid->fifo, phost->device.Data,
		(uint16_t)(HID_QUEUE_SIZE * sizeof(gamepad_report_data)));

	return USBH_OK;
}

static USBH_StatusTypeDef gamepad_decode(USBH_HandleTypeDef *phost)
{
	HID_HandleTypeDef *hid = phost->pActiveClass->pData;

	if (GAMEPAD_USB_MODE_NONE == gamepad_mode)
	{
		return USBH_FAIL;
	}

	if ((0U == hid->length) || (NULL == hid->fifo.buf))
	{
		return USBH_FAIL;
	}

	if (hid->length == USBH_HID_FifoRead(&hid->fifo, gamepad_report_data, hid->length))
	{
		if (GAMEPAD_USB_MODE_PC == gamepad_mode)
		{
			gamepad_decode_pc(&snap.dat, gamepad_report_data);
		}
		else
		{
			gamepad_decode_android(&snap.dat, gamepad_report_data);
		}

		snap.sequence++;
		snap.ts_cyc = tick_get_cyc();

#if defined(CONFIG_USBH_DEBUG)
		char line[96];

		hexdump_sn(line, sizeof(line), gamepad_report_data, 16u, 0u);
		printf("gamepad m=%u %s\r\n", (unsigned int)gamepad_mode, line);
#endif
		return USBH_OK;
	}

	return USBH_FAIL;
}

void USBH_HID_EventCallback(USBH_HandleTypeDef *phost)
{
	(void)gamepad_decode(phost);
}

void gamepad_usb_init(const struct usbh_bus *b)
{
	USBH_RegisterClass((USBH_HandleTypeDef *)usbh_bus_host_handle(b), &gamepad_hid_pc);
	USBH_RegisterClass((USBH_HandleTypeDef *)usbh_bus_host_handle(b), &gamepad_hid_android);
}

const struct gamepad_usb_snapshot *gamepad_usb_snapshot_peek(void)
{
	return &snap;
}

#endif
