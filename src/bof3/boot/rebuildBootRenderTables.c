#include "bof3/core/slus_internal.h"

extern u8   bootSlotHeaderTable[];
extern u8   renderCellTable[];
extern u8   bootPacketArenaTable[];
extern u32  g_PrimCursor;
extern u8   bootPacketHeadTable[];
extern u32* bootOrderingTableHeads[];
extern u32  bootReadBufferState;
extern u32  bootArenaLimitState;

/* @behavior rebuilds the active boot-frame ordering-table and packet-pointer
 * tables, then restores the two fixed packet arena bounds.
 * @source 0x8014B020
 * @status exact
 * @match 100.00
 * @residual none
 */
void rebuildBootRenderTables(void) {
  u32   page_offset;
  s32   index;
  u32   buffer_index;
  u32   arena_page;
  u8*   packet;
  u8*   packet_table;
  u32** ordering_table;
  u32   table_offset;
  u32   arena_offset;

  index = 0;
  ordering_table = bootOrderingTableHeads;
  buffer_index = framePageIndexState;
  packet_table = bootPacketHeadTable;
  page_offset = buffer_index << 5;
  g_PrimCursor = 0x80020000u + ((buffer_index * 9) << 12);
  do {
    *ordering_table = (u32*)(page_offset + (u32)(packet_table + index * 4));
    ordering_table++;
  } while (++index < 8);

  index = 0;
  arena_page = framePageIndexState;
  packet = bootPacketArenaTable;
  arena_offset = arena_page << 3;
  table_offset = (arena_page + 4) << 3;
  do {
    *(u32*)(bootSlotHeaderTable + table_offset) = 0;
    *(u32*)(renderCellTable + table_offset) = (u32)(packet + arena_offset);
    packet += 0x30;
    table_offset += 0x30;
  } while (++index < 0x38);

  bootReadBufferState = 0x800e4800;
  bootArenaLimitState = 0x800f5000;
}
