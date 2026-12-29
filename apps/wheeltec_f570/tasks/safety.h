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

#ifndef	__APPS_WHEELTEC_F570_TASKS_SAFETY_HEADER__
#define	__APPS_WHEELTEC_F570_TASKS_SAFETY_HEADER__

#include <stdint.h>

enum safety_fault
{
	SAFETY_FAULT_RC_TIMEOUT		= (1u << 0),
	SAFETY_FAULT_ATTITUDE		= (1u << 1),
	SAFETY_FAULT_LOW_VOLT		= (1u << 2),
	SAFETY_FAULT_EST			= (1u << 3),
};

enum safety_mode_en
{
	SAFETY_MODE_POS_HOLD	= (1u << 0),
};

struct safety_snapshot
{
	uint8_t		armed;
	uint8_t		mode_en;
	uint16_t	fault;
};

void safety_init(void);
void safety_poll(void);
const struct safety_snapshot *safety_snapshot_peek(void);
int safety_armed(void);
int safety_ever_armed(void);
void safety_arm_request(void);
void safety_disarm_request(void);

#endif	/*	__APPS_WHEELTEC_F570_TASKS_SAFETY_HEADER__	*/

