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


#include "arm_math.h"
#include "lib/gadget/util_math.h"
#include "lib/gadget/imu_math.h"
#include "lib/gadget/algo/mahony_float.h"
#include "lib/app_math.h"

//	所有函数的参数与返回值均严格按照(math.h)数学函数的要求进行

float app_sinf(float x)
{
	int32_t	s;

	cordic_sincos((int32_t)(x * (18000.0f / GADGET_PI_FLT)), &s, NULL);

	return (float)s / 16384.0f;
}

float app_cosf(float x)
{
	int32_t	c;

	cordic_sincos((int32_t)(x * (18000.0f / GADGET_PI_FLT)), NULL, &c);

	return (float)c / 16384.0f;
}

//	app_sincos 非标准math函数, 仅仅是本仓库的 cordic 算法的原因, 可以同时计算, 提升效率.
void app_sincos(float x, float *s, float *c)
{
	int32_t	sv;
	int32_t	cv;

	cordic_sincos((int32_t)(x * (18000.0f / GADGET_PI_FLT)), &sv, &cv);
	*s = (float)sv / 16384.0f;
	*c = (float)cv / 16384.0f;
}

float app_atan2f(float y, float x)
{
	int32_t deg = cordic_atan2(
			(int32_t)(y * 1048576.0f),
			(int32_t)(x * 1048576.0f));

	return (float)deg * (GADGET_PI_FLT / 18000.0f);
}

float app_sqrtf(float x)
{
	float r;

	(void)arm_sqrt_f32(x, &r);

	return r;
}

float app_rsqrtf(float x)
{
	return 1.0f / app_sqrtf(x);
}

float constrainf(float x, float lo, float hi)
{
	if (x > hi)
	{
		return hi;
	}
	if (x < lo)
	{
		return lo;
	}
	return x;
}

float min_float(float a, float b)
{
	if (b < a)
	{
		return b;
	}

	return a;
}

float max_float(float a, float b)
{
	if (b > a)
	{
		return b;
	}

	return a;
}

float mahony_sinf(float x)
{
	return app_sinf(x);
}

float mahony_cosf(float x)
{
	return app_cosf(x);
}

float mahony_atan2f(float y, float x)
{
	return app_atan2f(y, x);
}

float mahony_sqrtf(float x)
{
	return app_sqrtf(x);
}

float mahony_rsqrtf(float x)
{
	return app_rsqrtf(x);
}
