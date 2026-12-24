/*******************************************************************************

  LLDP Agent Daemon (LLDPAD) Software
  Copyright(c) 2007-2012 Intel Corporation.

  This program is free software; you can redistribute it and/or modify it
  under the terms and conditions of the GNU General Public License,
  version 2, as published by the Free Software Foundation.

*******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>

/* Compact matching TLVs the same way get_tlvs() does after the memmove fix. */
static int compact_tlvs(uint8_t *tlvs, int size, uint32_t want_tlvid)
{
	int off = 0;
	int moff = 0;

	while (off < size) {
		uint16_t type = *((uint16_t *)(tlvs + off));
		uint16_t len;
		uint32_t tlvid;

		type = ntohs(type);
		len = type & 0x01ff;
		type >>= 9;
		tlvid = type;

		if (tlvid == want_tlvid) {
			memmove(tlvs + moff, tlvs + off, sizeof(uint16_t) + len);
			moff += sizeof(uint16_t) + len;
		}

		off += sizeof(uint16_t) + len;
	}

	return moff;
}

static void write_tlv(uint8_t *buf, uint16_t type, const uint8_t *info, uint16_t len)
{
	uint16_t hdr = htons((uint16_t)((type << 9) | (len & 0x01ff)));

	memcpy(buf, &hdr, sizeof(hdr));
	memcpy(buf + sizeof(hdr), info, len);
}

int main(void)
{
	uint8_t tlvs[64];
	uint8_t first[4] = { 0x11, 0x22, 0x33, 0x44 };
	uint8_t second[8] = { 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x01, 0x02 };
	int size;
	int out;

	memset(tlvs, 0, sizeof(tlvs));
	write_tlv(tlvs, 1, first, sizeof(first));
	write_tlv(tlvs + 2 + sizeof(first), 2, second, sizeof(second));
	size = (2 + sizeof(first)) + (2 + sizeof(second));

	/* Type 2 starts after type 1, so compacting it forward overlaps. */
	out = compact_tlvs(tlvs, size, 2);
	if (out != (int)(2 + sizeof(second))) {
		fprintf(stderr, "unexpected compacted size %d\n", out);
		return 1;
	}
	if (memcmp(tlvs + 2, second, sizeof(second)) != 0) {
		fprintf(stderr, "overlapping compact corrupted the matching TLV\n");
		return 1;
	}

	return 0;
}
