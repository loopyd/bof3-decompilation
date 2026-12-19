#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801BE920
 * @behavior Swap two indexed records, optionally preserving their secondary
 * fields, then invalidate both records' byte at offset 0x43.
 * @status exact
 * @match 100.00
 * @residual none
 */
void swapWorkRecords(u8 first, u8 second, u8 preserve_secondary)
{
    u8 byte_value;
    u32 word_value;

    byte_value = recordGameModeTable[first].field_71;
    recordGameModeTable[first].field_71 = recordGameModeTable[second].field_71;
    recordGameModeTable[second].field_71 = byte_value;

    if (preserve_secondary == 0) {
        byte_value = recordGameModeTable[first].field_00;
        recordGameModeTable[first].field_00 = recordGameModeTable[second].field_00;
        recordGameModeTable[second].field_00 = byte_value;
        byte_value = recordGameModeTable[first].field_21;
        recordGameModeTable[first].field_21 = recordGameModeTable[second].field_21;
        recordGameModeTable[second].field_21 = byte_value;
        byte_value = recordGameModeTable[first].field_124;
        recordGameModeTable[first].field_124 = recordGameModeTable[second].field_124;
        recordGameModeTable[second].field_124 = byte_value;
        word_value = recordGameModeTable[first].field_2C;
        recordGameModeTable[first].field_2C = recordGameModeTable[second].field_2C;
        recordGameModeTable[second].field_2C = word_value;
        word_value = recordGameModeTable[first].field_30;
        recordGameModeTable[first].field_30 = recordGameModeTable[second].field_30;
        recordGameModeTable[second].field_30 = word_value;
        word_value = recordGameModeTable[first].field_34;
        recordGameModeTable[first].field_34 = recordGameModeTable[second].field_34;
        recordGameModeTable[second].field_34 = word_value;
    }

    word_value = recordGameModeTable[first].field_04;
    recordGameModeTable[first].field_04 = recordGameModeTable[second].field_04;
    recordGameModeTable[second].field_04 = word_value;
    word_value = recordGameModeTable[first].field_08;
    recordGameModeTable[first].field_08 = recordGameModeTable[second].field_08;
    recordGameModeTable[second].field_08 = word_value;
    word_value = recordGameModeTable[first].field_0C;
    recordGameModeTable[first].field_0C = recordGameModeTable[second].field_0C;
    recordGameModeTable[second].field_0C = word_value;
    byte_value = recordGameModeTable[first].field_111;
    recordGameModeTable[first].field_111 = recordGameModeTable[second].field_111;
    recordGameModeTable[second].field_111 = byte_value;
    byte_value = recordGameModeTable[first].field_110;
    recordGameModeTable[first].field_110 = recordGameModeTable[second].field_110;
    recordGameModeTable[second].field_110 = byte_value;
    recordGameModeTable[first].field_43 = 0xFF;
    recordGameModeTable[second].field_43 = 0xFF;
}
