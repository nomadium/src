/*	$OpenBSD$	*/
/*
 * Copyright (c) 2005 Thorsten Lockert <tholo@sigmasoft.com>
 * Copyright (c) 2005 Marco Peereboom <marco@openbsd.org>
 * Copyright (c) 2026 Miguel Landaeta <miguel@miguel.cc>
 *
 * Permission to use, copy, modify, and distribute this software for any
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

#ifndef _ACPI_H_
#define _ACPI_H_

#include "vmd.h"

/*
 * Physical base addresses for each table, all within the BIOS-reserved
 * region 0x90000-0xfffff (VM_MEM_RESERVED, accessible via write_mem).
 * The RSDP must be 16-byte aligned and within 0xe0000-0xfffff.
 */
#define ACPI_RSDP_BASE		0xe0000ULL
#define ACPI_XSDT_BASE		0xe0040ULL
#define ACPI_FADT_BASE		0xe0080ULL
#define ACPI_FACS_BASE		0xe0180ULL
#define ACPI_DSDT_BASE		0xe01c0ULL
#define ACPI_MADT_BASE		0xe0200ULL

#define LAPIC_BASE		0xfee00000UL

/* FADT flags (ACPI spec S5.2.9) */
#define FADT_WBINVD		0x00000001	/* WBINVD supported */
#define FADT_PROC_C1		0x00000004	/* C1 via HLT supported */

/* FADT IA-PC Boot Architecture flags */
#define FADT_LEGACY_DEVICES	0x0001
#define FADT_KBD_CTRL		0x0002		/* 8042 keyboard controller present */

/* MADT header flags */
#define MADT_PCAT_COMPAT	0x00000001 	/* 8259 PIC present and initialised */

/* MADT subtable types */
#define MADT_TYPE_LAPIC		0
#define MADT_TYPE_IOAPIC	1

/* MADT Local APIC flags */
#define LAPIC_ENABLED		0x00000001


/* ACPI structure definitions (ACPI 2.0 / ACPI spec S5.2) */

/*
 * Root System Description Pointer.
 * ACPI 1.0 portion: first 20 bytes (rsdp_checksum covers these).
 * ACPI 2.0 extension: bytes 20-35 (rsdp_ext_checksum covers all 36).
 */
struct acpi_rsdp {
	uint8_t		rsdp_signature[8];	/* "RSD PTR "                */
	uint8_t		rsdp_checksum;		/* sum of bytes 0-19 == 0    */
	uint8_t		rsdp_oemid[6];
	uint8_t		rsdp_revision;		/* 2 = ACPI 2.0+             */
	uint32_t	rsdp_rsdt;		/* 32-bit RSDT addr (unused) */
	uint32_t	rsdp_length;		/* total length (36)         */
	uint64_t	rsdp_xsdt;		/* 64-bit XSDT physical addr */
	uint8_t		rsdp_ext_checksum;	/* sum of all 36 bytes == 0  */
	uint8_t		rsdp_reserved[3];
} __packed;

/* Standard 36-byte header present in all SDTs (except FACS). */
struct acpi_table_hdr {
	uint8_t		th_signature[4];
	uint32_t	th_length;
	uint8_t		th_revision;
	uint8_t		th_checksum;
	uint8_t		th_oemid[6];
	uint8_t		th_oem_tableid[8];
	uint32_t	th_oem_revision;
	uint8_t		th_creator_id[4];
	uint32_t	th_creator_revision;
} __packed;

/*
 * Maximum number of SDT pointers the XSDT can hold. Only the first
 * ntables slots are populated; th_length reflects the actual size so
 * guests do not follow the trailing zero entries.
 */
#define ACPI_XSDT_MAX_TABLES	8

/* XSDT: points to other tables via 64-bit physical addresses. */
struct acpi_xsdt {
	struct acpi_table_hdr	x_hdr;
	uint64_t		x_tables[ACPI_XSDT_MAX_TABLES];
} __packed;

/*
 * Layout of the etc/acpi/tables fw_cfg blob: one contiguous buffer
 * containing XSDT, FADT, MADT and DSDT packed sequentially.
 * Computed by acpi_build_tables_blob() and consumed by acpi_build_loader().
 */
struct acpi_blob_layout {
	size_t xsdt_off, xsdt_sz;
	size_t fadt_off, fadt_sz;
	size_t madt_off, madt_sz;
	size_t dsdt_off, dsdt_sz;
	size_t total_sz;
};

/*
 * Firmware ACPI Control Structure.
 * Special: no standard table header, no checksum field.
 */
struct acpi_facs {
	uint8_t		facs_signature[4];	/* "FACS" */
	uint32_t	facs_length;		/* 64 */
	uint32_t	facs_hw_signature;
	uint32_t	facs_wakeup_vector;
	uint32_t	facs_global_lock;
	uint32_t	facs_flags;
	uint64_t	facs_x_wakeup_vector;
	uint8_t		facs_version;		/* 2 = ACPI 2.0 */
	uint8_t		facs_reserved[31];
} __packed;

/* Empty DSDT (no AML), referenced by FADT */
struct acpi_dsdt {
	struct acpi_table_hdr	d_hdr;
} __packed;

/*
 * Generic Address Structure: encodes a register location.
 * Used in the FADT extended fields.
 */
struct acpi_gas {
	uint8_t		gas_addrspace;	/* 0 = memory, 1 = I/O */
	uint8_t		gas_bitwidth;
	uint8_t		gas_bitoffset;
	uint8_t		gas_accesssize;
	uint64_t	gas_address;
} __packed;

/* Fixed ACPI Description Table, ACPI 2.0 (revision 3). */
struct acpi_fadt {
	struct acpi_table_hdr	f_hdr;		/* "FACP", rev 3 */
	uint32_t	f_firmware_ctrl;	/* 32-bit FACS addr */
	uint32_t	f_dsdt;			/* 32-bit DSDT addr */
	uint8_t		f_int_model;		/* obsolete in rev >= 3 */
	uint8_t		f_pm_profile;
	uint16_t	f_sci_int;		/* SCI IRQ number */
	uint32_t	f_smi_cmd;		/* 0 = no SMI port */
	uint8_t		f_acpi_enable;
	uint8_t		f_acpi_disable;
	uint8_t		f_s4bios_req;
	uint8_t		f_pstate_cnt;
	uint32_t	f_pm1a_evt_blk;
	uint32_t	f_pm1b_evt_blk;
	uint32_t	f_pm1a_cnt_blk;
	uint32_t	f_pm1b_cnt_blk;
	uint32_t	f_pm2_cnt_blk;
	uint32_t	f_pm_tmr_blk;
	uint32_t	f_gpe0_blk;
	uint32_t	f_gpe1_blk;
	uint8_t		f_pm1_evt_len;
	uint8_t		f_pm1_cnt_len;
	uint8_t		f_pm2_cnt_len;
	uint8_t		f_pm_tmr_len;
	uint8_t		f_gpe0_blk_len;
	uint8_t		f_gpe1_blk_len;
	uint8_t		f_gpe1_base;
	uint8_t		f_cst_cnt;
	uint16_t	f_p_lvl2_lat;
	uint16_t	f_p_lvl3_lat;
	uint16_t	f_flush_size;
	uint16_t	f_flush_stride;
	uint8_t		f_duty_offset;
	uint8_t		f_duty_width;
	uint8_t		f_day_alrm;
	uint8_t		f_mon_alrm;
	uint8_t		f_century;
	uint16_t	f_iapc_boot_arch;
	uint8_t		f_reserved1;
	uint32_t	f_flags;
	struct acpi_gas	f_reset_reg;		/* reset register (unused) */
	uint8_t		f_reset_value;
	uint8_t		f_reserved2[3];
	uint64_t	f_x_firmware_ctrl;	/* 64-bit FACS addr */
	uint64_t	f_x_dsdt;		/* 64-bit DSDT addr */
	struct acpi_gas	f_x_pm1a_evt_blk;
	struct acpi_gas	f_x_pm1b_evt_blk;
	struct acpi_gas	f_x_pm1a_cnt_blk;
	struct acpi_gas	f_x_pm1b_cnt_blk;
	struct acpi_gas f_x_pm2_cnt_blk;
	struct acpi_gas f_x_pm_tmr_blk;
	struct acpi_gas f_x_gpe0_blk;
	struct acpi_gas f_x_gpe1_blk;
} __packed;

/*
 * Multiple APIC Description Table header.
 * Followed immediately by a variable-length list of APIC subtables.
 */
struct acpi_madt_hdr {
	struct acpi_table_hdr	m_hdr;		/* "APIC", rev 1 */
	uint32_t		m_lapic_addr;	/* Local APIC physical base */
	uint32_t		m_flags;
} __packed;

/* MADT subtable: Processor Local APIC (type 0). */
struct acpi_madt_lapic {
	uint8_t		ml_type;	/* MADT_TYPE_LAPIC */
	uint8_t		ml_length;	/* sizeof(struct acpi_madt_lapic) */
	uint8_t		ml_proc_id;	/* ACPI processor ID */
	uint8_t		ml_apic_id;	/* Local APIC ID */
	uint32_t	ml_flags;	/* LAPIC_ENABLED */
} __packed;


void   acpi_write_tables(size_t ncpus);
void   acpi_register_fw_cfg(size_t ncpus);

#endif /* _ACPI_H_ */
