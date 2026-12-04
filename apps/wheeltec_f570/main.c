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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "board.h"
#include "subsys/tty.h"
#include "subsys/console.h"
#include "pal/led.h"
#include "pal/pin.h"
#include "pal/sensor.h"
#include "pal/uart.h"
#include "pal/dshot.h"
#include "dev/esc.h"
#include "dev/sensor/lc307.h"
#include "dev/sensor/stp23l.h"
#include "pal/usbh.h"
#include "dev/rc/gamepad_usb.h"
#include "lib/gadget/split.h"
#include "tasks/ota.h"
#include "tasks/buzzer.h"
#include "tasks/battery.h"
#include "die.h"

static int brd_devices_init(void)
{
	int ret;

	if (0
		|| !board.led1
		|| !board.led2
		|| !board.buzzer
		|| !board.vbat_sen
		|| !board.imu
		|| !board.console
		|| !board.bt
		|| !board.esc
		)
	{
		return -ENOENT;
	}

	led_init(board.led1);
	led_init(board.led2);

	pin_configure(board.buzzer);

	ret = tty_init(board.console);
	if (0 != ret)
		return ret;

	ret = console_attach(board.console);
	if (0 != ret)
		return ret;

	ret = tty_init(board.bt);
	if (0 != ret)
		return ret;

	tty_lflag_clr(board.bt, TTY_LFLAG_ECHO);

	ret = sensor_init(board.vbat_sen);
	if (0 != ret)
		return ret;

	ret = sensor_init(board.imu);
	if (0 != ret)
		return ret;

	ret = esc_init(board.esc);
	if (0 != ret)
		return ret;

	return 0;
}

#if 0
int main(void)
{
	const struct led_dev *led1 = board.led1;
	const struct led_dev *led2 = board.led2;
	struct sensor_value sv[3];
	struct sensor_raw_value srv[3];

	if (brd_devices_init())
		die();

	pin_configure(board.buzzer);
	pin_set(board.buzzer, 1);
	delay_ms(200);
	pin_set(board.buzzer, 0);

	printf("wheeltec f570 console up\r\n");

	srv[0].type = SENSOR_RAW_INT16;
	srv[0].data.i16 = 105;
	srv[1].type = SENSOR_RAW_INT16;
	srv[1].data.i16 = 95;
	srv[2].type = SENSOR_RAW_INT16;
	srv[2].data.i16 = -290;
	sensor_attr_set_raw(board.imu, SENSOR_CHAN_MAGN_XYZ, SENSOR_ATTR_OFFSET, srv);

	for (uint8_t i = 0u; 10u > i; i++)
	{
		sensor_sample_fetch(board.vbat_sen);
		sensor_channel_get(board.vbat_sen, SENSOR_CHAN_VOLTAGE, &sv[0]);
		printf("vbat=%dmV\r\n", sv[0].val1 * 1000 + sv[0].val2 / 1000);
		delay_ms(500);
	}

	for (;;)
	{
		int c = tty_getc(board.console);

		if (0 > c)
		{
			continue;
		}

		char b = (char)c;

		tty_write(board.console, &b, 1u);

		if ('y' == c)
		{
			break;
		}
	}

	for (;;)
	{
		for (uint32_t i = 0; 500 > i; i++)
		{
			delay_us(1000);
		}

		led_toggle(led1);
		led_toggle(led2);

		if (0 == sensor_sample_fetch(board.imu))
		{
			if (0 == sensor_channel_get_raw(board.imu, SENSOR_CHAN_ACCEL_XYZ, srv))
			{
				printf("a %d %d %d\r\n",
					srv[0].data.i16, srv[1].data.i16, srv[2].data.i16);
			}

			if (0 == sensor_channel_get(board.imu, SENSOR_CHAN_ACCEL_XYZ, sv))
			{
				printf("asi %d %d %d\r\n",
					sv[0].val1 * 1000 + sv[0].val2 / 1000,
					sv[1].val1 * 1000 + sv[1].val2 / 1000,
					sv[2].val1 * 1000 + sv[2].val2 / 1000);
			}

			if (0 == sensor_channel_get_raw(board.imu, SENSOR_CHAN_GYRO_XYZ, srv))
			{
				printf("g %d %d %d\r\n",
					srv[0].data.i16, srv[1].data.i16, srv[2].data.i16);
			}

			if (0 == sensor_channel_get(board.imu, SENSOR_CHAN_GYRO_XYZ, sv))
			{
				printf("gsi %d %d %d\r\n",
					sv[0].val1 * 1000 + sv[0].val2 / 1000,
					sv[1].val1 * 1000 + sv[1].val2 / 1000,
					sv[2].val1 * 1000 + sv[2].val2 / 1000);
			}

			if (0 == sensor_channel_get_raw(board.imu, SENSOR_CHAN_DIE_TEMP, srv))
			{
				printf("t %d\r\n", srv[0].data.i16);
			}

			if (0 == sensor_channel_get_raw(board.imu, SENSOR_CHAN_MAGN_XYZ, srv))
			{
				printf("m %d %d %d\r\n",
					srv[0].data.i16, srv[1].data.i16, srv[2].data.i16);
			}

			if (0 == sensor_channel_get(board.imu, SENSOR_CHAN_MAGN_XYZ, sv))
			{
				printf("msi %d %d %d\r\n",
					sv[0].val1 * 1000 + sv[0].val2 / 1000,
					sv[1].val1 * 1000 + sv[1].val2 / 1000,
					sv[2].val1 * 1000 + sv[2].val2 / 1000);
			}
		}
	}
}
#endif

#if 0
static unsigned int oflow_cnt;
static unsigned int laser_cnt;
static unsigned int stat_deadline;

int main(void)
{
	const struct lc307_rec *orec;
	const struct stp23l_rec *lrec;

	if (brd_devices_init())
		die();

	pin_configure(board.buzzer);
	pin_set(board.buzzer, 1);
	delay_ms(200);
	pin_set(board.buzzer, 0);

	printf("wheeltec f570 stream sensors up\r\n");

	if (NULL != board.oflow)
	{
		printf("lc307 init %d\r\n", lc307_init(board.oflow));
	}

	if (NULL != board.laser)
	{
		printf("laser init %d\r\n", stp23l_init(board.laser));
	}

	stat_deadline = tick_get() + 1000u;

	for (;;)
	{
		delay_us(1000);

		if (NULL != board.oflow)
		{
			lc307_feed(board.oflow);

			while (NULL != (orec = lc307_peek(board.oflow)))
			{
				printf("oflow fx=%d fy=%d dt=%u v=%x ver=%u v1m=%d/%d cyc=%u\r\n",
						orec->flowx, orec->flowy,
						(unsigned int)orec->dt_us,
						orec->valid, orec->ver,
						(int)(lc307_flow_rad(orec->flowx, orec->dt_us) * 1000.0f),
						(int)(lc307_flow_rad(orec->flowy, orec->dt_us) * 1000.0f),
						orec->ts);
				lc307_advance(board.oflow);
				oflow_cnt++;
			}
		}

		if (NULL != board.laser)
		{
			stp23l_feed(board.laser);

			while (NULL != (lrec = stp23l_peek(board.laser)))
			{
				short mn = 32767;
				short mx = -32768;
				long sum = 0;
				unsigned int n;

				for (n = 0u; 12u > n; n++)
				{
					short dv = lrec->dist_mm[n];

					sum += dv;

					if (dv < mn)
					{
						mn = dv;
					}

					if (dv > mx)
					{
						mx = dv;
					}
				}

				printf("laser d=%d spr=%d c=%u cyc=%u\r\n",
						(int)(sum / 12), (int)(mx - mn),
						lrec->quality[0], lrec->ts);
				stp23l_advance(board.laser);
				laser_cnt++;
			}
		}

		if (tick_expired(stat_deadline))
		{
			stat_deadline = tick_get() + 1000u;
#if defined(CONFIG_UART_IRQ) || defined(CONFIG_UART_DMA)
			printf("stat oflow=%u/s laser=%u/s drop=%u/%u fd=%u/%u\r\n",
					oflow_cnt, laser_cnt,
					(NULL != board.oflow) ? lc307_rx_drop_get(board.oflow) : 0u,
					(NULL != board.laser) ? stp23l_rx_drop_get(board.laser) : 0u,
					(NULL != board.oflow) ? lc307_frame_drop_get(board.oflow) : 0u,
					(NULL != board.laser) ? stp23l_frame_drop_get(board.laser) : 0u);
#else
			printf("stat oflow=%u/s laser=%u/s fd=%u/%u\r\n",
					oflow_cnt, laser_cnt,
					(NULL != board.oflow) ? lc307_frame_drop_get(board.oflow) : 0u,
					(NULL != board.laser) ? stp23l_frame_drop_get(board.laser) : 0u);
#endif
			oflow_cnt = 0u;
			laser_cnt = 0u;
		}
	}
}
#endif

#if 0
static uint32_t t_print_prev;

int main(void)
{
	if (brd_devices_init())
		die();

#if defined(CONFIG_USBH_OTG_FS)
	gamepad_usb_init(board.usbh);
	usbh_bus_start(board.usbh);
#endif

	pin_configure(board.buzzer);
	pin_set(board.buzzer, 1);
	delay_ms(200);
	pin_set(board.buzzer, 0);

	printf("wheeltec f570 usbh gamepad up\r\n");

	for (;;)
	{
#if defined(CONFIG_USBH_OTG_FS)
		usbh_bus_poll(board.usbh);
#endif
		delay_us(1000);

		uint32_t t = tick_get();

		if (0 == tick_expired(t_print_prev))
		{
			continue;
		}

		t_print_prev = t + 100u;

#if defined(CONFIG_USBH_OTG_FS)
		struct gamepad_usb_dat d = gamepad_usb_get();

		printf("st=%u lx=%u ly=%u rx=%u ry=%u k=%04x\r\n",
			usbh_bus_state_get(board.usbh), d.lx, d.ly, d.rx, d.ry, d.keys);
#endif
	}
}
#endif

#if 0
int main(void)
{
	char line[32];
	int c;
	unsigned int n;

	if (brd_devices_init())
		die();

	tty_lflag_clr(board.bt, TTY_LFLAG_ECHO);
	tty_write(board.bt, "bt ready\r\n", 10u);

	pin_configure(board.buzzer);
	pin_set(board.buzzer, 1);
	delay_ms(200);
	pin_set(board.buzzer, 0);

	printf("wheeltec f570 bt up\r\n");

	for (;;)
	{
		delay_us(1000);

		n = 0u;

		while (0 <= (c = tty_getc(board.bt)))
		{
			n++;
		}

		if (0u != n)
		{
			int len = snprintf(line, sizeof(line), "bt ok n=%u\r\n", n);

			tty_write(board.bt, line, (unsigned int)len);
		}
	}
}
#endif

#if 0
#define	DSHOT_ARM_TICKS		4000u

static uint16_t	val[4] =
{
	DSHOT_THROTTLE_MIN, DSHOT_THROTTLE_MIN,
	DSHOT_THROTTLE_MIN, DSHOT_THROTTLE_MIN,
};
static int			pending_m;
static uint32_t		pending_v;
static uint32_t		arm_left;
static int			state;
static int			active = -1;

static void motor_apply(int m, uint32_t v)
{
	if ((0 <= active) && (active != m))
	{
		val[active] = DSHOT_THROTTLE_MIN;
	}

	active = m;
	val[m] = (uint16_t)v;
	printf("motor %d throttle %u\r\n", m + 1, v);
}

static void handle_line(char *line)
{
	char	*argv[3];
	char	*end;
	long	m;
	long	v;
	int		argc = split_argv(line, argv, 3);

	if (1 == argc)
	{
		if (0 == strcmp(argv[0], "0"))
		{
			state = 0;
			active = -1;
			val[0] = DSHOT_VALUE_STOP;
			val[1] = DSHOT_VALUE_STOP;
			val[2] = DSHOT_VALUE_STOP;
			val[3] = DSHOT_VALUE_STOP;
			printf("disarmed\r\n");
			return;
		}

		goto usage;
	}

	if (2 != argc)
	{
		goto usage;
	}

	m = strtol(argv[0], &end, 10);

	if (('\0' != *end) || (1 > m) || (4 < m))
	{
		goto usage;
	}

	v = strtol(argv[1], &end, 10);

	if (('\0' != *end) || (0 > v))
	{
		goto usage;
	}

	if ((long)DSHOT_THROTTLE_MAX < v)
	{
		v = DSHOT_THROTTLE_MAX;
	}

	if (1500L < v)
	{
		printf("warn: over official cap 1500\r\n");
	}

	if (0 == state)
	{
		state = 1;
		arm_left = DSHOT_ARM_TICKS;
		pending_m = (int)(m - 1);
		pending_v = (uint32_t)v;
		val[0] = DSHOT_THROTTLE_MIN;
		val[1] = DSHOT_THROTTLE_MIN;
		val[2] = DSHOT_THROTTLE_MIN;
		val[3] = DSHOT_THROTTLE_MIN;
		printf("arming 4s, motors must stay silent\r\n");
	}
	else if (1 == state)
	{
		pending_m = (int)(m - 1);
		pending_v = (uint32_t)v;
	}
	else
	{
		motor_apply((int)(m - 1), (uint32_t)v);
	}

	return;

usage:
	printf("usage: N X | 0\r\n");
}

int main(void)
{
	char line[16];

	if (brd_devices_init())
		die();

	tty_lflag_set(board.console, TTY_LFLAG_ECHO);

	pin_configure(board.buzzer);
	pin_set(board.buzzer, 1);
	delay_ms(200);
	pin_set(board.buzzer, 0);

	printf("wheeltec f570 dshot probe up\r\n");
	printf("cmd N X: motor N=1..4 throttle X=48..2047; 0 = disarm\r\n");
	printf("armed idle 48, 120 spin, 1500 official cap, PROPS OFF\r\n");

	for (;;)
	{
		delay_us(1000);

		if (0 == tty_getline(board.console, line, sizeof(line)))
		{
			handle_line(line);
		}

		if (1 == state)
		{
			arm_left--;

			if (0u == arm_left)
			{
				state = 2;
				printf("armed\r\n");
				motor_apply(pending_m, pending_v);
			}
		}

		dshot_write(board.esc->dshot, val, 4u);
	}
}
#endif

int main(void)
{
	if (brd_devices_init())
		die();

	ota_init();

	buzzer_init();
	battery_init();
	(void)buzzer_play(BUZZ_BOOT);

	printf("wheeltec f570 up build=%08x\r\n", (unsigned int)BUILD_ID);

	for (;;)
	{
		ota_poll(board.bt);
		battery_poll(board.vbat_sen);
		buzzer_poll(board.buzzer);
	}
}
