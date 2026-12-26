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

#include <errno.h>
#include <stddef.h>
#include "dev/esc.h"

enum motor_id
{
	MOTOR_FR = 0,
	MOTOR_BR,
	MOTOR_FL,
	MOTOR_BL,
	MOTOR_COUNT,
};

static uint16_t esc_thr_map(uint16_t thr)
{
	if (DSHOT_THROTTLE_MIN > thr)
	{
		return DSHOT_VALUE_STOP;
	}

	if (DSHOT_THROTTLE_MAX < thr)
	{
		return DSHOT_THROTTLE_MAX;
	}

	return thr;
}

int esc_init(const struct esc_desc *e)
{
	if ((NULL == e) || (NULL == e->dshot) || (NULL == e->pins[0])
		|| (4u < e->cfg.n_motors))
	{
		return -EINVAL;
	}

	for (uint32_t i = 0u; i < e->cfg.n_motors; i++)
	{
		pin_configure(e->pins[i]);
	}

	return dshot_init(e->dshot, &e->cfg);
}

int esc_write(const struct esc_desc *e, uint16_t fr, uint16_t br, uint16_t fl, uint16_t bl)
{
	uint16_t	out[MOTOR_COUNT];

	if ((NULL == e) || (NULL == e->dshot))
	{
		return -EINVAL;
	}

	out[e->ch_order[MOTOR_FR]] = esc_thr_map(fr);
	out[e->ch_order[MOTOR_BR]] = esc_thr_map(br);
	out[e->ch_order[MOTOR_FL]] = esc_thr_map(fl);
	out[e->ch_order[MOTOR_BL]] = esc_thr_map(bl);

	return dshot_write(e->dshot, out, (uint32_t)MOTOR_COUNT);
}

int esc_motors_stop(const struct esc_desc *e)
{
	return esc_write(e, 0u, 0u, 0u, 0u);
}

int8_t esc_motor_fr_cw(const struct esc_desc *e)
{
	return e->cw[MOTOR_FR];
}

int8_t esc_motor_br_cw(const struct esc_desc *e)
{
	return e->cw[MOTOR_BR];
}

int8_t esc_motor_fl_cw(const struct esc_desc *e)
{
	return e->cw[MOTOR_FL];
}

int8_t esc_motor_bl_cw(const struct esc_desc *e)
{
	return e->cw[MOTOR_BL];
}
