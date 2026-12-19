/*
 * testboard.x -- the memory of QEMU's tricore_testboard, for the tests on
 * TriCore (tools/tricore/tricore.py, VERIFY-308), in place of the
 * toolchain's memory-<device>.x, which describes the device's own memory,
 * and which the board does not have. The board has RAM at 0x80000000
 * (2 MB), 0xa1000000 (4 MB), 0xd0000000 (48 KB) and 0xd4000000 (48 KB),
 * and its test device at 0xf0000000. As memory.x does, this names the
 * regions and the stack's, the heap's and the context save areas' sizes,
 * and is inserted into the linker's default script, which places the
 * sections in the regions that these aliases name:
 *
 *   the start code, the code, the constants, and the initial values of
 *   the data, which crt0 copies          RAM at 0x80000000, 2 MB
 *   the data, the stack (512 KB), the interrupt stack (4 KB) and the
 *   heap (3 MB)                           RAM at 0xa1000000, 4 MB
 *   the absolute addressable data, and the context save areas (32 KB,
 *   512 calls deep), which must be in a segment's first 4 MB
 *                                         RAM at 0xd0000000, 48 KB
 */
__USTACK_SIZE = 512K;
__ISTACK_SIZE = 4K;
__HEAP_SIZE = 3M;
__CSA_SIZE = 32K;

MEMORY
{
  BOARD_CODE_RAM (rx!p): org = 0x80000000, len = 2M
  BOARD_DATA_RAM (w!xp): org = 0xa1000000, len = 4M
  BOARD_INT_RAM (w!xp):  org = 0xd0000000, len = 48K
}

REGION_ALIAS("CODE_MEM", BOARD_CODE_RAM)
REGION_ALIAS("DATA_MEM", BOARD_DATA_RAM)
REGION_ALIAS("SDATA_MEM", BOARD_DATA_RAM)
REGION_ALIAS("BSS_MEM", BOARD_DATA_RAM)
REGION_ALIAS("ZDATA_MEM", BOARD_INT_RAM)
REGION_ALIAS("CSA_MEM", BOARD_INT_RAM)

INSERT BEFORE .startup
