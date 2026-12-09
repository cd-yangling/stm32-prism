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
#include "tasks/rc.h"
#include "tasks/tuning.h"
#include "tasks/telemetry.h"
#include "tasks/oflow.h"
#include "tasks/laser.h"
#include "tick.h"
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
		|| !board.usbh
		|| !board.oflow
		|| !board.laser
		)
	{
		if (board.bt && (0 == tty_init(board.bt)))
		{
			tty_lflag_clr(board.bt, TTY_LFLAG_ECHO);
			ota_init();

			for (;;)
			{
				ota_poll(board.bt);
			}
		}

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

	(void)lc307_init(board.oflow);
	(void)stp23l_init(board.laser);

	gamepad_usb_init(board.usbh);
	usbh_bus_start(board.usbh);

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
	tuning_init();
	telemetry_init();

	rc_init();
	buzzer_init();
	battery_init();
	oflow_init();
	laser_init();
	(void)buzzer_play(BUZZ_BOOT);

	printf("wheeltec f570 up build=%08x\r\n", (unsigned int)BUILD_ID);

	for (;;)
	{
		uint32_t	cyc0 = tick_get_cyc();

		rc_poll(board.usbh);

		oflow_poll(board.oflow);
		laser_poll(board.laser);

		if (ota_enabled())
		{
			ota_poll(board.bt);
		}
		else
		{
			tuning_poll(board.bt);
			telemetry_push(board.bt);
		}

		battery_poll(board.vbat_sen);
		buzzer_poll(board.buzzer);

		(void)telemetry_feed(TLM_CH_CUR_LOAD,
				(int32_t)((tick_get_cyc() - cyc0) / tick_cyc_per_us()));
	}
}
