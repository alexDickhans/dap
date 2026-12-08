/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Register numbers from ES9038Q2M datasheet v1.4.
 * The datasheet does not print a separate I2C address column.
 * Confirm with a single-byte read of register 64 before any write.
 * No init data bytes live in this header.
 */
#ifndef _ES9038Q2M_H
#define _ES9038Q2M_H

#define ES9038Q2M_REG_SYSTEM		0
#define ES9038Q2M_REG_INPUT		1
#define ES9038Q2M_REG_FILTER_MUTE	7
#define ES9038Q2M_REG_MASTER_MODE	10
#define ES9038Q2M_REG_SOFT_START	14
#define ES9038Q2M_REG_VOLUME1		15 /* left, 0.5 dB, 0x00 is 0 dB */
#define ES9038Q2M_REG_VOLUME2		16 /* right */
#define ES9038Q2M_REG_CHIP_STATUS	64
#define ES9038Q2M_REG_DPLL		66 /* 66..69, four single-byte reads */

#endif
