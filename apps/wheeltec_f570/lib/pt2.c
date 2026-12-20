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

//	本代码参考 wheeltec 官方 WHEELTEC_COMMON/pt2 与 Betaflight pt2Filter 编写

#include <math.h>
#include "lib/gadget/util_math.h"
#include "lib/pt2.h"

#define	PT2_CUTOFF_FACTOR		1.55377397403f

float pt2_filter_gain(float cutoff_hz, float dt_s)
{
	//	Betaflight: w/(w+1) 后向欧拉近似
	//	wheeltec: 1-expf(-w) 精确指数
	//	20Hz@225Hz 采样率低 theta 大, 借鉴 wheeltec 的做法
	return 1.0f - expf(-2.0f * GADGET_PI_FLT * cutoff_hz * PT2_CUTOFF_FACTOR * dt_s);
}

void pt2_filter_reset(struct pt2_filter *f)
{
	f->first = 0.0f;
	f->second = 0.0f;
	f->ready = 0;
}

float pt2_filter_apply(struct pt2_filter *f, float input, float gain)
{
	if (!f->ready)
	{
		f->first = input;
		f->second = input;
		f->ready = 1;

		return input;
	}

	f->first += gain * (input - f->first);
	f->second += gain * (f->first - f->second);

	return f->second;
}
