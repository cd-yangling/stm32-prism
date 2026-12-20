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

//	本代码按 RBJ Audio EQ Cookbook 陷波公式编写
//	https://webaudio.github.io/Audio-EQ-Cookbook/audio-eq-cookbook.html

#include "lib/app_math.h"
#include "lib/biquad.h"
#include "lib/gadget/util_math.h"

void biquad_filter_init_notch(struct biquad_filter *f, float sample_hz, float center_hz, float q)
{
	float	w0;
	float	alpha;
	float	a0;

	w0 = 2.0f * GADGET_PI_FLT * center_hz / sample_hz;
	alpha = app_sinf(w0) / (2.0f * q);
	a0 = 1.0f + alpha;

	f->b0 = 1.0f / a0;
	f->b1 = -2.0f * app_cosf(w0) / a0;
	f->b2 = f->b0;
	f->a1 = f->b1;
	f->a2 = (1.0f - alpha) / a0;
	biquad_filter_reset(f);
}

void biquad_filter_reset(struct biquad_filter *f)
{
	f->z1 = 0.0f;
	f->z2 = 0.0f;
}

float biquad_filter_apply(struct biquad_filter *f, float input)
{
	float	output;

	output = f->b0 * input + f->z1;
	f->z1 = f->b1 * input - f->a1 * output + f->z2;
	f->z2 = f->b2 * input - f->a2 * output;

	return output;
}
