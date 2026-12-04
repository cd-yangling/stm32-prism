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

#include "../gadget/crc32.h"

static int check(const char *name, unsigned int got, unsigned int want)
{
	if (got != want)
	{
		printf("FAIL %s got=%08x want=%08x\n", name, got, want);
		return 1;
	}

	return 0;
}

int main(void)
{
	static const unsigned char	vec[] = "123456789";
	static const unsigned char	part1[] = "1234";
	static const unsigned char	part2[] = "56789";
	unsigned int	full;
	unsigned int	split;
	int		fails = 0;

	full = crc32_final(crc32_update(crc32_init(), vec, 9u));
	fails += check("vector", full, 0xCBF43926u);

	split = crc32_update(crc32_init(), part1, 4u);
	split = crc32_update(split, part2, 5u);
	split = crc32_final(split);
	fails += check("split", split, 0xCBF43926u);

	fails += check("empty", crc32_final(crc32_update(crc32_init(), vec, 0u)), 0u);

	if (0 == fails)
	{
		printf("PASS test_crc32\n");
	}

	return fails;
}

