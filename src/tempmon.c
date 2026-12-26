/* Temperature monitor
 *
 * Copyright (C) 2015-2024  Joachim Wiberg <troglobit@gmail.com>
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <libgen.h>
#include <sys/statvfs.h>
#include "wdt.h"
#include "script.h"

#define HWMON_PATH    "/sys/class/hwmon/"
#define HWMON_NAME    "temp%d_label"
#define HWMON_TEMP    "temp%d_input"
#define HWMON_TRIP    "temp%d_crit"
#define THERMAL_PATH  "/sys/class/thermal/"
#define THERMAL_TRIP  "trip_point_0_temp"
#define TEMP_NEXTFILE WDOG_STATUSDIR ".tempmon.next"
#define TEMP_DUMPFILE WDOG_STATUSDIR "tempmon.json"

struct temp {
	TAILQ_ENTRY(temp) link; /* BSD sys/queue.h linked list node. */

	int    id;
	char   name[32];
	char  *temp;

	float  tcrit;
	float  tdata[10];
	int    tdpos;

	char  *exec;
	int    logmark;
	float  warning;
	float  critical;

	uev_t  watcher;
	int    interval;
	int    dirty;		/* for mark & sweep */
};

static TAILQ_HEAD(thead, temp) sensors = TAILQ_HEAD_INITIALIZER(sensors);

static uev_t filer;
static int   filer_active;


static void write_file(uev_t *w, void *arg, int events)
{
	char *fn = (char *)arg;
	struct temp *s;
	FILE *fp;

	fp = fopen(fn, "w");
	if (!fp) {
		PERROR("Failed writing to %s", fn);
		return;
	}

	fprintf(fp, "[\n");
	TAILQ_FOREACH(s, &sensors, link) {
		fprintf(fp, "  {\n");
		fprintf(fp, "    \"name\": \"%s\",\n", s->name);
		fprintf(fp, "    \"file\": \"%s\",\n", s->temp);
		fprintf(fp, "    \"critical\": \"%.1f\",\n", s->tcrit);
		fprintf(fp, "    \"temperature\": [ ");
		for (size_t i = 0; i < NELEMS(s->tdata); i++)
			fprintf(fp, "%s\"%.1f\"", i != 0 ? ", " : "", s->tdata[i]);
		fprintf(fp, " ],\n");
		fprintf(fp, "    \"interval\": %d\n", s->interval);
		fprintf(fp, "  }%s\n", TAILQ_NEXT(s, link) != TAILQ_END(&sensors) ? "," : "");
	}
	fprintf(fp, "]\n");

	fclose(fp);
	movefile(fn, TEMP_DUMPFILE);
}

static float read_temp(const char *path)
{
	float temp = 0.0;
	char buf[10];

	/* could be sensor with missing crit/max/trip, ignore */
	if (!path)
		return temp;

	DEBUG("Reading sensor %s", path);
	if (readsnf(buf, sizeof(buf), "%s", path)) {
		const char *err;
		int tmp;

		DEBUG("Raw temp %s", buf);
		tmp  = strtonum(buf, -150000, 150000, &err);
		if (err) {
			DEBUG("Temperature reading %s, skipping ...", err);
		} else {
			temp = (float)tmp / 1000;
			DEBUG("Got temp %.1f°C", temp);
		}
	}

	return temp;
}

static float calc_mean(struct temp *sensor)
{
	size_t i, valid = 0, num = NELEMS(sensor->tdata);
	float  mean = 0.0;

	for (i = 0; i < num; i++) {
		float tdata = sensor->tdata[i];

		if (tdata != 0.0)
			valid++;
		mean += tdata;
	}

	return mean / valid;
}

static void cb(uev_t *w, void *arg, int events)
{
	struct temp *sensor = (struct temp *)arg;
	const char *nm = sensor->name;
	float temp, mean, trip, crit;

	sensor->tdata[sensor->tdpos++] = temp = read_temp(sensor->temp);
	trip = sensor->tcrit * sensor->warning;
	crit = sensor->tcrit * sensor->critical;
	mean = calc_mean(sensor);

	DEBUG("temp %.2f mean %.2f warning %.1f%% critical %.1f%% "
	      "tcrit %.2f trip %.2f crit %.2f",  temp, mean,
	      sensor->warning * 100, sensor->critical * 100,
	      sensor->tcrit, trip, crit);

	if (sensor->tdpos == NELEMS(sensor->tdata)) {
		sensor->tdpos = 0;

		LOG("%15s: current %.1f°C, mean %.1f°C, critical %.1f°C", nm, temp, mean, crit);
	}

	if (mean > trip) {
		if (crit != 0.0 && mean >= crit) {
			char label[48];

			EMERG("%s: temperature critical, %.1f >= %.1f!", nm, mean, crit);

			snprintf(label, sizeof(label), "%s:%s", PACKAGE, nm);
			if (checker_exec(sensor->exec, "tempmon", 1, mean, trip, crit))
				wdt_forced_reset(w->ctx, getpid(), label, 0);
			return;
		}

		WARN("%s: temperature warning, %.1f > %0.1f!", nm, mean, trip);
		checker_exec(sensor->exec, "tempmon", 0, mean, trip, crit);
	}

}

static int sanity_check(const char *path, float *temp)
{
	float tmp = read_temp(path);

	if (tmp == 0.0 || tmp < -150.0 || tmp > 150.0)
		return 1;

	if (temp)
		*temp = tmp;

	return 0;
}

/* Trip point is optional, and some report bogus values, assume 100°C */
static void read_trip(struct temp *sensor, const char *fmt, ...)
{
	char path[PATH_MAX];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(path, sizeof(path), fmt, ap);
	va_end(ap);

	if (!fexist(path) || sanity_check(path, &sensor->tcrit))
		sensor->tcrit = 100.0;
}

static char *sensor_hwmon(struct temp *sensor, const char *temp, const char *dir)
{
	if (sscanf(&temp[strlen(dir)], "temp%d_input", &sensor->id) != 1) {
		INFO("Failed reading ID from %s", temp);
		return NULL;
	}

	DEBUG("Got ID %d", sensor->id);
	if (sanity_check(temp, NULL)) {
		INFO("Improbable value detected, skipping %s", temp);
		return NULL;
	}

	if (!readsnf(sensor->name, sizeof(sensor->name), "%s" HWMON_NAME, dir, sensor->id))
		readsnf(sensor->name, sizeof(sensor->name), "%sname", dir);
	read_trip(sensor, "%s" HWMON_TRIP, dir, sensor->id);

	return sensor->name[0] ? sensor->name : NULL;
}

static char *sensor_thermal(struct temp *sensor, const char *temp, const char *dir)
{
	if (sscanf(temp, THERMAL_PATH "thermal_zone%d/temp", &sensor->id) != 1) {
		INFO("Failed reading ID from %s", temp);
		return NULL;
	}

	DEBUG("Got ID %d", sensor->id);
	if (sanity_check(temp, NULL)) {
		INFO("Improbable value detected, skipping %s", temp);
		return NULL;
	}

	readsnf(sensor->name, sizeof(sensor->name), "%stype", dir);
	read_trip(sensor, "%s" THERMAL_TRIP, dir);

	return sensor->name[0] ? sensor->name : NULL;
}

static char *identify(struct temp *sensor, const char *temp)
{
	char *dir = strdupa(temp);
	char *ptr;

	ptr = rindex(dir, '/');
	if (ptr) {
		*(++ptr) = 0;

		DEBUG("Base path %s", dir);
		if (!strncmp(dir, HWMON_PATH, strlen(HWMON_PATH)))
			return sensor_hwmon(sensor, temp, dir);
		if (!strncmp(dir, THERMAL_PATH, strlen(THERMAL_PATH)))
			return sensor_thermal(sensor, temp, dir);
	}

	ERROR("This does not look like a temp sensor %s", temp);

	return NULL;
}

static struct temp *find(const char *name)
{
	struct temp *sensor;

	TAILQ_FOREACH(sensor, &sensors, link) {
		if (strcmp(sensor->name, name))
			continue;

		return sensor;
	}

	return NULL;
}

void tempmon_mark(void)
{
	struct temp *sensor;

	TAILQ_FOREACH(sensor, &sensors, link) {
		sensor->dirty = 1;
	}
}

void tempmon_sweep(void)
{
	struct temp *sensor, *tmp;

	TAILQ_FOREACH_SAFE(sensor, &sensors, link, tmp) {
		if (!sensor->dirty)
			continue;

		TAILQ_REMOVE(&sensors, sensor, link);
		uev_timer_stop(&sensor->watcher);
		free(sensor->temp);
		if (sensor->exec)
			free(sensor->exec);
		free(sensor);
	}

	if (TAILQ_EMPTY(&sensors)) {
		INFO("Temperature monitor disabled.");
		uev_timer_stop(&filer);
	} else
		uev_timer_start(&filer);
}

int tempmon_init(uev_ctx_t *ctx, const char *path, int T, int mark,
	       float warn, float crit, char *script)
{
	struct temp *sensor;

	if (!path) {
		if (T)
			ERROR("temp monitor missing path to sensor input");
		return 1;
	}

	sensor = find(path);
	if (!sensor) {
		if (!fexist(path)) {
			ERROR("Missing sensor %s, skipping", path);
			return 1;
		}

		sensor = calloc(1, sizeof(*sensor));
		if (!sensor) {
		fail:
			PERROR("failed creating sensor monitor %s", path);
			return 1;
		}

		sensor->temp = strdup(path);
		if (!sensor->temp) {
			free(sensor);
			goto fail;
		}

		if (!identify(sensor, path)) {
			ERROR("Cannot find sensor %s, skipping.", sensor->temp);
			free(sensor->temp);
			free(sensor);
			return 1;
		}

		TAILQ_INSERT_TAIL(&sensors, sensor, link);
	} else {
		sensor->dirty = 0;
		if (!T) {
			INFO("Sensor monitor %s disabled.", sensor->name);
			return uev_timer_stop(&sensor->watcher);
		}
	}

	INFO("Sensor monitor: %s period %d sec, warning: %.1f%%, reboot: %.1f%%",
	     path, T, warn * 100, crit * 100);

	sensor->logmark = mark;
	sensor->warning = warn;
	sensor->critical = crit;
	sensor->interval = T;
	if (script) {
		if (sensor->exec)
			free(sensor->exec);
		sensor->exec = strdup(script);
	}

	uev_timer_stop(&sensor->watcher);
	if (!filer_active) {
		uev_timer_init(ctx, &filer, write_file, TEMP_NEXTFILE, 100, 5000);
		filer_active = 1;
	}

	return uev_timer_init(ctx, &sensor->watcher, cb, sensor, 1000, T * 1000);
}

/**
 * Local Variables:
 *  c-file-style: "linux"
 *  indent-tabs-mode: t
 * End:
 */
