/*
 * Emulator Control Server - Sensor Device Handler
 *
 * Copyright (c) 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 *  Chulho Song     <ch81.song@samsung.com>
 *  Jinhyung Choi   <jinh0.choi@samsung.com>
 *  MunKyu Im       <munkyu.im@samsung.com>
 *  Daiyoung Kim    <daiyoung777.kim@samsung.com>
 *  YeongKyoon Lee  <yeongkyoon.lee@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "qemu/osdep.h"
#include "qemu-common.h"

#include <math.h>

#include "ecs.h"
#include "hw/virtio/maru_virtio_sensor.h"
#include "hw/virtio/maru_virtio_power.h"
#include "hw/virtio/maru_virtio_jack.h"

#include "debug_ch.h"

MULTI_DEBUG_CHANNEL(qemu, ecs);

#define TEMP_BUF_SIZE   255
#define MAX_VAL_LENGTH  40

#define ACCEL_MAX       1961330

#define SENSOR_ANGLE_MIN    0
#define SENSOR_ANGLE_MAX    360

static int parse_val(const char *buff, unsigned char data, char *parsbuf)
{
    int count = 0;

    while (1) {
        if (count > MAX_VAL_LENGTH) {
            return -1;
        }
        if (buff[count] == data) {
            count++;
            strncpy(parsbuf, buff, count);
            return count;
        }
        count++;
    }

    return 0;
}

static int get_parse_val(const char *buf, char *tmp)
{
    int index = 0;

    memset(tmp, 0, strlen(tmp));

    index = parse_val(buf, 0x0a, tmp);
    tmp[index - 1] = 0;

    return index;
}

int accel_min_max(double value)
{
    int result = (int)value;

    if (result > ACCEL_MAX) {
        result = ACCEL_MAX;
    }

    if (result < -ACCEL_MAX) {
        result = -ACCEL_MAX;
    }

    return result;
}

static int _accel_min_max(char *tmp)
{
    return accel_min_max(atof(tmp));
}

#if defined(CONFIG_JAVA_UI)
void req_set_sensor_accel(int x, int y, int z)
{
    char tmp[TEMP_BUF_SIZE] = { 0, };

    sprintf(tmp, "%d, %d, %d", x, y, z);

    set_sensor_accel(tmp, strlen(tmp));
}
#endif

#if defined(CONFIG_QT)
static int convert_abs_angle(int angle)
{
    if (angle < SENSOR_ANGLE_MIN) {
        return convert_abs_angle(angle + SENSOR_ANGLE_MAX);
    } else if (angle > SENSOR_ANGLE_MAX) {
        return convert_abs_angle(angle - SENSOR_ANGLE_MAX);
    } else {
        return angle;
    }
}

static int convert_accel(int angle, bool x_axis)
{
    double acc;
    int value;
    double rad = angle * M_PI / 180;

    if (x_axis) {
        acc = -sin(rad) * 980665;
    } else {
        acc = cos(rad) * 980665;
    }
    LOG_TRACE("original accel value int : '%e'\n", acc);

    value = (int)acc;
    LOG_TRACE("convert accel value int : '%d'\n", value);

    if (value == 0) {
        value = 100;
    }

    return value;
}

void req_set_sensor_accel_angle(int angle)
{
    int degree;
    int accel_x = 0;
    int accel_y = 0;
    char accel[TEMP_BUF_SIZE];

    if (angle < SENSOR_ANGLE_MAX * -3 || angle > SENSOR_ANGLE_MAX * 3) {
        LOG_SEVERE("wrong input degree : %d.\n", angle);
        return;
    }

    LOG_TRACE("input degree : '%d'\n", angle);

    degree = convert_abs_angle(angle);
    LOG_TRACE("converted degree : '%d'\n", degree);

    accel_x = convert_accel(degree, true);
    LOG_TRACE("accel_x: '%d'\n", accel_x);

    accel_y = convert_accel(degree, false);
    LOG_TRACE("accel_y: '%d'\n", accel_y);

    snprintf(accel, sizeof(accel), "%d,%d,%d", accel_x, accel_y, 100);
    LOG_INFO("rotation %d degree with setting: %s\n", angle, accel);

    set_sensor_accel(accel, strlen(accel));
}
#endif

static void _req_set_sensor_accel(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int x, y, z;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* x */
    len += get_parse_val(data + len, tmp);
    x = _accel_min_max(tmp);

    /* y */
    len += get_parse_val(data + len, tmp);
    y = _accel_min_max(tmp);

    /* z */
    len += get_parse_val(data + len, tmp);
    z = _accel_min_max(tmp);

    memset(tmp, 0, sizeof(tmp));

    sprintf(tmp, "%d,%d,%d", x, y, z);

    set_sensor_accel(tmp, strlen(tmp));
}

static void _req_set_sensor_proxi(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* vo */
    len += get_parse_val(data + len, tmp);

    set_sensor_proxi(tmp, strlen(tmp));
}

static void _req_set_sensor_light(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int x;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* x */
    len += get_parse_val(data + len, tmp);
    x = atoi(tmp);

    if (x == 2) {
        /* y */
        len += get_parse_val(data + len, tmp);

        set_sensor_light(tmp, strlen(tmp));
    }
}

static void _req_set_sensor_pressure(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int pressure, temperature;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* pressure */
    len += get_parse_val(data + len, tmp);
    pressure = atoi(tmp);

    /* temperature */
    len += get_parse_val(data + len, tmp);
    temperature = atoi(tmp);

    memset(tmp, 0, sizeof(tmp));

    sprintf(tmp, "%d, %d", pressure, temperature);

    set_sensor_pressure(tmp, strlen(tmp));
}

static void _req_set_sensor_uv(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* value */
    len += get_parse_val(data + len, tmp);

    set_sensor_uv(tmp, strlen(tmp));
}

static void _req_set_sensor_hrm(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int hrm = 0, rri = 0, index = 0;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* get index */
    len += get_parse_val(data + len, tmp);
    index = atoi(tmp);

    if (index == 1 || index == 0) {
        /* heart rate */
        len += get_parse_val(data + len, tmp);
        hrm = atoi(tmp);
    }

    if (index == 2 || index == 0) {
        /* RRI */
        len += get_parse_val(data + len, tmp);
        rri = atoi(tmp);
    }

    memset(tmp, 0, sizeof(tmp));

    if (index == 0) {
        sprintf(tmp, "%d, %d", hrm, rri);
        set_sensor_hrm(tmp, strlen(tmp));
    } else if (index == 1) {
        sprintf(tmp, "%d", hrm);
        set_sensor_hrm_heart(tmp, strlen(tmp));
    } else if (index == 2) {
        sprintf(tmp, "%d", rri);
        set_sensor_hrm_rri(tmp, strlen(tmp));
    } else {
        LOG_SEVERE("unknown index with data '%s' & index '%d'\n", data, index);
    }
}

static void _req_set_sensor_gyro(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int x, y, z;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* x */
    len += get_parse_val(data + len, tmp);
    x = (int)atoi(tmp);

    /* y */
    len += get_parse_val(data + len, tmp);
    y = (int)atoi(tmp);

    /* z */
    len += get_parse_val(data + len, tmp);
    z = (int)atoi(tmp);

    memset(tmp, 0, sizeof(tmp));

    sprintf(tmp, "%d %d %d", x, y, z);

    set_sensor_gyro(tmp, strlen(tmp));
}

static void _req_set_sensor_geo(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int x, y, z, accuracy, t_north, t_east, t_vertical;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* x */
    len += get_parse_val(data + len, tmp);
    x = atoi(tmp);

    /* y */
    len += get_parse_val(data + len, tmp);
    y = atoi(tmp);

    /* z */
    len += get_parse_val(data + len, tmp);
    z = atoi(tmp);

    len += get_parse_val(data + len, tmp);
    accuracy = atoi(tmp);

    memset(tmp, 0, sizeof(tmp));

    sprintf(tmp, "%d %d %d %d", x, y, z, accuracy);

    set_sensor_tilt(tmp, strlen(tmp));

    /* tesla_north */
    len += get_parse_val(data + len, tmp);
    t_north = atoi(tmp);

    /* tesla_east */
    len += get_parse_val(data + len, tmp);
    t_east = atoi(tmp);

    /* tesla_vertical */
    len += get_parse_val(data + len, tmp);
    t_vertical = atoi(tmp);

    memset(tmp, 0, sizeof(tmp));

    sprintf(tmp, "%d %d %d", t_north, t_east, t_vertical);

    set_sensor_mag(tmp, strlen(tmp));
}

static void _req_set_sensor_tilt(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int x, y, z, accuracy = 3;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* x */
    len += get_parse_val(data + len, tmp);
    x = atoi(tmp);

    /* y */
    len += get_parse_val(data + len, tmp);
    y = atoi(tmp);

    /* z */
    len += get_parse_val(data + len, tmp);
    z = atoi(tmp);

    memset(tmp, 0, sizeof(tmp));

    sprintf(tmp, "%d %d %d %d", x, y, z, accuracy);

    set_sensor_tilt(tmp, strlen(tmp));
}

static void _req_set_sensor_mag(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int x, y, z;

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* x */
    len += get_parse_val(data + len, tmp);
    x = atoi(tmp);

    /* y */
    len += get_parse_val(data + len, tmp);
    y = atoi(tmp);

    /* z */
    len += get_parse_val(data + len, tmp);
    z = atoi(tmp);

    memset(tmp, 0, sizeof(tmp));

    sprintf(tmp, "%d %d %d", x, y, z);

    set_sensor_mag(tmp, strlen(tmp));
}

static void _req_set_sensor_pedo(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];

    /* get sensor level */
    len += get_parse_val(data + len, tmp);

    /* value */
    len += get_parse_val(data + len, tmp);

    set_sensor_pedo(tmp, strlen(tmp));
}

static void set_battery_data(int len, const char *data)
{
    char tmp[TEMP_BUF_SIZE];
    int id = 0, status = 0, level = 0;

    /* remove item size */
    len += get_parse_val(data + len, tmp);

    /* id */
    len += get_parse_val(data + len, tmp);
    id = atoi(tmp);

    /* status */
    len += get_parse_val(data + len, tmp);
    status = atoi(tmp);

    if (id == 1) {
        set_power_capacity(status);
        if (status == 100) {
            set_power_charge_full(1);
        } else {
            set_power_charge_full(0);
        }
    } else if (id == 2) {
        level = get_power_capacity();
        set_jack_charger(status);
        if (level != 100 && status == 1) {
            set_power_charge_now(1);
        } else {
            set_power_charge_now(0);
        }
    }
}

void ecs_sensor_set_injector_data(const char *data)
{
    char tmpbuf[TEMP_BUF_SIZE];
    int len = get_parse_val(data, tmpbuf);

    switch (atoi(tmpbuf)) {
    case level_accel:
        _req_set_sensor_accel(len, data);
        break;
    case level_proxi:
        _req_set_sensor_proxi(len, data);
        break;
    case level_light:
        _req_set_sensor_light(len, data);
        break;
    case level_gyro:
        _req_set_sensor_gyro(len, data);
        break;
    case level_geo:
        _req_set_sensor_geo(len, data);
        break;
    case level_battery:
        set_battery_data(len, data);
        break;
    case level_tilt:
        _req_set_sensor_tilt(len, data);
        break;
    case level_magnetic:
        _req_set_sensor_mag(len, data);
        break;
    case level_pressure:
        _req_set_sensor_pressure(len, data);
        break;
    case level_uv:
        _req_set_sensor_uv(len, data);
        break;
    case level_hrm:
        _req_set_sensor_hrm(len, data);
        break;
    case level_pedo:
        _req_set_sensor_pedo(len, data);
        break;
    default:
        break;
    }
}

