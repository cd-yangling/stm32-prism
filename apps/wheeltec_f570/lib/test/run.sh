#!/bin/sh

cd "$(dirname "$0")"
gcc -Wall -Wextra -fno-builtin -fsanitize=address,undefined -Os \
    -I../.. -I../../../../nexus -I../../../../nexus/lib/attolibc \
    test_deframer.c ../deframer.c \
    ../../../../nexus/lib/attolibc/*.c -o /tmp/t-test_deframer \
&& /tmp/t-test_deframer && echo "PASS test_deframer" || exit 1

gcc -Wall -Wextra -fno-builtin -fsanitize=address,undefined -Os \
    -I../.. -I../../../../nexus -I../../../../nexus/lib/attolibc \
    test_btproto.c ../btproto.c ../../../../nexus/lib/gadget/crc32.c \
    ../../../../nexus/lib/attolibc/*.c -o /tmp/t-test_btproto \
&& /tmp/t-test_btproto && echo "PASS test_btproto" || exit 1

gcc -Wall -Wextra -fno-builtin -fsanitize=address,undefined -Os \
    -I../.. -I../../../../nexus -I../../../../nexus/lib/attolibc \
    test_bttune.c ../btull/bttune.c ../btproto.c \
    ../../../../nexus/lib/gadget/crc32.c \
    ../../../../nexus/lib/attolibc/*.c -o /tmp/t-test_bttune \
&& /tmp/t-test_bttune && echo "PASS test_bttune" || exit 1
