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


#ifndef	__APPS_WHEELTEC_F570_LIB_APP_MATH_HEADER__
#define	__APPS_WHEELTEC_F570_LIB_APP_MATH_HEADER__

float app_sinf(float x);
float app_cosf(float x);
//	app_sincos 非标准math函数, 仅仅是本仓库的 cordic 算法的原因, 可以同时计算, 提升效率.
void app_sincos(float x, float *s, float *c);
float app_atan2f(float y, float x);
float app_sqrtf(float x);
float app_rsqrtf(float x);
float constrainf(float x, float lo, float hi);
float min_float(float a, float b);
float max_float(float a, float b);

float mahony_sinf(float x);
float mahony_cosf(float x);
float mahony_atan2f(float y, float x);
float mahony_sqrtf(float x);
float mahony_rsqrtf(float x);

#endif	/*	__APPS_WHEELTEC_F570_LIB_APP_MATH_HEADER__	*/
