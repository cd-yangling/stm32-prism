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


#include <math.h>

#if defined(__arm__) && defined(__ARM_FP)
float sqrtf(float x)
{
	float r;
	__asm volatile ("vsqrt.f32 %0, %1" : "=t"(r) : "t"(x));
	return r;
}
#endif

/*
 *	e^x = 1 + x + x^2/2! + x^3/3! + x^4/4! + ... + x^n/n! + ...
 *	term[n+1] = term[n] * x / (n+1)
 */
static float expf_pos(float x)
{
	float	term = 1.0f;
	float	sum = 1.0f;

	for (int i = 1; 20 >= i; i++)
	{
		term *= x / (float)i;

		if (term > 1e-7f * sum)
		{
			sum += term;
		}
		else
		{
			break;
		}
	}

	return sum;
}

#if defined(ATTOLIBC_EXPF_IMPL_TEST)
float attolibc_expf(float x)
#else
float expf(float x)
#endif
{
	if (isnan(x))
	{
		return x;
	}
	if (0.0f > x)
	{
		return 1.0f / expf_pos(-x);
	}

	return expf_pos(x);
}

float fminf(float a, float b)
{
	if (isnan(a))
	{
		return b;
	}
	if (isnan(b))
	{
		return a;
	}
	return (b < a) ? b : a;
}

float fmaxf(float a, float b)
{
	if (isnan(a))
	{
		return b;
	}
	if (isnan(b))
	{
		return a;
	}
	return (a < b) ? b : a;
}
