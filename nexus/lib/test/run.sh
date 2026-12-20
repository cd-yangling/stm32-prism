#!/bin/sh

cd "$(dirname "$0")"
for t in test_lib test_fifo test_fxp_mul test_crc32
do
	gcc -Wall -Wextra -fno-builtin -fsanitize=address,undefined -Os \
	    -I../.. -I../../lib/attolibc -DATTOLIBC_EXPF_IMPL_TEST \
	    $t.c ../../lib/attolibc/*.c ../../lib/gadget/*.c -lm -o /tmp/t-$t \
	&& /tmp/t-$t && echo "PASS $t" || exit 1
done
