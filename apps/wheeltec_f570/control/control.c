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
#include "control/attitude_control.h"
#include "control/altitude_control.h"
#include "control/hover_thrust.h"
#include "control/motor_alloc.h"
#include "tasks/safety.h"
#include "tasks/rc.h"
#include "tasks/imu.h"
#include "dev/esc.h"
#include "board.h"

#define	MOTOR_ALLOC_MIN					150.0f
#define	MOTOR_ALLOC_MAX					1800.0f
#define	MOTOR_ALLOC_MARGIN_FULL			1800.0f

#define	CTL_TILT_FULL_RAD				0.1745329f
#define	CTL_YAW_RATE_FULL_RAD_S			1.0f
#define	CTL_CLIMB_FULL_MPS				0.3f

static void ctl_output(float thrust, float roll, float pitch, float yaw)
{
	float	motor[MOTOR_COUNT];

	motor_alloc_apply(board.esc, thrust, roll, pitch, yaw,
			MOTOR_ALLOC_MIN, MOTOR_ALLOC_MAX, MOTOR_ALLOC_MARGIN_FULL, motor);

	(void)esc_write(board.esc,
			(uint16_t)(motor[MOTOR_FR] + 0.5f), (uint16_t)(motor[MOTOR_BR] + 0.5f),
			(uint16_t)(motor[MOTOR_FL] + 0.5f), (uint16_t)(motor[MOTOR_BL] + 0.5f));
}

void control_init(void)
{
	attitude_control_reset();
	altitude_control_reset();
	hover_thrust_reset();
}

void control_perform(void)
{
	const struct safety_snapshot	*safety;
	const struct rc_snapshot	*rc;
	float			roll_target;
	float			pitch_target;
	float			yaw_rate_target;
	float			climb_target;
	float			roll;
	float			pitch;
	float			yaw;
	float			thrust;

	safety = safety_snapshot_peek();

	if (!safety->armed)
	{
		attitude_control_reset();
		altitude_control_reset();
		return;
	}

	rc = rc_snapshot_peek();

	roll_target = rc->roll_cmd * CTL_TILT_FULL_RAD;
	pitch_target = rc->pitch_cmd * CTL_TILT_FULL_RAD;
	yaw_rate_target = rc->yaw_rate_cmd * CTL_YAW_RATE_FULL_RAD_S;
	climb_target = rc->climb_rate_cmd * CTL_CLIMB_FULL_MPS;

	thrust = altitude_control_update(climb_target);

	attitude_control_update(roll_target, pitch_target,
				yaw_rate_target, &roll, &pitch, &yaw);

	ctl_output(thrust, roll, pitch, yaw);
}

