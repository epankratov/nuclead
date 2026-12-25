# User space only. The optional module has its own kernel/Makefile.
SOURCES = src/Config.cpp src/main.cpp src/CpuMonitor.cpp src/LedController.cpp
HEADERS = src/Config.hpp src/CpuMonitor.hpp src/LedController.hpp src/LedPolicy.hpp
WARNINGS = -Wall -Wextra -Wpedantic
CXXOPTS = ${CPPFLAGS} ${CXXFLAGS} -std=c++20 ${WARNINGS} -Isrc

all: nuclead

nuclead: ${SOURCES} ${HEADERS}
	${CXX} ${CXXOPTS} ${LDFLAGS} -o $@ ${SOURCES} ${LDLIBS}

policy_test: src/Config.hpp tests/policy.cpp src/LedPolicy.hpp
	${CXX} ${CXXOPTS} ${LDFLAGS} -o $@ tests/policy.cpp ${LDLIBS}

driver_test: kernel/test.c kernel/nucled.h
	${CC} ${CPPFLAGS} ${CFLAGS} -Wall -Wextra ${LDFLAGS} -o $@ kernel/test.c

test: policy_test driver_test
	./policy_test
	./driver_test

install: nuclead
	install -d ${DESTDIR}/usr/local/sbin ${DESTDIR}/usr/local/etc/rc.d
	install -m 0555 nuclead ${DESTDIR}/usr/local/sbin/nuclead
	install -m 0555 rc.d/nuclead ${DESTDIR}/usr/local/etc/rc.d/nuclead
	install -m 0644 nuclead.conf.sample ${DESTDIR}/usr/local/etc/nuclead.conf.sample
	test -e ${DESTDIR}/usr/local/etc/nuclead.conf || install -m 0644 nuclead.conf.sample ${DESTDIR}/usr/local/etc/nuclead.conf

clean:
	rm -f nuclead policy_test driver_test

.PHONY: all test install clean

.PHONY: driver install-driver
driver:
	${MAKE} -C kernel

install-driver: driver
	${MAKE} -C kernel install KMODDIR=/boot/modules
