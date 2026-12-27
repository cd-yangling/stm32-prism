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

#include "control/control.h"
#include "control/motor_alloc.h"
#include "tasks/safety.h"
#include "dev/esc.h"
#include "board.h"

void control_init(void)
{
}

void control_perform(const struct imu_snapshot *snap)
{
	const struct safety_snapshot	*safety;
	float				motor[MOTOR_COUNT];

	(void)snap;

	safety = safety_snapshot_peek();

	if (!safety->armed)
	{
		return;
	}

	motor_alloc_apply(board.esc, 0.0f, 0.0f, 0.0f, 0.0f,
			MOTOR_ALLOC_MIN, MOTOR_ALLOC_MAX, MOTOR_ALLOC_MARGIN_FULL, motor);

	(void)esc_write(board.esc,
			(uint16_t)(motor[MOTOR_FR] + 0.5f), (uint16_t)(motor[MOTOR_BR] + 0.5f),
			(uint16_t)(motor[MOTOR_FL] + 0.5f), (uint16_t)(motor[MOTOR_BL] + 0.5f));
}
