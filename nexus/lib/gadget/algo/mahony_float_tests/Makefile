CC      = gcc
ARMCC   = arm-none-eabi-gcc
CFLAGS  = -O2 -Wall -Wextra
LIBM    = -lm
PROVIDER = ../mahony_float_math_config.c
MAIN    = test_main.c test_common.c
DSPINC  = ../../../../../third_party/ST/STM32Cube/STM32CubeF4/Drivers/CMSIS/DSP/Include
COREINC = ../../../../../third_party/ST/STM32Cube/STM32CubeF4/Drivers/CMSIS/Include
ALINC   = ../../../../lib/attolibc
OUT     = objs

all: t_default t_exp t_euler t_mix t_fast t_lto arm

$(OUT):
	mkdir -p $@

t_default: $(MAIN) $(PROVIDER) | $(OUT)
	$(CC) $(CFLAGS) -DCONFIG_MAHONY_MATH_LIBM $^ $(LIBM) -o $(OUT)/$@

t_exp: $(MAIN) $(PROVIDER) | $(OUT)
	$(CC) $(CFLAGS) -DCONFIG_MAHONY_INTEGRAL_EXP_MAP -DCONFIG_MAHONY_MATH_LIBM $^ $(LIBM) -o $(OUT)/$@

t_euler: $(MAIN) $(PROVIDER) | $(OUT)
	$(CC) $(CFLAGS) -DCONFIG_MAHONY_INTEGRAL_EULER_1ST -DCONFIG_MAHONY_MATH_LIBM $^ $(LIBM) -o $(OUT)/$@

t_mix: $(MAIN) $(PROVIDER) test_atan2_123.c | $(OUT)
	$(CC) $(CFLAGS) -DCONFIG_MAHONY_MATH_LIBM $^ $(LIBM) -o $(OUT)/$@

t_fast: $(MAIN) test_fast_math.c | $(OUT)
	$(CC) $(CFLAGS) -DCONFIG_MAHONY_FAST_RSQRT $^ $(LIBM) -o $(OUT)/$@

t_lto: $(MAIN) $(PROVIDER) | $(OUT)
	$(CC) $(CFLAGS) -flto -DCONFIG_MAHONY_MATH_LIBM $^ $(LIBM) -o $(OUT)/$@

arm: | $(OUT)
	$(ARMCC) -mcpu=cortex-m0plus -mthumb $(CFLAGS) -DCONFIG_MAHONY_MATH_LIBM -c $(PROVIDER) -o $(OUT)/mahony_math_config_m0.o
	$(ARMCC) -mcpu=cortex-m0plus -mthumb $(CFLAGS) -c test_common.c -o $(OUT)/test_common_m0.o
	$(ARMCC) -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 $(CFLAGS) -DCONFIG_MAHONY_MATH_ARM -I$(DSPINC) -I$(COREINC) -c $(PROVIDER) -o $(OUT)/mahony_math_config_m4f.o
	$(ARMCC) -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Og -Wall -Wextra -DCONFIG_MAHONY_MATH_ARM -I$(DSPINC) -I$(COREINC) -c $(PROVIDER) -o $(OUT)/mahony_math_config_m4f_og.o
	$(ARMCC) -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Og -Wall -Wextra -nostdinc -I$(ALINC) -I$(DSPINC) -I$(COREINC) -DCONFIG_MAHONY_MATH_ARM -c $(PROVIDER) -o $(OUT)/m4f_al_math_config.o
	$(ARMCC) -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Og -Wall -Wextra -nostdinc -I$(ALINC) -c $(ALINC)/math.c -o $(OUT)/m4f_al_libc_math.o
	arm-none-eabi-ld -r $(OUT)/m4f_al_math_config.o $(OUT)/m4f_al_libc_math.o -o $(OUT)/m4f_al_merged.o
	@if arm-none-eabi-nm $(OUT)/m4f_al_merged.o | grep -q ' U sqrtf'; then echo "ERROR: sqrtf unresolved"; exit 1; fi
	@arm-none-eabi-nm $(OUT)/m4f_al_merged.o | grep ' T sqrtf' && echo "attolibc sqrtf link closed"

check: t_default t_exp t_euler t_mix t_fast t_lto
	@for t in t_default t_exp t_euler t_mix t_fast t_lto; do ./$(OUT)/$$t > /dev/null || exit 1; done
	@./$(OUT)/t_mix | awk 'NR==2 { e = 123 * 180 / 3.14159265358979; exit (($$2 - e < 0.01) && (e - $$2 < 0.01)) ? 0 : 1 }'
	@echo "all link checks passed"

clean:
	rm -rf $(OUT)
