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


#include "lib/kf/kalman_filter_1d.h"

void kalman_filter_1d_init(struct kalman_filter_1d *kf, float init_x, float init_p, float process_noise_q, float measure_noise_r)
{
	kf->x = init_x;
	kf->p = (init_p > 0.0f) ? init_p : 1.0f;
	kf->q = (process_noise_q >= 0.0f) ? process_noise_q : 0.01f;
	kf->r = (measure_noise_r > 0.0f) ? measure_noise_r : 0.1f;
	kf->k = 0.0f;
}

float kalman_filter_1d_update(struct kalman_filter_1d *kf, float measurement)
{
	float x_minus = kf->x;

	float p_minus = kf->p + kf->q;

	kf->k = p_minus / (p_minus + kf->r);

	kf->x = x_minus + kf->k * (measurement - x_minus);

	kf->p = (1.0f - kf->k) * p_minus;

	return kf->x;
}

void kalman_filter_1d_set_r(struct kalman_filter_1d *kf, float new_r)
{
	if (new_r > 0.0f)
	{
		kf->r = new_r;
	}
}
