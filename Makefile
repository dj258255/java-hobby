# java-hobby 빌드
# 지금은 hotspot(JVM)만. 추후 java.base / jdk.compiler 타깃 추가.

CC      = cc
CFLAGS  = -std=c11 -Wall -Wextra -g -Isrc/hotspot/share

HOTSPOT_SRC = $(wildcard src/hotspot/share/*.c src/hotspot/share/classfile/*.c)
HOTSPOT_OBJ = $(HOTSPOT_SRC:.c=.o)

.PHONY: hotspot clean
hotspot: jvm                       ## JVM 빌드 -> ./jvm

jvm: $(HOTSPOT_OBJ)
	$(CC) $(CFLAGS) -o $@ $(HOTSPOT_OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(HOTSPOT_OBJ) jvm
