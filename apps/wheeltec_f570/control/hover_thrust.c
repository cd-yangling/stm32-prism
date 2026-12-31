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

/* 从轮趣科技官方源码 hover_throttle.c 移植 */

#include <math.h>
#include "control/hover_thrust.h"
#include "lib/app_math.h"

#define	HOVER_TAU_S				0.5f
#define	HOVER_DT_MAX_S			0.05f
#define	HOVER_V_INVALID_MAX		30.0f
#define	HOVER_V_NOMINAL			11.1f
#define	HOVER_INTERCEPT			1606.0f
#define	HOVER_PER_VOLT			-68.7f
#define	HOVER_OUT_MIN			500.0f
#define	HOVER_OUT_MAX			1150.0f
#define	HOVER_OFFSET_LMT		300.0f
#define	HOVER_LEARN_TAU_S		5.0f

static float	v_flt;
static float	offset;

float hover_thrust_update(float voltage_v, float dt_s)
{
	if (isnan(voltage_v) || voltage_v <= 0.0f
			|| HOVER_V_INVALID_MAX <= voltage_v)
	{
		voltage_v = HOVER_V_NOMINAL;
	}

	if ((0.0f < dt_s) && (HOVER_DT_MAX_S > dt_s))
	{
		v_flt += (voltage_v - v_flt) * dt_s / (HOVER_TAU_S + dt_s);
	}

	return constrainf(HOVER_INTERCEPT + HOVER_PER_VOLT * v_flt + offset,
			HOVER_OUT_MIN, HOVER_OUT_MAX);
}

float hover_thrust_base(void)
{
	return constrainf(HOVER_INTERCEPT + HOVER_PER_VOLT * v_flt + offset,
			HOVER_OUT_MIN, HOVER_OUT_MAX);
}

void hover_thrust_reset(void)
{
	v_flt = HOVER_V_NOMINAL;
	offset = 0.0f;
}

void hover_thrust_learn(float integral_output, float dt_s)
{
	if (isnan(dt_s) || dt_s <= 0.0f || HOVER_DT_MAX_S <= dt_s)
	{
		return;
	}

	offset = constrainf(offset + integral_output * dt_s / HOVER_LEARN_TAU_S,
			-HOVER_OFFSET_LMT, HOVER_OFFSET_LMT);
}

float hover_thrust_offset(void)
{
	return offset;
}
