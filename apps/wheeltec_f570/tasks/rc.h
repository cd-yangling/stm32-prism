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


#ifndef	__APPS_WHEELTEC_F570_TASKS_RC_HEADER__
#define	__APPS_WHEELTEC_F570_TASKS_RC_HEADER__

#include <stdint.h>

struct usbh_bus;

struct rc_snapshot
{
	float		roll_cmd;
	float		pitch_cmd;
	float		yaw_rate_cmd;
	float		climb_rate_cmd;
	uint8_t		attached;
	uint8_t		link_ok;
	uint32_t	sequence;
	uint32_t	ts_cyc;
};

void rc_init(void);
void rc_poll(const struct usbh_bus *b);
int ota_enabled(void);
const struct rc_snapshot *rc_snapshot_peek(void);

#endif	/*	__APPS_WHEELTEC_F570_TASKS_RC_HEADER__	*/
