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
#include "lib/gadget/key_debounce.h"

void key_debounce_init(struct key_debounce_det *det, const struct key_debounce_cfg *cfg)
{
	det->cfg = cfg;
	det->last_raw = 0u;
	det->stable = 0u;
	det->since_ms = 0u;
}

int key_debounce_update(struct key_debounce_det *det, int raw, uint32_t now_ms)
{
	uint32_t elapsed = now_ms - det->since_ms;
	uint16_t win;

	if (det->last_raw != (uint8_t)raw)
	{
		det->last_raw = (uint8_t)raw;
		det->since_ms = now_ms;
	}
	else if (det->stable != (uint8_t)raw)
	{
		if (0 == raw)
		{
			win = det->cfg->debounce_release_ms;
		}
		else
		{
			win = det->cfg->debounce_press_ms;
		}

		if (win <= elapsed)
		{
			det->stable = (uint8_t)raw;
		}
	}

	return det->stable;
}
