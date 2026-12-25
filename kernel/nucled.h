#ifndef NUCLED_H
#define NUCLED_H

/* NUC7i3BN: AMW0.WMAA dispatches to GLED and SLED. */
#define NUCLED_GUID             "8C5DA44C-CDC3-46B3-8619-4E26D34390B7"
#define NUCLED_INSTANCE         0
#define NUCLED_GET              1
#define NUCLED_SET              2
#define NUCLED_BUTTON           1
#define NUCLED_RING             2

/* Request and GLED reply share the last three bytes. */
#define NUCLED_CMD_SIZE         4
#define NUCLED_REPLY_MIN        4
#define NUCLED_ID               0
#define NUCLED_STATUS           0
#define NUCLED_BRIGHTNESS       1
#define NUCLED_BEHAVIOR         2
#define NUCLED_COLOR            3

/* SLED returns three independent status bytes. */
#define NUCLED_SET_BRIGHTNESS_STATUS  0
#define NUCLED_SET_BEHAVIOR_STATUS    1
#define NUCLED_SET_COLOR_STATUS       2
#define NUCLED_OK               0x00
#define NUCLED_INVALID_ID       0xe1
#define NUCLED_UNAVAILABLE      0xe2
#define NUCLED_INVALID_VALUE    0xe4

/* GLED can return behavior zero before the first successful write. */
#define NUCLED_BRIGHTNESS_MAX   100
#define NUCLED_BEHAVIOR_MIN     1
#define NUCLED_BEHAVIOR_MAX     7
#define NUCLED_BUTTON_COLOR_MAX 3
#define NUCLED_RING_COLOR_MAX   7

#define NUCLED_INPUT_MIN        (sizeof("0,1,0") - 1)
#define NUCLED_INPUT_MAX        (sizeof("100,7,7") - 1)
#define NUCLED_TEXT_SIZE        96
#define NUCLED_RADIX            10
#define NUCLED_SEPARATOR        ','

static inline int
nucled_format(const uint8_t *p, size_t len, char *s, size_t n)
{
	int used;
	unsigned status;

	if (p == NULL || len < NUCLED_REPLY_MIN)
		return (EIO);
	status = p[NUCLED_STATUS];
	if (status == NUCLED_OK)
		used = snprintf(s, n,
		    "status=0x%02X brightness=%u behavior=%u color=%u",
		    status, (unsigned)p[NUCLED_BRIGHTNESS],
		    (unsigned)p[NUCLED_BEHAVIOR], (unsigned)p[NUCLED_COLOR]);
	else
		used = snprintf(s, n, "status=0x%02X %s", status,
		    status == NUCLED_UNAVAILABLE ? "unavailable" :
		    status == NUCLED_INVALID_ID ? "invalid-id" : "unknown");
	return (used < 0 || (size_t)used >= n ? ENOSPC : 0);
}

/* Parse all fields before issuing SLED, which can partially apply a write. */
static inline int
nucled_parse(const char *s, size_t n, uint8_t cmd[NUCLED_CMD_SIZE])
{
	unsigned i, v, limit;
	size_t pos = 0;

	if ((cmd[NUCLED_ID] != NUCLED_RING && cmd[NUCLED_ID] != NUCLED_BUTTON) ||
	    n < NUCLED_INPUT_MIN || n > NUCLED_INPUT_MAX)
		return (EINVAL);
	for (i = NUCLED_BRIGHTNESS; i <= NUCLED_COLOR; i++) {
		if (i == NUCLED_BRIGHTNESS)
			limit = NUCLED_BRIGHTNESS_MAX;
		else if (i == NUCLED_BEHAVIOR)
			limit = NUCLED_BEHAVIOR_MAX;
		else
			limit = cmd[NUCLED_ID] == NUCLED_BUTTON ?
			    NUCLED_BUTTON_COLOR_MAX : NUCLED_RING_COLOR_MAX;
		if (pos == n || s[pos] < '0' || s[pos] > '9')
			return (EINVAL);
		v = 0;
		while (pos < n && s[pos] >= '0' && s[pos] <= '9') {
			v = NUCLED_RADIX * v + (s[pos++] - '0');
			if (v > limit)
				return (EINVAL);
		}
		if (i == NUCLED_BEHAVIOR && v < NUCLED_BEHAVIOR_MIN)
			return (EINVAL);
		cmd[i] = (uint8_t)v;
		if (i != NUCLED_COLOR && (pos == n || s[pos++] != NUCLED_SEPARATOR))
			return (EINVAL);
	}
	return (pos == n ? 0 : EINVAL);
}

static inline int
nucled_set_status(const uint8_t *p, size_t len)
{
	unsigned i;

	if (p == NULL || len < NUCLED_REPLY_MIN)
		return (EIO);
	if (p[NUCLED_STATUS] == NUCLED_UNAVAILABLE)
		return (ENXIO);
	if (p[NUCLED_STATUS] == NUCLED_INVALID_ID)
		return (EINVAL);
	for (i = NUCLED_SET_BRIGHTNESS_STATUS; i <= NUCLED_SET_COLOR_STATUS; i++)
		if (p[i] == NUCLED_INVALID_VALUE)
			return (EINVAL);
	return ((p[NUCLED_SET_BRIGHTNESS_STATUS] |
	    p[NUCLED_SET_BEHAVIOR_STATUS] | p[NUCLED_SET_COLOR_STATUS]) ==
	    NUCLED_OK ? 0 : EIO);
}
#endif
