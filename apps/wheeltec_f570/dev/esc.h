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

#ifndef	__APPS_WHEELTEC_F570_DEV_ESC_HEADER__
#define	__APPS_WHEELTEC_F570_DEV_ESC_HEADER__

#include <stdint.h>
#include "pal/dshot.h"
#include "pal/pin.h"

struct esc_desc
{
	const struct dshot_dev	*dshot;
	const struct pin_desc	*pins[4];
	uint8_t					ch_order[4];
	int8_t					cw[4];
	struct dshot_cfg		cfg;
};

int esc_init(const struct esc_desc *e);
int esc_write(const struct esc_desc *e, uint16_t fr, uint16_t br, uint16_t fl, uint16_t bl);
int esc_motors_stop(const struct esc_desc *e);
int8_t esc_motor_fr_cw(const struct esc_desc *e);
int8_t esc_motor_br_cw(const struct esc_desc *e);
int8_t esc_motor_fl_cw(const struct esc_desc *e);
int8_t esc_motor_bl_cw(const struct esc_desc *e);

#endif	//	__APPS_WHEELTEC_F570_DEV_ESC_HEADER__
