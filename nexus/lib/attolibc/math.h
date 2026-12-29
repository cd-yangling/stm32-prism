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

#ifndef	__NEXUS_LIB_ATTOLIBC_MATH_HEADER__
#define	__NEXUS_LIB_ATTOLIBC_MATH_HEADER__

typedef	float	float_t;
typedef	double	double_t;

float sqrtf(float x);
float expf(float x);
float fminf(float a, float b);
float fmaxf(float a, float b);

#define	signbit(x)			__builtin_signbit(x)
#define	fabsf(x)			__builtin_fabsf(x)
#define	isnan(x)			__builtin_isnan(x)
#define	isinf(x)			__builtin_isinf(x)
#define	isfinite(x)			__builtin_isfinite(x)
#define	isnormal(x)			__builtin_isnormal(x)
#define	copysignf(a, b)		__builtin_copysignf(a, b)

#endif	//	__NEXUS_LIB_ATTOLIBC_MATH_HEADER__
