/*
 * U4 BQ25601DRTWR on i2c4 (nets i2c.scl, i2c.sda).
 * SLUSDA2B slave address 6BH. No address strap.
 * REG02 (ICHG) is not written.
 */
#ifndef BQ25601_H
#define BQ25601_H

#define BQ25601_ADDR		0x6b

#define BQ25601_REG_IINDPM	0x00
#define BQ25601_REG_STAT	0x08
#define BQ25601_IINDPM_MASK	0x1f
#define BQ25601_VBUS_STAT_MASK	0xe0
#define BQ25601_VBUS_OTG	0xe0

/* SLUSDA2B table 9-2, USB SDP (USB500). 5.1k Rd asks for passive. */
#define BQ25601_IIN_SAFE_MA	500

/* 2 A at 5 V once the UDC is configured. 1C of a 2 Ah cell.
 * The schematic does not name another input limit. */
#define BQ25601_IIN_NEG_MA	2000

/* offset 100 mA, step 100 mA, code 0 is 100 mA. 500 mA is code 4. */
#define BQ25601_IIN_OFFSET_MA	100
#define BQ25601_IIN_STEP_MA	100

#endif
