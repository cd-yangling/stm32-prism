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

#ifndef	__NEXUS_LIB_GADGET_UTIL_HEADER__
#define	__NEXUS_LIB_GADGET_UTIL_HEADER__

#define	ARRAY_SIZE(a)	(sizeof(a) / sizeof((a)[0]))

static inline unsigned short get_le16(const unsigned char *p)
{
	return (unsigned short)(((unsigned short)p[1] << 8) | p[0]);
}

static inline unsigned int get_le32(const unsigned char *p)
{
	return ((unsigned int)get_le16(p + 2) << 16) | get_le16(p);
}

static inline void put_le16(unsigned char *p, unsigned short v)
{
	p[0] = (unsigned char)(v & 0xffu);
	p[1] = (unsigned char)((v >> 8) & 0xffu);
}

static inline void put_le32(unsigned char *p, unsigned int v)
{
	put_le16(p, (unsigned short)(v & 0xffffu));
	put_le16(p + 2, (unsigned short)((v >> 16) & 0xffffu));
}

#endif	//	__NEXUS_LIB_GADGET_UTIL_HEADER__
