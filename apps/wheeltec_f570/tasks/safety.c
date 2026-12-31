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
#include <math.h>
#include "tasks/battery.h"
#include "tasks/est.h"
#include "tasks/imu.h"
#include "tasks/rc.h"
#include "tasks/safety.h"

#define	SAFETY_TILT_LIMIT_RAD	0.5236f
#define	SAFETY_ARM_GROUND_MAX_M	0.10f

static struct safety_snapshot snap;
static uint8_t arm_ever;

void safety_init(void)
{
	snap.armed = 0u;
	snap.mode_en = 0u;
	snap.fault = 0u;
	arm_ever = 0u;
}

void safety_poll(void)
{
	const struct rc_snapshot *rc;
	const struct imu_snapshot *imu;
	const struct est_snapshot *est;
	uint32_t fault;

	rc = rc_snapshot_peek();
	imu = imu_snapshot_peek();
	est = est_snapshot_peek();
	fault = snap.fault;

	snap.mode_en = (est->oflow_ok) ? SAFETY_MODE_POS_HOLD : 0u;

	if (battery_vbat_low())
	{
		fault |= SAFETY_FAULT_LOW_VOLT;
	}
	else
	{
		fault &= (uint32_t)~SAFETY_FAULT_LOW_VOLT;
	}

	if (snap.armed)
	{
		if (!rc->link_ok)
		{
			snap.armed = 0u;
			fault |= SAFETY_FAULT_RC_TIMEOUT;
		}
		else if ((SAFETY_TILT_LIMIT_RAD < fabsf(imu->roll_rad))
			|| (SAFETY_TILT_LIMIT_RAD < fabsf(imu->pitch_rad))
			|| isnan(imu->roll_rad) || isnan(imu->pitch_rad))
		{
			snap.armed = 0u;
			fault |= SAFETY_FAULT_ATTITUDE;
		}
		else if (isnan(est->z_m) || isnan(est->vz_mps)
			|| isnan(est->px_m) || isnan(est->py_m))
		{
			snap.armed = 0u;
			fault |= SAFETY_FAULT_EST;
		}
	}

	snap.fault = (uint16_t)fault;
}

const struct safety_snapshot *safety_snapshot_peek(void)
{
	return &snap;
}

int safety_armed(void)
{
	return (0u != snap.armed);
}

int safety_ever_armed(void)
{
	return (0u != arm_ever);
}

void safety_arm_request(void)
{
	const struct est_snapshot *est;

	est = est_snapshot_peek();

	if (!ota_enabled() && !battery_vbat_low() && imu_calib_ok()
		&& (SAFETY_ARM_GROUND_MAX_M > est->z_m))
	{
		snap.armed = 1u;
		snap.fault = 0u;
		arm_ever = 1u;
	}
}

void safety_disarm_request(void)
{
	snap.armed = 0u;
}

