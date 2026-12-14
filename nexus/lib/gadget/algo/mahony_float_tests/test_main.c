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

#include <stdio.h>
#include "../mahony_float.h"

void test_update(struct mahony_filter *mf);
void test_update_6dof(struct mahony_filter *mf);

int main(void)
{
	struct mahony_filter mf;
	struct mahony_angles ang;

	mahony_filter_init(&mf);
	for (int i = 0; i < 100; i++) { test_update(&mf); }
	mahony_filter_get_euler(&mf,
		MAHONY_AXIS_ROLL | MAHONY_AXIS_PITCH | MAHONY_AXIS_YAW, &ang);
	printf("q %.6f %.6f %.6f %.6f\n", mf.q[0], mf.q[1], mf.q[2], mf.q[3]);
	printf("euler %.6f %.6f %.6f\n", ang.roll_rad, ang.pitch_rad, ang.yaw_rad);

	struct mahony_angles init_ang = { 0.174533f, -0.087266f, 1.570796f };
	mahony_filter_init_from_angles(&mf, &init_ang);
	for (int i = 0; i < 100; i++) { test_update_6dof(&mf); }
	mahony_filter_get_euler(&mf, MAHONY_AXIS_ROLL, &ang);
	printf("q6 %.6f %.6f %.6f %.6f\n", mf.q[0], mf.q[1], mf.q[2], mf.q[3]);
	printf("roll6 %.6f\n", ang.roll_rad);
	return 0;
}
