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

#include <stdint.h>
#include "lib/gadget/key_event.h"

enum key_event_state
{
	KEY_EVENT_ARMED = 0,
	KEY_EVENT_PRESS,
	KEY_EVENT_GAP,
	KEY_EVENT_FIRED,
};

void key_event_init(struct key_event_det *det, const struct key_event_cfg *cfg)
{
	det->cfg = cfg;
	det->state = (uint8_t)KEY_EVENT_ARMED;
	det->since_ms = 0u;
}

enum key_event key_event_update(struct key_event_det *det, int pressed, uint32_t now_ms)
{
	uint32_t elapsed = now_ms - det->since_ms;

	switch (det->state)
	{
	case KEY_EVENT_ARMED:
		if (pressed)
		{
			det->state = (uint8_t)KEY_EVENT_PRESS;
			det->since_ms = now_ms;
		}
		break;

	case KEY_EVENT_PRESS:
		if (!pressed)
		{
			det->state = (uint8_t)KEY_EVENT_GAP;
			det->since_ms = now_ms;
		}
		else if (det->cfg->long_ms < elapsed)
		{
			det->state = (uint8_t)KEY_EVENT_FIRED;
			return KEY_EVENT_LONG_PRESS;
		}
		break;

	case KEY_EVENT_GAP:
		if (pressed && (det->cfg->double_ms > elapsed))
		{
			det->state = (uint8_t)KEY_EVENT_FIRED;
			return KEY_EVENT_DOUBLE_CLICK;
		}
		else if (det->cfg->double_ms <= elapsed)
		{
			det->state = (uint8_t)KEY_EVENT_ARMED;
			return KEY_EVENT_SINGLE_CLICK;
		}
		break;

	default:
		if (!pressed)
		{
			det->state = (uint8_t)KEY_EVENT_ARMED;
		}
		break;
	}

	return KEY_EVENT_NONE;
}
