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

/**
 *	数学函数 通过宏选择, 弱符号导出
 *
 *	CONFIG_MAHONY_MATH_LIBM   标准 libm 实现
 *	CONFIG_MAHONY_MATH_ARM    CMSIS-DSP 实现
 *
 *	全部以 weak 导出: 用户自己的强符号实现可逐函数覆盖预制
 *	(例如 CONFIG_MAHONY_MATH_ARM + 自定义 mahony_atan2f)。
 */

#include "mahony_float.h"

#define	MAHONY_WEAK		__attribute__((weak))

#if (defined(CONFIG_MAHONY_MATH_LIBM) + defined(CONFIG_MAHONY_MATH_ARM)) > 1
#error "only one CONFIG_MAHONY_MATH_* may be defined"
#endif

#if defined(CONFIG_MAHONY_MATH_LIBM)

#include <math.h>

MAHONY_WEAK float mahony_sqrtf(float x)           { return sqrtf(x); }
MAHONY_WEAK float mahony_sinf(float x)            { return sinf(x); }
MAHONY_WEAK float mahony_cosf(float x)            { return cosf(x); }
MAHONY_WEAK float mahony_atan2f(float y, float x) { return atan2f(y, x); }
MAHONY_WEAK float mahony_rsqrtf(float x)          { return 1.0f / sqrtf(x); }

#elif defined(CONFIG_MAHONY_MATH_ARM)

#include "arm_math.h"

MAHONY_WEAK float mahony_sqrtf(float x)           { float r; (void)arm_sqrt_f32(x, &r); return r; }
MAHONY_WEAK float mahony_sinf(float x)            { return arm_sin_f32(x); }
MAHONY_WEAK float mahony_cosf(float x)            { return arm_cos_f32(x); }
MAHONY_WEAK float mahony_atan2f(float y, float x) { float r = 0.0f; (void)arm_atan2_f32(y, x, &r); return r; }
MAHONY_WEAK float mahony_rsqrtf(float x)          { float r; (void)arm_sqrt_f32(x, &r); return 1.0f / r; }

#endif

//	example1 (使用 标准 libm 实现 + arm_inv_sqrt)
//	编译选项 -D CONFIG_MAHONY_MATH_LIBM
//	编写代码 my.c float mahony_rsqrtf(float x) { return arm_inv_sqrt(x); }

//	example2 (使用 CMSIS-DSP 实现 + 自定义实现的 atan2f)
//	编译选项 -D CONFIG_MAHONY_MATH_ARM
//	编写代码 my.c float mahony_atan2f(float y, float x) { return cordic_atan2f(y, x) }

//	更多的使用例子,参考 tests 里面的测试样本的使用方法
